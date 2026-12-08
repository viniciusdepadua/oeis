#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <numeric>
#include <stdexcept>
#include <utility>
#include <vector>

#ifdef EIGHT_WIDE
constexpr int capacity = 256;
using Half = __uint128_t;
struct Mask {
  Half lo, hi;
  Mask(Half a = 0, Half b = 0) : lo(a), hi(b) {}
  bool operator==(const Mask &o) const { return lo == o.lo && hi == o.hi; }
  explicit operator bool() const { return lo || hi; }
  Mask operator~() const { return Mask(~lo, ~hi); }
  friend Mask operator&(Mask a, Mask b) {
    return Mask(a.lo & b.lo, a.hi & b.hi);
  }
  friend Mask operator|(Mask a, Mask b) {
    return Mask(a.lo | b.lo, a.hi | b.hi);
  }
  friend Mask operator-(Mask a, Mask b) {
    return Mask(a.lo - b.lo, a.hi - b.hi - (a.lo < b.lo));
  }
  friend Mask operator<<(Mask a, int n) {
    if (n == 0)
      return a;
    if (n >= 128)
      return Mask(0, a.lo << (n - 128));
    return Mask(a.lo << n, (a.hi << n) | (a.lo >> (128 - n)));
  }
  Mask &operator|=(Mask a) {
    lo |= a.lo;
    hi |= a.hi;
    return *this;
  }
  Mask &operator&=(Mask a) {
    lo &= a.lo;
    hi &= a.hi;
    return *this;
  }
};
int pophalf(Half w) {
  return __builtin_popcountll((uint64_t)w) +
         __builtin_popcountll((uint64_t)(w >> 64));
}
int ctzhalf(Half w) {
  return (uint64_t)w ? __builtin_ctzll((uint64_t)w)
                     : 64 + __builtin_ctzll((uint64_t)(w >> 64));
}
int pop(Mask w) { return pophalf(w.lo) + pophalf(w.hi); }
int first(Mask w) { return w.lo ? ctzhalf(w.lo) : 128 + ctzhalf(w.hi); }

#else
constexpr int capacity = 128;
using Mask = __uint128_t;
int pop(Mask x) {
  return __builtin_popcountll(uint64_t(x)) +
         __builtin_popcountll(uint64_t(x >> 64));
}
int first(Mask x) {
  return uint64_t(x) ? __builtin_ctzll(uint64_t(x))
                     : 64 + __builtin_ctzll(uint64_t(x >> 64));
}

