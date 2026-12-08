// Certify a fixed interior obstruction for eight observers on adjacent axes.
// Build and usage are in the A157791 README in the parent directory.
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <map>
#include <numeric>
#include <queue>
#include <string>
#include <tuple>
#include <vector>
using namespace std;
using U = uint64_t;
struct Point {
  int x, y;
};
int projection(Point t, int p) { return t.y % p ? p - 1 + t.y % p : t.x % p; }
bool prefix_hits(Point p, Point t) {
  return gcd(gcd(abs(p.x - t.x), abs(p.y - t.y)), 6) > 1;
}
vector<Point> types = {{0, 0}, {1, 0}, {2, 0}, {3, 0}, {4, 0}, {5, 0},
                       {0, 1}, {0, 2}, {0, 3}, {0, 4}, {0, 5}};
array<int, 8> shape{};
int pass = 0;
void check_shapes(int k, int first) {
  if (k < 8) {
    for (int i = first; i < 11; ++i) {
      shape[k] = i;
      check_shapes(k + 1, i);
    }
    return;
  }
  for (int x = 0; x < 6; ++x)
    for (int y = 0; y < 6; ++y) {
      int ct = 0;
      for (int i : shape)
        ct += prefix_hits({x, y}, types[i]);
      if (ct >= 5)
        return;
    }
  array<int, 8> row{0, 1, 2, 3, 4, 5, 6, 10}, col{0, 1, 5, 6, 7, 8, 9, 10};
  if (shape != row && shape != col)
    abort();
  ++pass;
}
constexpr int per = 2310;
constexpr int primes[] = {5, 7, 11};
struct Pos {
  int coord;
  array<int, 3> p;
  int first = 0;
};
struct Rule {
  array<int, 3> abc;
  Point pref;
  vector<U> bits;
  int nb = 0, nw = 0;
};
array<Point, 8> physical = {
    {{0, 0}, {1, 0}, {2, 0}, {3, 0}, {4, 0}, {5, 0}, {0, 1}, {0, 5}}};
