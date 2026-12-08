// Exact search for seven adjacent-side observers over an interval of grid sizes.
// Build with c++ -O3 -std=c++17 seven_range.cpp -o seven_range
// Run ./seven_range LOW HIGH [--classify|--all]. Exit 20 certifies exclusion
// throughout the interval. Exit 10 prints a cover. In classification mode,
// exit 0 reports every interval of covered and excluded sides. For a single
// side, --all prints every surviving assignment up to interchange of the axes.
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <map>
#include <numeric>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

using Word = std::uint64_t;
using Point = std::pair<int, int>;
using Pair = std::pair<int, int>;

struct Geometry {
  int low, high;
  std::vector<unsigned char> gcd_flags;
  std::vector<double> density;

  Geometry(int lo, int hi)
      : low(lo), high(hi), gcd_flags(std::size_t(hi) * hi), density(hi, 1) {
    std::vector<unsigned char> obstruction(hi);
    for (int p = 2; p < hi; ++p)
      if (density[p] == 1) {
        for (int k = p; k < hi; k += p)
          density[k] *= 1.0 - 1.0 / p;
        if (p >= 5 && 6LL * p * (p == 5 ? 7 : 5) < lo)
          for (int k = 0; k < hi; k += p)
            obstruction[k] = 2;
      }
    for (int x = 0; x < high; ++x)
      for (int y = 0; y < high; ++y) {
        int d = std::gcd(x, y);
        gcd_flags[std::size_t(x) * high + y] = (d > 1) | obstruction[d];
      }
  }

  Point observer(int index) const {
    if (index < high)
      return {index, 0};
    return {0, index - high + 1}; // The origin occurs only once.
  }

  int index(Point o) const {
    return o.second == 0 ? o.first : high + o.second - 1;
  }

  bool hidden(Point a, Point t) const { return flags(a, t) & 1; }

  int flags(Point a, Point t) const {
    return gcd_flags[std::size_t(std::abs(a.first - t.first)) * high +
                     std::abs(a.second - t.second)];
  }
};

bool same_class(Point a, Point b, int p) {
  return (a.first - b.first) % p == 0 && (a.second - b.second) % p == 0;
}

// A physical axis point has one of eleven types modulo 6.  A multiset of at
// most seven types fits in eleven base-eight digits, with no carries.
Word type_digit(Point u) {
  int type = u.second % 6 == 0 ? u.first % 6 : 5 + u.second % 6;
  return Word(1) << (3 * type);
}

struct Shape {
  bool possible = true;
  bool separate[7][7]{};

  explicit Shape(const std::array<Point, 7> &points) {
    for (int x = 0; x < 6; ++x)
      for (int y = 0; y < 6; ++y)
        if (x * y % 6 == 0) {
          std::array<int, 7> free{};
          int nfree = 0;
          for (int i = 0; i < 7; ++i)
            if (!same_class(points[i], {x, y}, 2) &&
                !same_class(points[i], {x, y}, 3))
              free[nfree++] = i;
          if (nfree <= 2) {
            possible = false;
            return;
          }
          // If four are hit, a small prime shared by two of the remaining
          // three and one further prime would complete an off-axis CRT
          // obstruction.
          if (nfree == 3)
            for (int i = 0; i < 3; ++i)
              for (int j = 0; j < i; ++j)
                separate[free[i]][free[j]] = separate[free[j]][free[i]] = true;
        }
  }
};

struct Counts {
  long long residual_pairs = 0, after_first_test = 0, full_sets = 0;
};

enum class SearchMode { First, Classify, AllSets };

struct Coverage {
  SearchMode mode;
  std::vector<int> next;

  Coverage(int high, SearchMode mode) : mode(mode), next(high + 2) {
    std::iota(next.begin(), next.end(), 0);
  }

  int unclassified(int n) {
    int root = n;
    while (next[root] != root)
      root = next[root];
    while (next[n] != n) {
      int old = n;
      n = next[n];
      next[old] = root;
    }
    return root;
  }

  void record(int start, int end) {
    for (int n = unclassified(start); n <= end; n = unclassified(n))
      next[n] = unclassified(n + 1);
  }
};

// Two of the four remaining observers lie in a fixed class modulo q.
// Every off-axis target in the class for the other prime must be seen by
// this pair if the anchor and the residual pair are all hidden from it.
struct Group {
  const Geometry &grid;
  std::vector<int> ids;
  std::vector<Point> targets;
  std::vector<std::vector<Word>> hidden_rows;
  std::vector<std::vector<Word>> visible_columns;