#endif
Mask bit(int i) { return Mask(1) << i; }
using Point = std::pair<int, int>;
struct Geometry {
  int lo, hi, stride;
  std::vector<std::vector<int>> factors;
  std::vector<std::vector<Mask>> residues;
  std::vector<unsigned char> visible;
  Geometry(int lo, int hi, int stride = 30)
      : lo(lo), hi(hi), stride(stride), factors(hi), residues(hi),
        visible(size_t(hi) * hi, 1) {
    for (int p = 2; p < hi; p++)
      if (factors[p].empty()) {
        for (int t = p; t < hi; t += p)
          factors[t].push_back(p);
        for (int x = 0; x < hi; x += p)
          for (int y = 0; y < hi; y += p)
            visible[size_t(x) * hi + y] = 0;
        if (p > 5) {
          residues[p].resize(p);
          for (int i = 0; i < capacity; i++)
            residues[p][stride * i % p] |= bit(i);
        }
      }
    visible[0] = 1;
  }
  bool sees(bool vertical, int coord, int x, int y) const {
    int a = vertical ? x : std::abs(x - coord),
        b = vertical ? std::abs(y - coord) : y;
    return visible[size_t(a) * hi + b];
  }
};
struct Table {
  int cols = 0;
  std::vector<Mask> entries;
  void init(int rows, int columns, Mask full) {
    cols = columns;
    entries.assign(rows * cols, full);
  }
  Mask &at(int i, int j) { return entries[i * cols + j]; }
};
template <int roles> struct Profile {
  using Domains = std::array<Mask, roles>;
  const Geometry &g;
  std::array<int, roles> residue;
  std::array<bool, roles> vertical;
  std::array<int, roles> count{};
  Domains domain{};
  Mask pair_ok[roles][roles][capacity]{};
  Table triples[roles][roles][roles];
  std::vector<Domains> clauses;
  size_t witnesses = 0;
  Profile(const Geometry &geometry, std::array<int, roles> r,
          std::array<bool, roles> v, int lift_side = 0)
      : g(geometry), residue(r), vertical(v) {
    // The target square may extend past the last permitted observer.
    const int bound = lift_side ? lift_side : g.hi;
    for (int j = 0; j < roles; j++) {
      count[j] = j == 0 ? 1 : (bound - 1 - r[j]) / g.stride + 1;
      if (count[j] >= capacity || count[j] < 1)
        throw std::runtime_error("unsupported domain size");
      domain[j] = bit(count[j]) - 1;
    }
    for (int a = 0; a < roles; a++)
      for (int b = 0; b < roles; b++)
        for (int i = 0; i < count[a]; i++)
          pair_ok[a][b][i] = domain[b];
    for (int a = 0; a < roles; a++)
      for (int b = a + 1; b < roles; b++)
        for (int c = 0; c < roles; c++)
          if (c != a && c != b)
            triples[a][b][c].init(count[a], count[b], domain[c]);
  }
  int coord(int role, int i) const { return residue[role] + g.stride * i; }
  Mask &triple(int a, int b, int c, int i, int j) {
    return a < b ? triples[a][b][c].at(i, j) : triples[b][a][c].at(j, i);
  }
  void restrict_triple(int a, int b, int c, const Domains &can) {
    for (Mask u = domain[a] & ~can[a]; u; u &= u - 1)
      for (Mask v = domain[b] & ~can[b]; v; v &= v - 1)
        triple(a, b, c, first(u), first(v)) &= can[c];
  }
  bool add_target_constraints(int min_width, int max_width) {
    // Roles omitted from an interior residue cell are invisible by 2, 3 or 5.
    // On the axes a coinciding observer sees itself. These axes are tested by
    // the full-grid check below, so omit both from this optional pruning.
    const Domains full = domain;
    for (int X = 0; X < 30; X++)
      for (int Y = 0; Y < 30; Y++) {
        std::vector<int> eligible;
        for (int j = 1; j < roles; j++) {
          int normal = vertical[j] ? X : Y,
              d = (vertical[j] ? Y : X) - residue[j];
          if (std::gcd(std::gcd(normal, d), 30) == 1)
            eligible.push_back(j);
        }
        if (int(eligible.size()) > max_width ||
            int(eligible.size()) < min_width)
          continue;
        for (int x = X ? X : 30; x < g.lo; x += 30)
          for (int y = Y ? Y : 30; y < g.lo; y += 30) {
            if (g.sees(vertical[0], residue[0], x, y))
              continue;
            Domains can{};
            std::array<int, 3> useful{};
            int size = 0;
            bool automatic = false;
            for (int j : eligible) {
              int normal = vertical[j] ? x : y,
                  offset = (vertical[j] ? y : x) - residue[j];
              Mask bad = 0;
              for (int p : g.factors[normal])
                if (p > 5) {
                  int t = offset % p;
                  if (t < 0)
                    t += p;
                  bad |= g.residues[p][t];
                }
              can[j] = full[j] & ~bad;
              if (can[j] == full[j]) {
                automatic = true;
                break;
              }
              if (can[j])
                useful[size++] = j;
            }
            if (automatic)
              continue;
            if (!size)
              return false;
            int a = useful[0];
            if (size == 1) {
              domain[a] &= can[a];
              if (!domain[a])
                return false;
              continue;
            }
            int b = useful[1];
            if (size == 2) {
              for (Mask u = full[a] & ~can[a]; u; u &= u - 1)
                pair_ok[a][b][first(u)] &= can[b];
              for (Mask v = full[b] & ~can[b]; v; v &= v - 1)
                pair_ok[b][a][first(v)] &= can[a];
              continue;
            }
            int c = useful[2];
            restrict_triple(a, b, c, can);
            restrict_triple(a, c, b, can);
            restrict_triple(b, c, a, can);
          }
      }
    return true;
  }

  bool constraints() {
#ifdef EIGHT_WIDE
    // In the larger domains, first remove heights with no binary support.
    // The ternary checks can then ignore those heights.
    if (!add_target_constraints(0, 2))
      return false;
    bool shrunk;
    do {
      shrunk = false;
      for (int a = 0; a < roles; a++)
        for (int b = 0; b < roles; b++)
          if (a != b) {
            Mask supported = 0;
            for (Mask u = domain[a]; u && (domain[b] & ~supported); u &= u - 1)
              supported |= pair_ok[a][b][first(u)];
            if (domain[b] & ~supported) {
              domain[b] &= supported;
              if (!domain[b])
                return false;
              shrunk = true;
            }
          }
    } while (shrunk);
    if (!add_target_constraints(3, 3))
      return false;
#else
    if (!add_target_constraints(0, 3))
      return false;
#endif
    // A pair must extend to a value of each other role compatible with all
    // three binary relations and the ternary relation for those roles.
    bool changed;
    do {
      changed = false;
      for (int a = 0; a < roles; a++)
        for (int b = a + 1; b < roles; b++)
          for (int i = 0; i < count[a]; i++)
            for (Mask v = pair_ok[a][b][i] & domain[b]; v; v &= v - 1) {
              int j = first(v);
              for (int c = 0; c < roles; c++)
                if (c != a && c != b &&
                    !(domain[c] & pair_ok[a][c][i] & pair_ok[b][c][j] &
                      triple(a, b, c, i, j))) {
                  pair_ok[a][b][i] &= ~bit(j);
                  pair_ok[b][a][j] &= ~bit(i);
                  changed = true;
                  break;
                }
            }
    } while (changed);
    return true;
  }
  bool choose(Domains d, Domains &selected) {
    bool changed;
    do {
      changed = false;
      for (int j = 0; j < roles; j++) {
        if (!d[j])
          return false;
        for (int k = 0; k < roles; k++)
          if (j != k) {
            Mask supports = 0;
            for (Mask u = d[j]; u && (d[k] & ~supports); u &= u - 1) {
              int i = first(u);
              Mask allowed = pair_ok[j][k][i];
              for (int a = 1; a < roles; a++)
                if (a != j && a != k && d[a] && !(d[a] & (d[a] - 1)))
                  allowed &= triple(j, a, k, i, first(d[a]));
              supports |= allowed;
            }
            if (d[k] & ~supports) {
              d[k] &= supports;
              if (!d[k])
                return false;
              changed = true;
            }
          }
      }
      for (const auto &clause : clauses) {
        int remaining = 0, last = -1;
        bool guaranteed = false;
        for (int j = 0; j < roles; j++) {
          if (!(d[j] & ~clause[j])) {
            guaranteed = true;
            break;
          }
          if (d[j] & clause[j]) {
            remaining++;
            last = j;
          }
        }
        if (guaranteed)
          continue;
        if (remaining == 0)
          return false;
        if (remaining == 1) {
          d[last] &= clause[last];
          changed = true;
        }
      }
    } while (changed);
    int shortest = capacity + 1, branch = -1;
    for (int j = 0; j < roles; j++) {
      int s = pop(d[j]);
      if (s > 1 && s < shortest) {
        shortest = s;
        branch = j;
      }
    }
    if (branch < 0) {
      selected = d;
      return true;
    }
    for (Mask u = d[branch]; u; u &= u - 1) {
      auto next = d;
      next[branch] = bit(first(u));
      if (choose(next, selected))
        return true;
    }
    return false;
  }
  void missed(int x, int y) {
    Domains c{};
    int radius = std::max(x, y);
    for (int j = 0; j < roles; j++)
      for (int i = 0; i < count[j]; i++)
        if (g.sees(vertical[j], coord(j, i), x, y))
          c[j] |= bit(i);
    if (radius < g.lo) {
      clauses.push_back(c);
      return;
    }
    // Outside G_lo this target is required when at least one observer has
    // coordinate >= radius. Distribute that implication over the observer roles.
    for (int j = 0; j < roles; j++) {
      auto conditional = c;
      bool relevant = false;
      for (int i = 0; i < count[j]; i++) {
        if (coord(j, i) < radius)
          conditional[j] |= bit(i);
        else
          relevant = true;
      }
      if (relevant)
        clauses.push_back(conditional);
    }
  }
  // Every valid tuple covers its smallest admissible side in the interval.
  // Each failed target supplies clauses excluding that tuple. Each successful
  // tuple is recorded once in this profile, then excluded before continuing.
  void run(bool first_only = false, bool composite_endpoint = false) {
    if (!constraints())
      return;
    if (composite_endpoint) {
      Domains possible_tips{};
      for (int j = 0; j < roles; j++)
        for (int i = 0; i < count[j]; i++) {
          int t = coord(j, i);
          if (t >= g.lo - 1 && t > 1 && g.factors[t][0] < t)
            possible_tips[j] |= bit(i);
        }
      clauses.push_back(possible_tips);
    }
    Domains selected;
    while (choose(domain, selected)) {
      std::array<int, roles> pos{};
      for (int j = 0; j < roles; j++)
        pos[j] = coord(j, first(selected[j]));
      int first_side = 1 + *std::max_element(pos.begin(), pos.end());
      int side = std::max(first_side, g.lo);
      bool complete = true;
      for (int x = 0; x < side; x++)
        for (int y = 0; y < side; y++) {
          int j = 0;
          while (j < roles && !g.sees(vertical[j], pos[j], x, y))
            ++j;
          if (j == roles) {
            missed(x, y);
            complete = false;
          }
        }
      if (!complete)
        continue;
      Domains block{};
      for (int j = 0; j < roles; j++)
        block[j] = domain[j] & ~selected[j];
      clauses.push_back(block);
      if (composite_endpoint) {
        int tip = first_side - 1;
        if (first_side < g.lo || tip < 2 || g.factors[tip][0] == tip)
          continue;
      }
      ++witnesses;
      std::vector<Point> holes;
      int outer = side;
      for (;; outer++) {
        auto test = [&](int x, int y) {
          for (int j = 0; j < roles; j++) {
            int u = vertical[j] ? x : std::abs(x - pos[j]),
                v = vertical[j] ? std::abs(y - pos[j]) : y;
            if (std::gcd(u, v) <= 1)
              return;
          }
          holes.emplace_back(x, y);
        };
        for (int t = 0; t < outer; t++) {
          test(t, outer);
          test(outer, t);
        }
        test(outer, outer);
        if (!holes.empty())
          break;
      }
      std::cout << "WITNESS " << first_side << " " << outer;
      for (int j = 0; j < roles; j++)
        std::cout << " " << (vertical[j] ? "V" : "H") << pos[j];
      std::cout << " holes";
      for (auto [x, y] : holes)
        std::cout << " " << x << "," << y;
      std::cout << std::endl;
      if (first_only)
        return;
    }
  }
};