array<vector<Pos>, 8> domain;
vector<int> order;
vector<Rule> rules;
vector<U> pairs[8][8];
int index_by_slot[8], n, anchor, upper = 0;
bool direct = false;
bool trace = false;
vector<unsigned char> hidden_grid;
int warp[6][5][7][11];
bool distinct(const Pos &a, const Pos &b) {
  for (int i = 0; i < 3; ++i)
    if (a.p[i] == b.p[i])
      return false;
  return true;
}
int coord(int v, int p, bool vert) {
  return vert ? (v < p ? 0 : v - p + 1) : (v < p ? v : 0);
}
int words(int k) { return (domain[k].size() + 63) / 64; }
int cost[9][13][21];
void compute_cost(Point pref) {
  Point an = physical[anchor];
  for (int i = 0; i < 9; ++i)
    for (int j = 0; j < 13; ++j)
      for (int k = 0; k < 21; ++k) {
        int rx = warp[pref.x][coord(i, 5, 0)][coord(j, 7, 0)][coord(k, 11, 0)];
        int ry = warp[pref.y][coord(i, 5, 1)][coord(j, 7, 1)][coord(k, 11, 1)];
        int best = 13 * per + 2;
        for (int x = rx; x <= 13 * per && x + 1 < best; x += per)
          for (int y = ry; y <= 13 * per && y + 1 < best; y += per)
            if (gcd(abs(x - an.x), abs(y - an.y)) > 1)
              best = min(best, 1 + max(x, y));
        cost[i][j][k] = best;
      }
}
void choose_order() {
  vector<int> ord;
  for (int k = 0; k < 8; ++k)
    if (k != anchor)
      ord.push_back(k);
  long long best = -1;
  do {
    long long score = 0;
    int fixed = 0;
    for (int k : ord) {
      fixed |= 1 << k;
      score *= 16;
      for (auto &r : rules) {
        int mask = 0;
        for (int v : r.abc)
          mask |= 1 << v;
        score += (fixed & mask) == mask;
      }
    }
    if (score > best) {
      best = score;
      order = ord;
    }
  } while (next_permutation(ord.begin(), ord.end()));
  for (auto &r : rules)
    sort(r.abc.begin(), r.abc.end(), [&](int a, int b) {
      return find(order.begin(), order.end(), a) <
             find(order.begin(), order.end(), b);
    });
}
bool blind_physical(int k, int o, int x, int y) {
  bool v = k == 0 || k >= 6;
  return hidden_grid[abs(x - (v ? 0 : o)) * upper + abs(y - (v ? o : 0))];
}
void physical_triples(Rule &r) {
  auto [a, b, c] = r.abc;
  int nc = domain[c].size(), nb = domain[b].size(), na = domain[a].size();
  vector<int> aa, bb;
  vector<U> mask(r.nw);
  for (int x = r.pref.x ? r.pref.x : 6; x < n; x += 6)
    for (int y = r.pref.y ? r.pref.y : 6; y < n; y += 6) {
      if (!blind_physical(anchor, 1, x, y))
        continue;
      fill(mask.begin(), mask.end(), 0);
      bool any = false;
      for (int j = 0; j < nc; ++j)
        if (blind_physical(c, domain[c][j].first, x, y)) {
          mask[j / 64] |= U(1) << (j % 64);
          any = true;
        }
      if (!any)
        continue;
      aa.clear();
      bb.clear();
      for (int j = 0; j < na; ++j)
        if (blind_physical(a, domain[a][j].first, x, y))
          aa.push_back(j);
      if (aa.empty())
        continue;
      for (int j = 0; j < nb; ++j)
        if (blind_physical(b, domain[b][j].first, x, y))
          bb.push_back(j);
      for (int ia : aa)
        for (int ib : bb) {
          U *row = &r.bits[(ia * nb + ib) * r.nw];
          for (int w = 0; w < r.nw; ++w)
            row[w] &= ~mask[w];
        }
    }
}
bool build_rule(Rule &r) {
  compute_cost(r.pref);
  int a = r.abc[0], b = r.abc[1], c = r.abc[2];
  int na = domain[a].size(), nb = domain[b].size(), wc = words(c);
  r.nb = nb;
  r.nw = wc;
  r.bits.assign(na * nb * wc, 0);
  long long total = 0;
  for (int ia = 0; ia < na; ++ia)
    for (int ib = 0; ib < nb; ++ib) {
      auto &aa = domain[a][ia], &bb = domain[b][ib];
      if (!distinct(aa, bb))
        continue;
      auto A = aa.p, B = bb.p;
      bool f[3][21]{};
      for (int t = 0; t < 9; ++t)
        f[0][t] = min(cost[t][A[1]][B[2]], cost[t][B[1]][A[2]]) > n;
      for (int t = 0; t < 13; ++t)
        f[1][t] = min(cost[A[0]][t][B[2]], cost[B[0]][t][A[2]]) > n;
      for (int t = 0; t < 21; ++t)
        f[2][t] = min(cost[A[0]][B[1]][t], cost[B[0]][A[1]][t]) > n;
      U *row = &r.bits[(ia * nb + ib) * wc];
      for (int ic = 0; ic < (int)domain[c].size(); ++ic) {
        auto C = domain[c][ic].p;
        if (f[0][C[0]] && f[1][C[1]] && f[2][C[2]] &&
            distinct(aa, domain[c][ic]) && distinct(bb, domain[c][ic])) {
          row[ic / 64] |= U(1) << (ic % 64);
          ++total;
        }
      }
    }
  if (direct) {
    physical_triples(r);
    total = 0;
    for (U u : r.bits)
      total += __builtin_popcountll(u);
  }
  cout << "anchor " << anchor << " prefix " << r.pref.x << "," << r.pref.y
       << " surviving triples " << total << endl;
  return total != 0;
}
// For a fourth free slot, use entire physical lifts of each CRT assignment
// to the other three. Every such target excludes one coordinate modulo q
// whenever its transverse coordinate is divisible by q.
constexpr int extra[] = {13, 17, 19, 23, 29, 31};
constexpr int nq = sizeof(extra) / sizeof(*extra);
using Masks = array<uint32_t, nq>;
using State = array<Masks, 8>;
struct Fourth {
  int prefix, dest;
  array<int, 3> src;
};
vector<Fourth> by_depth[8], completed[8];
struct Cell {
  int x, y;
};
Cell cell[36][9][13][21];
int lo_offset, stride, ycount_min;
vector<unsigned char> line_lifts[2];
// The parallel coordinate ranges through r+2310j. The difference o-r
// and the number of its lifts determine whether any transverse lift hides o.
void build_physical_lines() {
  ycount_min = (n - 1) / per;
  lo_offset = -per;
  stride = upper + per + 1;
  for (auto &v : line_lifts)
    v.assign((per + 1) * stride, 0);
  vector<vector<int>> factors(n);
  for (int p = 2; p < n; ++p)
    if (factors[p].empty())
      for (int t = p; t < n; t += p)
        factors[t].push_back(p);
  int start = lo_offset - per * ycount_min;
  for (int rx = 1; rx <= per; ++rx) {
    vector<unsigned char> base(upper - start + 1);
    for (int x = rx; x < n; x += per)
      for (int p : factors[x]) {
        int t = start;
        while (t % p)
          ++t;
        for (; t <= upper; t += p)
          base[t - start] = 1;
      }
    for (int delta = lo_offset; delta <= upper; ++delta) {
      int t = 0;
      for (; t < ycount_min; ++t)
        if (base[delta - t * per - start])
          break;
      int idx = rx * stride + delta - lo_offset;
      line_lifts[0][idx] = (t < ycount_min);
      line_lifts[1][idx] =
          line_lifts[0][idx] || base[delta - ycount_min * per - start];
    }
  }
}
bool physical_hidden(Cell c, bool vert, int o) {
  int base = vert ? c.x : c.y, r = vert ? c.y : c.x;
  int num = (n - 1 - r) / per + 1;
  return line_lifts[num - ycount_min][base * stride + o - r - lo_offset];
}
Masks lifted[36][2][9][13][21]{};
bool strong = true, control = false;
int control_last = 2436, control_anchor = 6;
array<int, 8> actual = {2064, 2365, 1484, 183, 2116, 2357, 1, 863};
bool physical_control() {
  Point obs[8];
  for (int k = 0; k < 8; ++k)
    obs[k] = (k == 0 || k >= 6) ? Point{0, actual[k]} : Point{actual[k], 0};
  int first = control_last + 2;
  for (int i = 0; i <= control_last; ++i)
    for (int j = 0; j <= control_last; ++j) {
      bool seen = false;
      for (auto o : obs) {
        int d = gcd(abs(i - o.x), abs(j - o.y));
        if (d <= 1) {
          seen = true;
          break;
        }
      }
      if (!seen)
        first = min(first, max(i, j) + 1);
    }
  cout << "known witness first uncovered side " << first << endl;
  return first == control_last + 1;
}
void prepare_fourth() {
  for (auto &rv : by_depth)
    rv.clear();
  for (auto &rv : completed)
    rv.clear();
  int rank[8]{};
  rank[anchor] = -1;
  for (int t = 0; t < 7; ++t)
    rank[order[t]] = t;
  for (int x = 0; x < 6; ++x)
    for (int y = 0; y < 6; ++y) {
      vector<int> free;
      for (int k = 0; k < 8; ++k)
        if (!prefix_hits({x, y}, physical[k]))
          free.push_back(k);
      if (free.size() != 4)
        continue;
      for (int d : free)
        if (d != anchor) {
          Fourth q{x * 6 + y, d, {}};
          int i = 0, m = -1;
          for (int k : free)
            if (k != d) {
              q.src[i++] = k;
              m = max(m, rank[k]);
            }
          by_depth[m + 1].push_back(q);
          completed[max(m, rank[d]) + 1].push_back(q);
        }
      // Building both orientations also covers early exits from the first one.
      for (int i = 0; i < 9; ++i)
        for (int j = 0; j < 13; ++j)
          for (int k = 0; k < 21; ++k) {
            int rx = warp[x][coord(i, 5, 0)][coord(j, 7, 0)][coord(k, 11, 0)];
            int ry = warp[y][coord(i, 5, 1)][coord(j, 7, 1)][coord(k, 11, 1)];
            cell[x * 6 + y][i][j][k] = {rx, ry};
            for (int t = 0; t < nq; ++t) {
              int p = extra[t];
              for (int a = rx; a < n; a += per)
                if (a % p == 0)
                  for (int b = ry; b < n; b += per)
                    lifted[x * 6 + y][1][i][j][k][t] |= uint32_t(1) << (b % p);
              for (int b = ry; b < n; b += per)
                if (b % p == 0)
                  for (int a = rx; a < n; a += per)
                    lifted[x * 6 + y][0][i][j][k][t] |= uint32_t(1) << (a % p);
            }
          }
    }
}
bool reduce_fourth(int depth, State &state) {
  for (auto &r : by_depth[depth]) {
    int dest = r.dest;
    bool vert = dest == 0 || dest >= 6;
    auto A = domain[r.src[0]][index_by_slot[r.src[0]]].p;
    auto B = domain[r.src[1]][index_by_slot[r.src[1]]].p;
    auto C = domain[r.src[2]][index_by_slot[r.src[2]]].p;
    auto &T = lifted[r.prefix][vert];
    const Masks *rows[] = {&T[A[0]][B[1]][C[2]], &T[A[0]][C[1]][B[2]],
                           &T[B[0]][A[1]][C[2]], &T[B[0]][C[1]][A[2]],
                           &T[C[0]][A[1]][B[2]], &T[C[0]][B[1]][A[2]]};
    for (int i = 0; i < nq; ++i) {
      uint32_t used = 0;
      for (auto row : rows)
        used |= (*row)[i];
      state[dest][i] &= ~used;
      if (!state[dest][i])
        return false;
    }
  }
  return true;
}
// A shared projection modulo p leaves the two other free slots to 5 and 7.
bool assign_distinct(const array<U, 8> &allowed, int slot, U &seen,
                     array<int, 64> &owner) {
  for (U choices = allowed[slot] & ~seen; choices; choices &= choices - 1) {
    int b = __builtin_ctzll(choices);
    if (seen >> b & 1)
      continue;
    seen |= U(1) << b;
    if (owner[b] < 0 || assign_distinct(allowed, owner[b], seen, owner)) {
      owner[b] = slot;
      return true;
    }
  }
  return false;
}
bool projections_possible(const State &state) {
  for (int t = 0; t < nq; ++t) {
    int p = extra[t];
    if (210 * p >= n)
      continue;
    array<U, 8> allowed{};
    array<int, 64> owner;
    owner.fill(-1);
    for (int k = 0; k < 8; ++k) {
      U bits = k == anchor ? U(1) << 1 : state[k][t];
      if (k == 0 || k >= 6)
        bits = (bits & 1) | ((bits & ~U(1)) << (p - 1));
      allowed[k] = bits;
    }
    for (int k = 0; k < 8; ++k) {
      U seen = 0;
      if (!assign_distinct(allowed, k, seen, owner))
        return false;
    }
  }
  return true;
}
constexpr int sample_count = 768;
constexpr int sample_words = sample_count / 64;
struct Sample {
  array<int, 4> free;
  vector<array<U, 16>> visible;
  vector<array<U, sample_words>> hidden[2];
};
vector<Sample> samples[8];
void build_samples() {
  for (auto &v : samples)
    v.clear();
  vector<vector<int>> fac(n);
  for (int p = 2; p < n; ++p)
    if (fac[p].empty())
      for (int v = p; v < n; v += p)
        fac[v].push_back(p);
  double hit[30032]{};
  for (int i = 1; i < n; ++i)
    for (int p : fac[i])
      if (p >= 5)
        hit[i] += 1. / p;
  int rank[8]{};
  rank[anchor] = -1;
  for (int k = 0; k < 7; ++k)
    rank[order[k]] = k;
  for (int rx = 0; rx < 6; ++rx)
    for (int ry = 0; ry < 6; ++ry) {
      vector<int> free;
      for (int k = 0; k < 8; ++k)
        if (!prefix_hits({rx, ry}, physical[k]))
          free.push_back(k);
      if (free.size() != 4)
        continue;
      array<int, 4> ids;
      int last = 0, h = 0, v = 0;
      bool anchor_free = false;
      for (int i = 0; i < 4; ++i) {
        int k = free[i];
        ids[i] = k;
        last = max(last, rank[k]);
        if (k == anchor)
          anchor_free = true;
        else if (k == 0 || k >= 6)
          ++v;
        else
          ++h;
      }
      // A stratified set of interior targets. We score by the estimated blind
      // fraction for the remaining labels; the score affects only search
      // effort.
      using Item = tuple<double, int, int>;
      priority_queue<Item, vector<Item>, greater<Item>> heaps[16];
      for (int x = rx ? rx : 6; x < n; x += 6)
        for (int y = ry ? ry : 6; y < n; y += 6) {
          if (anchor_free && gcd(abs(x - physical[anchor].x),
                                 abs(y - physical[anchor].y)) <= 1)
            continue;
          if ((v && !hit[x]) || (h && !hit[y]))
            continue;
          int nx = 0, ny = 0, all = 0;
          for (int p : fac[x])
            if (p >= 5) {
              ++nx;
              ++all;
            }
          for (int p : fac[y])
            if (p >= 5) {
              ++ny;
              if (x % p)
                ++all;
            }
          // Only select targets with potential to hide each free slot using a
          // separate prime. Other targets can safely be omitted from this
          // sample.
          if (nx < v || ny < h || all < v + h)
            continue;
          double score = 1.;
          for (int i = 0; i < h; ++i)
            score *= hit[y];
          for (int i = 0; i < v; ++i)
            score *= hit[x];
          uint32_t u = uint32_t(x) * 2246822519u + uint32_t(y) * 3266489917u;
          u ^= u >> 13;
          score *= 0.3 + double(u) / 4294967296.0;
          int bin = 4 * (4 * x / n) + 4 * y / n;
          auto &q = heaps[bin];
          Item item{score, x, y};
          if (q.size() < sample_count / 16)
            q.push(item);
          else if (item > q.top()) {
            q.pop();
            q.push(item);
          }
        }
      Sample sm;
      sm.free = ids;
      for (auto &a : sm.hidden)
        a.resize(upper);
      int idx = 0;
      for (auto &q : heaps)
        while (!q.empty()) {
          auto [score, x, y] = q.top();
          q.pop();
          for (int vert = 0; vert < 2; ++vert) {
            int tr = vert ? x : y, par = vert ? y : x;
            for (int p : fac[tr])
              for (int z = par % p; z < upper; z += p)
                sm.hidden[vert][z][idx / 64] |= U(1) << (idx % 64);
          }
          ++idx;
        }
      int c = order[last];
      bool vert = c == 0 || c >= 6;
      sm.visible.resize(idx);
      for (int i = 0; i < (int)domain[c].size(); ++i) {
        array<U, sample_words> always;
        always.fill(~U(0));
        int base = domain[c][i].first;
        for (int o = base; o < upper; o += per) {
          auto &row = sm.hidden[vert][o];
          for (int w = 0; w < sample_words; ++w)
            always[w] &= row[w];
          if (direct)
            break;
        }
        for (int t = 0; t < idx; ++t)
          if (!(always[t / 64] >> (t % 64) & 1))
            sm.visible[t][i / 64] |= U(1) << (i % 64);
      }
      samples[last + 1].push_back(std::move(sm));
    }
}
using ActualMasks = array<uint64_t, 8>;
bool sample_filter(int depth, ActualMasks &live) {
  for (auto &s : samples[depth]) {
    ActualMasks good{};
    const array<U, sample_words> *row[4]{};
    int index[4]{};
    auto visit = [&](auto &&self, int d) -> void {
      if (d == 4) {
        for (int w = 0; w < sample_words; ++w)
          if ((*row[0])[w] & (*row[1])[w] & (*row[2])[w] & (*row[3])[w])
            return;
        for (int i = 0; i < 4; ++i)
          good[s.free[i]] |= U(1) << index[i];
        return;
      }
      int k = s.free[d];
      bool vert = k == 0 || k >= 6;
      auto pos = domain[k][index_by_slot[k]];
      for (U t = k == anchor ? 1 : live[k]; t; t &= t - 1) {
        int ix = __builtin_ctzll(t);
        index[d] = ix;
        row[d] = &s.hidden[vert][k == anchor ? 1 : pos.first + ix * per];
        self(self, d + 1);
      }
    };
    visit(visit, 0);
    for (int k : s.free)
      if (k != anchor) {
        live[k] &= good[k];
        if (!live[k])
          return false;
      }
  }
  return true;
}
void restrict_domain(int depth, int c, array<U, 16> &active,
                     const ActualMasks &live) {
  int nw = words(c);
  for (auto &s : samples[depth + 1]) {
    array<U, sample_words> needed;
    needed.fill(~U(0));
    for (int k : s.free)
      if (k != c) {
        bool vert = k == 0 || k >= 6;
        array<U, sample_words> hit;
        hit.fill(~U(0));
        int base = k == anchor ? 1 : domain[k][index_by_slot[k]].first;
        for (U f = k == anchor ? 1 : live[k]; f; f &= f - 1) {
          auto &row = s.hidden[vert][base + per * __builtin_ctzll(f)];
          for (int w = 0; w < sample_words; ++w)
            hit[w] &= row[w];
        }
        for (int w = 0; w < sample_words; ++w)
          needed[w] &= hit[w];
      }
    for (int w = 0; w < sample_words; ++w)
      for (U f = needed[w]; f; f &= f - 1) {
        auto &col = s.visible[64 * w + __builtin_ctzll(f)];
        for (int z = 0; z < nw; ++z)
          active[z] &= col[z];
      }
  }
}
bool physical_filter(int depth, ActualMasks &live) {
  for (auto &r : completed[depth]) {
    int dest = r.dest;
    bool vert = dest == 0 || dest >= 6;
    auto A = domain[r.src[0]][index_by_slot[r.src[0]]].p;
    auto B = domain[r.src[1]][index_by_slot[r.src[1]]].p;
    auto C = domain[r.src[2]][index_by_slot[r.src[2]]].p;
    auto &T = cell[r.prefix];
    Cell six[] = {T[A[0]][B[1]][C[2]], T[A[0]][C[1]][B[2]],
                  T[B[0]][A[1]][C[2]], T[B[0]][C[1]][A[2]],
                  T[C[0]][A[1]][B[2]], T[C[0]][B[1]][A[2]]};
    int base = domain[dest][index_by_slot[dest]].first;
    for (U mask = live[dest]; mask; mask &= mask - 1) {
      int t = __builtin_ctzll(mask);
      for (auto c : six)
        if (physical_hidden(c, vert, base + per * t)) {
          live[dest] &= ~(U(1) << t);
          break;
        }
    }
    if (!live[dest])
      return false;
  }
  return true;
}
vector<vector<int>> full_factors;
struct Row {
  int y, rx, nm;
  array<int, 5> rem{};
  vector<int> factors;
  double score;
};
vector<Row> row_order;
void build_rows() {
  for (int y = 1; y < n; ++y)
    for (int rx = 0; rx < 6; ++rx) {
      Row r{y, rx, 0, {}, {}, 0};
      for (int k = 1; k <= 5; ++k)
        if (gcd(gcd(abs(rx - physical[k].x), y), 6) == 1)
          r.rem[r.nm++] = k;
      if (r.nm == 0)
        abort();
      for (int p : full_factors[y])
        if (p >= 5) {
          r.factors.push_back(p);
          r.score += 1. / p;
        }
      if (r.factors.empty())
        continue;
      // Distinct small-prime projections are already enforced.
      if ((int)r.factors.size() < r.nm && r.factors.back() <= 11)
        continue;
      r.score /= r.nm * r.nm * r.nm;
      row_order.push_back(std::move(r));
    }
  sort(row_order.begin(), row_order.end(),
       [](const Row &a, const Row &b) { return a.score > b.score; });
}
long long examined = 0;
vector<Point> recent_holes;
bool physical_cover(const array<int, 8> &candidate) {
  // On a fixed row y all horizontal invisibilities depend only on x
  // modulo the squarefree kernel of y. Enumerate the prime divisors
  // that can hide the first remaining horizontal slot.
  ++examined;
  for (int i = 0; i < (int)recent_holes.size(); ++i) {
    auto point = recent_holes[i];
    bool unseen = true;
    for (int k = 0; k < 8; ++k) {
      bool vertical = k == 0 || k >= 6;
      bool hide = direct
                      ? blind_physical(k, candidate[k], point.x, point.y)
                      : gcd(abs(point.x - (vertical ? 0 : candidate[k])),
                            abs(point.y - (vertical ? candidate[k] : 0))) > 1;
      if (!hide) {
        unseen = false;
        break;
      }
    }
    if (unseen) {
      if (i)
        swap(recent_holes[0], recent_holes[i]);
      return false;
    }
  }
  for (auto &r : row_order) {
    int y = r.y, rx = r.rx, nm = r.nm;
    auto &rem = r.rem;
    auto &f = r.factors;
    // A single prime can hide several horizontal slots only at equal residues.
    int max_hits = 0;
    for (int p : f)
      if (p >= 5) {
        int best = 0;
        for (int i = 0; i < nm; ++i) {
          int c = 0;
          for (int j = 0; j < nm; ++j)
            c += (candidate[rem[i]] - candidate[rem[j]]) % p == 0;
          best = max(best, c);
        }
        max_hits += best;
      }
    if (max_hits < nm)
      continue;
    for (int p : f)
      if (p >= 5) {
        // A hidden target must be hidden from rem[0] by some p in this loop.
        int x = candidate[rem[0]] % p;
        while (x % 6 != rx)
          x += p;
        if (!x)
          x += 6 * p;
        for (; x < n; x += 6 * p) {
          bool hidden = true;
          for (int i = 1; i < nm; ++i)
            if (gcd(abs(x - candidate[rem[i]]), y) == 1) {
              hidden = false;
              break;
            }
          if (!hidden)
            continue;
          for (int k : {0, 6, 7})
            if (gcd(x, abs(y - candidate[k])) == 1) {
              hidden = false;
              break;
            }
          if (hidden) {
            if (recent_holes.size() >= 32)
              recent_holes.pop_back();
            recent_holes.insert(recent_holes.begin(), {x, y});
            return false;
          }
        }
      }
  }
  // Boundaries are also required; gcd zero is self-observation.
  for (int t = 0; t < n; ++t)
    for (bool vert : {false, true}) {
      int x = vert ? 0 : t, y = vert ? t : 0;
      bool seen = false;
      for (int k = 0; k < 8; ++k) {
        bool v = k == 0 || k >= 6;
        int ox = v ? 0 : candidate[k], oy = v ? candidate[k] : 0;
        if (gcd(abs(x - ox), abs(y - oy)) <= 1) {
          seen = true;
          break;
        }
      }
      if (!seen) {
        if (recent_holes.size() >= 32)
          recent_holes.pop_back();
        recent_holes.insert(recent_holes.begin(), {x, y});
        return false;
      }
    }
  cout << "COVERS TARGET SQUARE side " << n << " with coordinates";
  for (int k = 0; k < 8; ++k)
    cout << " " << candidate[k];
  cout << endl;
  return true;
}
#include "eight_profile_completion.h"
bool leaf_actual(const ActualMasks &live, const State &state) {
  array<int, 8> cand{};
  cand[anchor] = 1;
  auto search = [&](auto &&self, int depth) -> bool {
    if (depth == 7)
      return physical_cover(cand);
    int k = order[depth];
    auto pos = domain[k][index_by_slot[k]];
    for (U t = live[k]; t; t &= t - 1) {
      int o = pos.first + per * __builtin_ctzll(t);
      bool ok = true;
      for (int p = 0; p < nq; ++p)
        if (!(state[k][p] >> (o % extra[p]) & 1)) {
          ok = false;
          break;
        }
      if (!ok)
        continue;
      cand[k] = o;
      if (self(self, depth + 1))
        return true;
    }
    return false;
  };
  return search(search, 0);
}
bool dfs(int depth, State state, ActualMasks live) {
  if (strong && !reduce_fourth(depth, state))
    return false;
  if (upper) {
    if (depth) {
      int k = order[depth - 1];
      int base = domain[k][index_by_slot[k]].first;
      live[k] = direct ? 1 : (U(1) << ((upper - 1 - base) / per + 1)) - 1;
    }
    if (!physical_filter(depth, live) || !sample_filter(depth, live))
      return false;
    for (int j = 0; j < depth; ++j) {
      int k = order[j];
      auto pos = domain[k][index_by_slot[k]];
      bool viable = false;
      for (U v = live[k]; v; v &= v - 1) {
        int o = pos.first + per * __builtin_ctzll(v);
        bool ok = true;
        for (int t = 0; t < nq; ++t)
          if (!(state[k][t] >> (o % extra[t]) & 1)) {
            ok = false;
            break;
          }
        if (ok) {
          viable = true;
          break;
        }
      }
      if (!viable)
        return false;
    }
  }
  if (direct && depth == 4)
    return completion::solve();
  if (depth == 7) {
    if (control && n == control_last)
      for (int k = 0; k < 8; ++k)
        for (int t = 0; t < nq; ++t) {
          if (!(state[k][t] & (uint32_t(1) << (actual[k] % extra[t]))))
            abort();
        }
    if (strong && !projections_possible(state))
      return false;
    return !upper || leaf_actual(live, state);
  }
  int c = order[depth], nw = words(c);
  array<U, 16> active{};
  fill(active.begin(), active.begin() + nw, ~U(0));
  int rem = domain[c].size() % 64;
  if (rem)
    active[nw - 1] = (U(1) << rem) - 1;
  for (int l = 0; l < depth; ++l) {
    int a = order[l];
    auto p = &pairs[a][c][index_by_slot[a] * nw];
    for (int w = 0; w < nw; ++w)
      active[w] &= p[w];
  }
  for (auto &r : rules)
    if (r.abc[2] == c) {
      auto p =
          &r.bits[(index_by_slot[r.abc[0]] * r.nb + index_by_slot[r.abc[1]]) *
                  nw];
      for (int w = 0; w < nw; ++w)
        active[w] &= p[w];
    }
  if (upper)
    restrict_domain(depth, c, active, live);
  for (int w = 0; w < nw; ++w)
    for (U u = active[w]; u; u &= u - 1) {
      index_by_slot[c] = 64 * w + __builtin_ctzll(u);
      if (trace && depth == 0 && index_by_slot[c] % 32 == 0)
        cerr << "anchor " << anchor << " first slot " << index_by_slot[c] << "/"
             << domain[c].size() << "; physical tuples " << examined << endl;
      if (dfs(depth + 1, state, live))
        return true;
    }
  return false;
}
bool possible(int an) {
  anchor = an;
  rules.clear();
  bool share[8][8]{};
  for (int x = 0; x < 6; ++x)
    for (int y = 0; y < 6; ++y) {
      vector<int> free;
      for (int k = 0; k < 8; ++k)
        if (!prefix_hits({x, y}, physical[k]))
          free.push_back(k);
      if (free.size() != 4)
        continue;
      for (int a : free)
        for (int b : free)
          share[a][b] = true;
      auto it = find(free.begin(), free.end(), an);
      if (it == free.end())
        continue;
      free.erase(it);
      rules.push_back({{free[0], free[1], free[2]}, {x, y}, {}, 0, 0});
    }
  for (int i = 0; i < 8; ++i)
    for (int j = i + 1; j < 8; ++j)
      if (!share[i][j])
        abort();
  Pos anchor_pos{1, {}};
  for (int p = 0; p < 3; ++p)
    anchor_pos.p[p] = projection(physical[an], primes[p]);
  for (int k = 0; k < 8; ++k) {
    domain[k].clear();
    if (k == an)
      continue;
    bool vert = (k == 0 || k >= 6);
    for (int u = 0; u < (direct ? upper : 385); ++u) {
      if (direct && u % 6 != physical[k].x + physical[k].y)
        continue;
      Pos pos{u, {}};
      Point o = vert ? Point{0, u} : Point{u, 0};
      for (int i = 0; i < 3; ++i)
        pos.p[i] = projection(o, primes[i]);
      int residue = physical[k].x + physical[k].y;
      int base = u;
      while (base % 6 != residue)
        base += 385;
      pos.first = base;
      if ((!upper || base < upper) &&
          (!control || (direct ? actual[k] : actual[k] % 385) == u) &&
          distinct(pos, anchor_pos) && !(vert && u % 5 == 0))
        domain[k].push_back(pos);
    }
  }
  choose_order();
  for (int a : order)
    for (int c : order)
      if (a != c) {
        int nw = words(c);
        pairs[a][c].assign(domain[a].size() * nw, 0);
        for (int i = 0; i < (int)domain[a].size(); ++i)
          for (int j = 0; j < (int)domain[c].size(); ++j)
            if (distinct(domain[a][i], domain[c][j]))
              pairs[a][c][i * nw + j / 64] |= U(1) << (j % 64);
      }
  for (auto &r : rules)
    if (!build_rule(r))
      return false;
  domain[anchor] = {anchor_pos};
  index_by_slot[anchor] = 0;
  State full{};
  for (auto &m : full)
    for (int t = 0; t < nq; ++t)
      m[t] = (uint32_t(1) << extra[t]) - 1;
  if (strong)
    prepare_fourth();
  if (upper)
    build_samples();
  if (direct) {
    completion::prepare();
    completion::reset_binary();
  }
  return dfs(0, full, {});
}
int main(int argc, char **argv) {
  trace = std::getenv("EIGHT_TRACE") != nullptr;
  if (argc < 2 || argc > 4)
    return 2;
  if (argc == 4) {
    direct = string(argv[2]) == "--direct";
    if (!direct && string(argv[2]) != "--upper")
      return 2;
    upper = stoi(argv[3]);
  }
  if (argc == 3) {
    if (string(argv[2]) == "--basic")
      strong = false;
    else if (string(argv[2]) == "--control-direct") {
      direct = true;
      control = true;
    } else if (string(argv[2]) == "--control")
      control = true;
    else
      return 2;
  }
  n = stoi(argv[1]);
  if (n < 2311 || n > 30031)
    return 2;
  if (direct && upper > 5760)
    return 2;
  if (upper && (upper < n || upper > 30031))
    return 2;
  check_shapes(0, 0);
  if (pass != 2)
    return 1;
  for (int i = 1; i <= per; ++i)
    warp[i % 6][i % 5][i % 7][i % 11] = i;
  if (control)
    upper = n;
  if (direct) {
    hidden_grid.assign(upper * upper, 0);
    vector<bool> composite(upper);
    for (int p = 2; p < upper; ++p)
      if (!composite[p]) {
        for (int x = p + p; x < upper; x += p)
          composite[x] = true;
        for (int x = 0; x < upper; x += p)
          for (int y = 0; y < upper; y += p)
            hidden_grid[x * upper + y] = 1;
      }
  }
  if (direct)
    hidden_grid[0] = 0; // self observation
  if (upper) {
    build_physical_lines();
    full_factors.resize(n);
    for (int p = 2; p < n; ++p)
      if (full_factors[p].empty())
        for (int v = p; v < n; v += p)
          full_factors[v].push_back(p);
    build_rows();
  }
  if (control) {
    if (n == 3302 || n == 3303) {
      control_last = 3302;
      control_anchor = 1;
      actual = {1962, 1, 2018, 2349, 1300, 2897, 2191, 2903};
    }
    if (n != control_last && (!direct || n != control_last + 1))
      return 2;
    if (!physical_control())
      return 1;
    if (possible(control_anchor) != (n == control_last))
      return 1;
    cout << "verified the requested side for the physical witness" << endl;
    return 0;
  }
  bool any = false;
  for (int a : {1, 6}) {
    bool yes = possible(a);
    cout << "anchor " << a << ": " << (yes ? "OPEN" : "EXCLUDED") << endl;
    any |= yes;
  }
  if (upper)
    cout << "physical tuples checked " << examined << endl;
  return any ? 10 : 20;
}