  Group(const Geometry &g, Point anchor, Point prefix, int q)
      : grid(g), hidden_rows(2 * g.high - 1) {
    int p = 6 / q;
    for (int i = 0; i < 2 * g.high - 1; ++i)
      if (same_class(g.observer(i), prefix, q))
        ids.push_back(i);
    int x0 = prefix.first % p, y0 = prefix.second % p;
    for (int x = x0 ? x0 : p; x < g.low; x += p)
      for (int y = y0 ? y0 : p; y < g.low; y += p)
        if (g.hidden(anchor, {x, y}))
          targets.emplace_back(x, y);
    // Try targets seen by a smaller fraction of each available arm first.
    // The totient fractions only choose the order, never the outcome.
    bool horizontal = prefix.second % q == 0, vertical = prefix.first % q == 0;
    auto density = [&](Point t) {
      return (horizontal ? g.density[t.second] : 0) +
             (vertical ? g.density[t.first] : 0);
    };
    std::stable_sort(targets.begin(), targets.end(),
                     [&](Point a, Point b) { return density(a) < density(b); });
    visible_columns.resize(targets.size());
  }

  const std::vector<Word> &hidden(int id) {
    auto &bits = hidden_rows[id];
    if (bits.empty()) {
      bits.resize((targets.size() + 63) / 64);
      Point o = grid.observer(id);
      for (std::size_t j = 0; j < targets.size(); ++j)
        if (grid.hidden(o, targets[j]))
          bits[j / 64] |= Word(1) << (j % 64);
    }
    return bits;
  }

  const std::vector<Word> &visible(std::size_t t) {
    auto &bits = visible_columns[t];
    if (bits.empty()) {
      bits.resize((ids.size() + 63) / 64);
      for (std::size_t j = 0; j < ids.size(); ++j)
        if (!grid.hidden(grid.observer(ids[j]), targets[t]))
          bits[j / 64] |= Word(1) << (j % 64);
    }
    return bits;
  }

  std::vector<Pair> pairs(Point anchor, Point a, Point b) {
    const auto &left = hidden(grid.index(a));
    const auto &right = hidden(grid.index(b));
    std::vector<std::pair<std::size_t, Word>> required;
    for (std::size_t w = 0; w < left.size(); ++w)
      if (Word mask = left[w] & right[w])
        required.emplace_back(w, mask);
    std::size_t first = required.empty()
                            ? targets.size()
                            : 64 * required.front().first +
                                  __builtin_ctzll(required.front().second);
    auto sees_first = [&](std::size_t i) {
      return first == targets.size() ||
             (visible(first)[i / 64] >> (i % 64) & 1);
    };
    std::vector<Word> allowed((ids.size() + 63) / 64);
    for (std::size_t i = 0; i < ids.size(); ++i) {
      Point o = grid.observer(ids[i]);
      if (!same_class(o, anchor, 210) && !same_class(o, a, 210) &&
          !same_class(o, b, 210))
        allowed[i / 64] |= Word(1) << (i % 64);
    }

    std::vector<Pair> result;
    for (std::size_t i = 0; i < ids.size(); ++i) {
      if (!(allowed[i / 64] >> (i % 64) & 1) || !sees_first(i))
        continue;
      const auto &missed = hidden(ids[i]);
      auto partners = allowed;
      // The column scan prunes many partners at once. When few remain,
      // test them separately against every required target by row.
      int count = int(ids.size());
      for (auto [w, mask] : required) {
        for (Word f = mask & missed[w]; f && count > 12; f &= f - 1) {
          const auto &show = visible(64 * w + __builtin_ctzll(f));
          count = 0;
          for (std::size_t k = 0; k < partners.size(); ++k) {
            partners[k] &= show[k];
            count += __builtin_popcountll(partners[k]);
          }
        }
        if (count <= 12)
          break;
      }
      for (std::size_t k = 0; k < partners.size(); ++k) {
        for (Word f = partners[k]; f; f &= f - 1) {
          std::size_t j = 64 * k + __builtin_ctzll(f);
          if ((j < i && sees_first(j)) ||
              same_class(grid.observer(ids[i]), grid.observer(ids[j]), 210))
            continue;
          if (count <= 12) {
            const auto &other = hidden(ids[j]);
            if (std::any_of(
                    required.begin(), required.end(), [&](const auto &row) {
                      return row.second & missed[row.first] & other[row.first];
                    }))
              continue;
          }
          result.emplace_back(std::min(ids[i], ids[j]),
                              std::max(ids[i], ids[j]));
        }
      }
    }
    return result;
  }
};

// Precompute actual gcd incidences on concentric borders of a square.  The
// first five points recur while the last pair changes.  Save the target words
// hidden from these five, then intersect the masks of the remaining two.
struct SquareMasks {
  const Geometry &grid;
  const int limit;
  Point anchor;
  std::vector<Point> targets;
  std::vector<std::size_t> ends;
  std::vector<std::vector<Word>> masks;
  std::vector<std::pair<std::size_t, Word>> hidden_three, hidden_five;
  std::array<int, 4> last{-1, -1, -1, -1};

  SquareMasks(const Geometry &g, Point a)
      : grid(g), limit(std::min(g.high, 1024)), anchor(a), ends(limit + 1),
        masks(2 * g.high - 1) {
    for (int t = 0; t < limit; ++t) {
      for (int i = 0; i <= t; ++i)
        if (g.hidden(a, {i, t}))
          targets.emplace_back(i, t);
      for (int i = 0; i < t; ++i)
        if (g.hidden(a, {t, i}))
          targets.emplace_back(t, i);
      ends[t + 1] = targets.size();
    }
  }
  const std::vector<Word> &row(int id) {
    auto &bits = masks[id];
    if (bits.empty()) {
      bits.resize((targets.size() + 63) / 64);
      Point o = grid.observer(id);
      for (std::size_t i = 0; i < targets.size(); ++i)
        if (grid.hidden(o, targets[i]))
          bits[i / 64] |= Word(1) << (i % 64);
    }
    return bits;
  }
  bool find(int side, const std::array<Point, 7> &q, Point &missed) {
    std::array<int, 4> ids;
    for (int i = 0; i < 4; ++i)
      ids[i] = grid.index(q[i + 1]);
    if (ids[0] != last[0] || ids[1] != last[1]) {
      const auto &a = row(ids[0]);
      const auto &b = row(ids[1]);
      hidden_three.clear();
      for (std::size_t w = 0; w < a.size(); ++w)
        if (Word bits = a[w] & b[w])
          hidden_three.emplace_back(w, bits);
      last[2] = -1;
    }
    if (ids[2] != last[2] || ids[3] != last[3]) {
      const auto &a = row(ids[2]);
      const auto &b = row(ids[3]);
      hidden_five.clear();
      for (auto [w, mask] : hidden_three)
        if (Word bits = mask & a[w] & b[w])
          hidden_five.emplace_back(w, bits);
    }
    last = ids;
    const auto &a = row(grid.index(q[5]));
    const auto &b = row(grid.index(q[6]));
    std::size_t end = ends[std::min(side, limit)];
    for (auto [w, mask] : hidden_five) {
      if (64 * w >= end)
        break;
      if (Word bits = mask & a[w] & b[w]) {
        std::size_t k = 64 * w + __builtin_ctzll(bits);
        if (k < end) {
          missed = targets[k];
          return true;
        }
      }
    }
    return false;
  }
};

bool exact_cover(const Geometry &g, const std::array<Point, 7> &points,
                 std::vector<Point> &holes, Coverage &coverage,
                 SquareMasks &grid_masks) {
  int side = g.low;
  for (std::size_t i = 0; i < points.size(); ++i) {
    const auto [x, y] = points[i];
    side = std::max(side, 1 + std::max(x, y));
    for (std::size_t j = 0; j < i; ++j)
      if (same_class(points[i], points[j], 210))
        return false;
  }
  int smallest = side;
  if (coverage.mode == SearchMode::Classify)
    side = coverage.unclassified(side);
  if (side > g.high)
    return false;
  auto misses = [&](Point t) {
    return std::all_of(points.begin(), points.end(),
                       [&](Point o) { return g.hidden(o, t); });
  };
  for (std::size_t i = 0; i < holes.size(); ++i) {
    Point t = holes[i];
    if (t.first < side && t.second < side && misses(t)) {
      if (i)
        std::swap(holes[i], holes[i - 1]);
      return false;
    }
  }
  Point obstruction;
  if (grid_masks.find(side, points, obstruction)) {
    if (holes.size() == 192)
      holes.pop_back();
    holes.insert(holes.begin(), obstruction);
    return false;
  }
  if (side > grid_masks.limit)
    for (int x = 0; x < side; ++x)
      for (int y = 0; y < side; ++y)
        if (misses({x, y})) {
          if (holes.size() == 192)
            holes.pop_back();
          holes.insert(holes.begin(), {x, y});
          return false;
        }
  int last = side;
  if (coverage.mode == SearchMode::AllSets) {
    std::cout << "SET";
    for (auto [x, y] : points)
      std::cout << ' ' << x - y;
    std::cout << '\n';
    return false;
  }
  if (coverage.mode == SearchMode::Classify) {
    for (; last < g.high; ++last) {
      bool failed = false;
      for (int i = 0; i <= last && !failed; ++i)
        failed = misses({i, last}) || misses({last, i});
      if (failed)
        break;
    }
    coverage.record(smallest, last);
    std::cout << "cover " << smallest << ".." << last;
  } else {
    std::cout << "cover at side " << side;
  }
  for (auto [x, y] : points)
    std::cout << " (" << x << ',' << y << ')';
  std::cout << std::endl;
  return coverage.mode == SearchMode::First || coverage.unclassified(g.low) > g.high;
}

bool search_prefix(const Geometry &g, Point anchor, Point prefix,
                   Counts &counts, Coverage &coverage,
                   SquareMasks &grid_masks) {
  std::vector<Point> interior, edge;
  for (int x = prefix.first; x < g.low; x += 6)
    for (int y = prefix.second; y < g.low; y += 6) {
      if (g.hidden(anchor, {x, y}))
        (x && y ? interior : edge).emplace_back(x, y);
    }
  std::vector<Point> possible;
  for (int i = 0; i < 2 * g.high - 1; ++i) {
    Point u = g.observer(i);
    if (!same_class(u, prefix, 2) && !same_class(u, prefix, 3) &&
        !same_class(u, anchor, 210))
      possible.push_back(u);
  }
  auto words = (interior.size() + 63) / 64;
  std::vector<Word> rows(possible.size() * words);
  for (std::size_t i = 0; i < possible.size(); ++i)
    for (std::size_t j = 0; j < interior.size(); ++j)
      if (g.hidden(possible[i], interior[j]))
        rows[i * words + j / 64] |= Word(1) << (j % 64);
  std::vector<std::pair<Point, Point>> unresolved;
  for (std::size_t i = 0; i < possible.size(); ++i)
    for (std::size_t j = i + 1; j < possible.size(); ++j) {
      Point a = possible[i], b = possible[j];
      if (same_class(a, b, 210))
        continue;
      ++counts.residual_pairs;
      std::size_t w = 0;
      while (w < words && !(rows[i * words + w] & rows[j * words + w]))
        ++w;
      if (w < words)
        continue;
      // At most the four still unspecified observers can occupy these edge
      // targets.
      std::array<int, 4> projections{};
      int seen = 0;
      bool excluded = false;
      for (Point t : edge) {
        if (!g.hidden(a, t) || !g.hidden(b, t))
          continue;
        int key = t.first % 210 * 210 + t.second % 210;
        if (seen == 4 || same_class(t, a, 210) || same_class(t, b, 210) ||
            same_class(t, anchor, 210) ||
            std::find(projections.begin(), projections.begin() + seen, key) !=
                projections.begin() + seen) {
          excluded = true;
          break;
        }
        projections[seen++] = key;
      }
      if (!excluded)
        unresolved.emplace_back(a, b);
    }
  counts.after_first_test += unresolved.size();
  if (unresolved.empty())
    return false;
  Group three(g, anchor, prefix, 3), two(g, anchor, prefix, 2);
  std::vector<Point> holes;
  std::map<std::array<int, 7>, Shape> shapes;
  auto by_type = [&](const std::vector<Pair> &pairs) {
    std::map<Word, std::vector<Pair>> buckets;
    for (auto [i, j] : pairs) {
      if (type_digit(g.observer(i)) > type_digit(g.observer(j)))
        std::swap(i, j);
      buckets[type_digit(g.observer(i)) + type_digit(g.observer(j))]
          .emplace_back(i, j);
    }
    return buckets;
  };
  for (auto [a, b] : unresolved) {
    auto first = three.pairs(anchor, a, b);
    if (first.empty())
      continue;
    auto second = two.pairs(anchor, a, b);
    if (second.empty())
      continue;
    auto first_types = by_type(first), second_types = by_type(second);
    for (const auto &[u, left] : first_types)
      for (const auto &[v, right] : second_types) {
        auto [i0, i1] = left.front();
        auto [j0, j1] = right.front();
        std::array<Point, 7> pts{
            anchor,        a, b, g.observer(i0), g.observer(i1), g.observer(j0),
            g.observer(j1)};
        std::array<int, 7> key;
        for (int i = 0; i < 7; ++i)
          key[i] = 6 * (pts[i].first % 6) + pts[i].second % 6;
        const auto &shape = shapes.try_emplace(key, pts).first->second;
        auto clash = [&](int i, int j) {
          return shape.separate[i][j] && (g.flags(pts[i], pts[j]) & 2);
        };
        if (!shape.possible || clash(0, 1) || clash(0, 2) || clash(1, 2))
          continue;
        auto admissible = [&](const std::vector<Pair> &list, int pos) {
          std::vector<std::pair<Point, Point>> keep;
          for (auto [i, j] : list) {
            pts[pos] = g.observer(i);
            pts[pos + 1] = g.observer(j);
            if (clash(pos, pos + 1))
              continue;
            bool reject = false;
            for (int k = 0; k < 3; ++k)
              reject |= clash(k, pos) || clash(k, pos + 1);
            if (!reject)
              keep.emplace_back(pts[pos], pts[pos + 1]);
          }
          return keep;
        };
        const auto left_ok = admissible(left, 3);
        if (left_ok.empty())
          continue;
        const auto right_ok = admissible(right, 5);
        for (auto left_pair : left_ok)
          for (auto right_pair : right_ok) {
            std::tie(pts[3], pts[4]) = left_pair;
            std::tie(pts[5], pts[6]) = right_pair;
            if (clash(3, 5) || clash(3, 6) || clash(4, 5) || clash(4, 6))
              continue;
            ++counts.full_sets;
            if (exact_cover(g, pts, holes, coverage, grid_masks))
              return true;
          }
      }
  }
  return false;
}

int main(int argc, char **argv) {
  bool classify = argc == 4 && std::string(argv[3]) == "--classify";
  bool list_all = argc == 4 && std::string(argv[3]) == "--all";
  if (argc != 3 && !classify && !list_all) {
    std::cerr << "seven_range LOW HIGH [--classify|--all]\n";
    return 2;
  }
  int low = std::stoi(argv[1]), high = std::stoi(argv[2]);
  if (low < 211 || high < low) {
    std::cerr << "require 211 <= LOW <= HIGH\n";
    return 2;
  }
  if (list_all && low != high) {
    std::cerr << "--all requires a single side (LOW = HIGH)\n";
    return 2;
  }
  Geometry grid(low, high);
  Counts counts;
  SearchMode mode = SearchMode::First;
  if (classify)
    mode = SearchMode::Classify;
  if (list_all)
    mode = SearchMode::AllSets;
  Coverage coverage(high, mode);
  for (int b = 0; b <= 1; ++b) {
    SquareMasks grid_masks(grid, {0, b});
    for (int r = 0; r < 6; ++r)
      for (int s = 0; s < 6; ++s) {
        if (r * s % 6 || (classify && coverage.unclassified(low) > high))
          continue;
        if (search_prefix(grid, {0, b}, {r, s}, counts, coverage, grid_masks) &&
            !classify)
          return 10;
      }
  }
  if (list_all) {
    std::cout << "COMPLETE " << high << '\n';
    return 0;
  }
  if (classify) {
    for (int start = low; start <= high;) {
      bool found = coverage.unclassified(start) != start;
      int end = start;
      while (end < high && (coverage.unclassified(end + 1) != end + 1) == found)
        ++end;
      std::cout << (found ? "COVERED " : "EXCLUDED ") << start << ".." << end
                << '\n';
      start = end + 1;
    }
    return 0;
  }
  std::cout << "UNSAT " << low << ".." << high << ", residual pairs "
            << counts.residual_pairs << ", pairs requiring group tests "
            << counts.after_first_test << ", full candidate tuples "
            << counts.full_sets << '\n';
  return 20;
}
