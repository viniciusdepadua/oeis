// Completion of the last three physical slots after four slots and the
// anchor are fixed. Included after physical_cover in eight_profile_bound.cpp.
namespace completion {
using B = std::array<U, 16>;
constexpr int each_prefix = 1024;
std::vector<Point> target;
std::vector<std::vector<U>> hidden[8];
std::vector<B> visibility[3];
B residue[3][5];
std::array<std::array<unsigned char, 900>, 125> eligible;
int pop(const B &b) {
  int n = 0;
  for (U w : b)
    n += __builtin_popcountll(w);
  return n;
}
bool intersection(B &b, const B &c) {
  U any = 0;
  for (int i = 0; i < 16; ++i) {
    b[i] &= c[i];
    any |= b[i];
  }
  return any != 0;
}
void prepare() {
  target.clear();
  using Item = std::tuple<double, int, int>;
  std::priority_queue<Item, std::vector<Item>, std::greater<Item>> keep[36];
  std::vector<double> rate(n);
  for (int i = 1; i < n; ++i)
    for (int p : full_factors[i])
      if (p >= 5)
        rate[i] += 1. / p;
  for (int x = 1; x < n; ++x)
    for (int y = 1; y < n; ++y)
      if (blind_physical(anchor, 1, x, y)) {
        double score = 1.;
        for (int j = 0; j < 4; ++j) {
          int k = order[j];
          if (!prefix_hits({x % 6, y % 6}, physical[k]))
            score *= rate[k == 0 || k >= 6 ? x : y];
        }
        if (!score)
          continue;
        uint32_t h = uint32_t(x) * 2246822519u + uint32_t(y) * 3266489917u;
        h ^= h >> 13;
        score *= 0.25 + double(h) / 4294967296.;
        auto &q = keep[6 * (x % 6) + y % 6];
        Item z{score, x, y};
        if (q.size() < each_prefix)
          q.push(z);
        else if (z > q.top()) {
          q.pop();
          q.push(z);
        }
      }
  for (auto &q : keep)
    while (!q.empty()) {
      auto [s, x, y] = q.top();
      q.pop();
      target.push_back({x, y});
    }
  int m = (target.size() + 63) / 64;
  for (int j = 0; j < 7; ++j) {
    int k = order[j];
    auto &rows = hidden[k];
    rows.assign(domain[k].size(), std::vector<U>(m));
    if (j >= 4) {
      visibility[j - 4].assign(target.size(), {});
      for (auto &b : residue[j - 4])
        b.fill(0);
    }
    for (int a = 0; a < (int)rows.size(); ++a) {
      int o = domain[k][a].first;
      if (j >= 4)
        residue[j - 4][o % 5][a / 64] |= U(1) << (a % 64);
      for (int z = 0; z < (int)target.size(); ++z) {
        auto p = target[z];
        if (blind_physical(k, o, p.x, p.y))
          rows[a][z / 64] |= U(1) << (z % 64);
        else if (j >= 4)
          visibility[j - 4][z][a / 64] |= U(1) << (a % 64);
      }
    }
  }
  for (int p = 0; p < 125; ++p)
    for (int x = 0; x < 30; ++x)
      for (int y = 0; y < 30; ++y) {
        int f = p, r = 0;
        for (int j = 0; j < 3; ++j) {
          int k = order[4 + j], t = physical[k].x + physical[k].y;
          while (t % 5 != f % 5)
            t += 6;
          f /= 5;
          bool vert = k == 0 || k >= 6;
          if (gcd(gcd(abs(x - (vert ? 0 : t)), abs(y - (vert ? t : 0))), 30) ==
              1)
            r |= 1 << j;
        }
        eligible[p][30 * x + y] = r;
      }
}
struct Hole {
  int id, prefix;
};
struct Learned {
  int prefix;
  bool interior;
  B visible[3]{};
  explicit Learned(Point t)
      : prefix(30 * (t.x % 30) + t.y % 30), interior(t.x && t.y) {
    for (int j = 0; j < 3; ++j) {
      int k = order[4 + j];
      for (int a = 0; a < (int)domain[k].size(); ++a)
        if (!blind_physical(k, domain[k][a].first, t.x, t.y))
          visible[j][a / 64] |= U(1) << (a % 64);
    }
  }
};
// Binary tests after the seven free residues modulo five are known.
// Four complementary slots can be blind modulo six, one further slot
// modulo five, and the fixed anchor by its actual coordinates. On such
// a target one of the two remaining physical positions has to see.
struct Binary {
  int a, b;
  std::vector<std::array<U, 4>> rows;
};
std::map<std::array<int, 6>, Binary> cached_binary;
std::map<int, std::vector<const Binary *>> cached_profiles;
std::vector<int> groups[8][5], local_index[8];
void reset_binary() {
  cached_binary.clear();
  cached_profiles.clear();
  for (int k : order) {
    for (auto &g : groups[k])
      g.clear();
    local_index[k].resize(domain[k].size());
    for (int i = 0; i < (int)domain[k].size(); ++i) {
      auto &g = groups[k][domain[k][i].first % 5];
      local_index[k][i] = g.size();
      g.push_back(i);
    }
  }
}
bool accepted(const Binary &r, int a_idx, int b_idx) {
  int j = local_index[r.b][b_idx];
  return r.rows[local_index[r.a][a_idx]][j / 64] >> (j % 64) & 1;
}
const Binary *binary(int a, int b, int ra, int rb, int rx, int ry) {
  auto inserted = cached_binary.try_emplace({a, b, ra, rb, rx, ry});
  Binary &R = inserted.first->second;
  if (!inserted.second)
    return &R;
  R.a = a;
  R.b = b;
  auto &ga = groups[a][ra];
  auto &gb = groups[b][rb];
  R.rows.resize(ga.size());
  for (auto &row : R.rows)
    row.fill(~U(0));
  for (int x = rx ? rx : 30; x < n; x += 30)
    for (int y = ry ? ry : 30; y < n; y += 30) {
      if (!blind_physical(anchor, 1, x, y))
        continue;
      std::array<U, 4> miss{};
      bool any = false;
      for (int j = 0; j < (int)gb.size(); ++j)
        if (blind_physical(b, domain[b][gb[j]].first, x, y)) {
          miss[j / 64] |= U(1) << (j % 64);
          any = true;
        }
      if (!any)
        continue;
      for (int i = 0; i < (int)ga.size(); ++i)
        if (blind_physical(a, domain[a][ga[i]].first, x, y))
          for (int w = 0; w < 4; ++w)
            R.rows[i][w] &= ~miss[w];
    }
  return &R;
}
const std::vector<const Binary *> &
binary_profile(const std::array<int, 8> &coeff) {
  int key = 0;
  for (int k : order)
    key = 5 * key + coeff[k];
  auto result = cached_profiles.try_emplace(key);
  auto &list = result.first->second;
  if (!result.second)
    return list;
  Point mod[8];
  for (int k = 0; k < 8; ++k) {
    int t = physical[k].x + physical[k].y;
    while (t % 5 != coeff[k])
      t += 6;
    mod[k] = (k == 0 || k >= 6) ? Point{0, t} : Point{t, 0};
  }
  for (int x = 0; x < 30; ++x)
    for (int y = 0; y < 30; ++y) {
      int a = -1, b = -1, count = 0;
      for (int k : order)
        if (gcd(gcd(abs(x - mod[k].x), abs(y - mod[k].y)), 30) == 1) {
          if (!count)
            a = k;
          else if (count == 1)
            b = k;
          ++count;
        }
      if (count == 2) {
        if (a > b)
          std::swap(a, b);
        list.push_back(binary(a, b, coeff[a], coeff[b], x, y));
      }
    }
  return list;
}
bool solve() {
  std::array<int, 8> candidate{};
  candidate[anchor] = 1;
  const std::vector<U> *core[4];
  for (int j = 0; j < 4; ++j) {
    int k = order[j], id = index_by_slot[k];
    core[j] = &hidden[k][id];
    candidate[k] = domain[k][id].first;
  }
  std::vector<Hole> holes;
  for (int w = 0; w < (int)core[0]->size(); ++w)
    for (U f = (*core[0])[w] & (*core[1])[w] & (*core[2])[w] & (*core[3])[w]; f;
         f &= f - 1) {
      int i = w * 64 + __builtin_ctzll(f);
      auto p = target[i];
      holes.push_back({i, 30 * (p.x % 30) + p.y % 30});
    }
  std::vector<Learned> learned;
  B choices[3][5];
  int used[3]{};
  for (int j = 0; j < 3; ++j) {
    int k = order[4 + j];
    for (int r = 0; r < 5; ++r) {
      choices[j][r] = residue[j][r];
      for (int l = 0; l < 4; ++l) {
        int a = order[l];
        auto p = &pairs[a][k][index_by_slot[a] * words(k)];
        for (int w = 0; w < words(k); ++w)
          choices[j][r][w] &= p[w];
      }
      if (pop(choices[j][r]))
        used[j] |= 1 << r;
    }
    if (!used[j])
      return false;
  }
  for (int p = 0; p < 125; ++p) {
    int r[3] = {p % 5, p / 5 % 5, p / 25};
    bool ok = true;
    for (int j = 0; j < 3; ++j)
      ok &= (used[j] >> r[j]) & 1;
    for (int i = 0; i < 3; ++i)
      for (int j = 0; j < i; ++j) {
        int a = order[4 + i], b = order[4 + j];
        bool va = a == 0 || a >= 6, vb = b == 0 || b >= 6;
        if (r[i] == r[j] && (va == vb || r[i] == 0))
          ok = false;
      }
    if (!ok)
      continue;
    auto coeff = candidate;
    for (int q = 0; q < 4; ++q)
      coeff[order[q]] %= 5;
    for (int q = 0; q < 3; ++q)
      coeff[order[4 + q]] = r[q];
    auto &binary_rules = binary_profile(coeff);
    B supported[3] = {choices[0][r[0]], choices[1][r[1]], choices[2][r[2]]};
    int tail[8];
    std::fill(tail, tail + 8, -1);
    for (int q = 0; q < 3; ++q)
      tail[order[4 + q]] = q;
    std::vector<const Binary *> between[3][3];
    for (auto rel : binary_rules) {
      int a = rel->a, b = rel->b, ia = tail[a], ib = tail[b];
      if (ia == -1 && ib == -1) {
        if (!accepted(*rel, index_by_slot[a], index_by_slot[b])) {
          ok = false;
          break;
        }
      } else if (ia < 0 || ib < 0) {
        int t = ia < 0 ? ib : ia, k = order[4 + t];
        bool nonzero = false;
        for (int w = 0; w < words(k); ++w) {
          for (U f = supported[t][w]; f; f &= f - 1) {
            int v = w * 64 + __builtin_ctzll(f);
            if (!accepted(*rel, ia < 0 ? index_by_slot[a] : v,
                          ib < 0 ? index_by_slot[b] : v))
              supported[t][w] &= ~(U(1) << (v % 64));
          }
          nonzero |= supported[t][w] != 0;
        }
        if (!nonzero) {
          ok = false;
          break;
        }
      } else {
        between[ia][ib].push_back(rel);
        between[ib][ia].push_back(rel);
      }
    }
    if (!ok)
      continue;
  refine:
    B allowed[3] = {supported[0], supported[1], supported[2]};
    for (auto &h : learned) {
      int m = h.interior ? eligible[p][h.prefix] : 7;
      if (!m) {
        ok = false;
        break;
      }
      if (!(m & (m - 1))) {
        int j = __builtin_ctz(m);
        if (!intersection(allowed[j], h.visible[j])) {
          ok = false;
          break;
        }
      }
    }
    if (!ok)
      continue;
    for (auto h : holes) {
      int m = eligible[p][h.prefix];
      if (!m) {
        ok = false;
        break;
      }
      if ((m & (m - 1)) == 0) {
        int j = __builtin_ctz(m);
        if (!intersection(allowed[j], visibility[j][h.id])) {
          ok = false;
          break;
        }
      }
    }
    if (!ok)
      continue;
    std::array<int, 3> perm{0, 1, 2};
    std::sort(perm.begin(), perm.end(),
              [&](int a, int b) { return pop(allowed[a]) < pop(allowed[b]); });
    int i = perm[0], j = perm[1], l = perm[2], a = order[4 + i],
        b = order[4 + j], c = order[4 + l];
    for (int w = 0; w < words(a); ++w)
      for (U f = allowed[i][w]; f; f &= f - 1) {
        int aa = w * 64 + __builtin_ctzll(f);
        candidate[a] = domain[a][aa].first;
        auto &ah = hidden[a][aa];
        auto ab = &pairs[a][b][aa * words(b)], ac = &pairs[a][c][aa * words(c)];
        for (int w2 = 0; w2 < words(b); ++w2)
          for (U f2 = allowed[j][w2] & ab[w2]; f2; f2 &= f2 - 1) {
            int bb = w2 * 64 + __builtin_ctzll(f2);
            candidate[b] = domain[b][bb].first;
            bool ab_good = true;
            for (auto rel : between[i][j])
              if (!accepted(*rel, rel->a == a ? aa : bb,
                            rel->a == a ? bb : aa)) {
                ab_good = false;
                break;
              }
            if (!ab_good)
              continue;
            auto &bh = hidden[b][bb];
            auto bc = &pairs[b][c][bb * words(c)];
            B z = allowed[l];
            for (int zt = 0; zt < words(c); ++zt)
              z[zt] &= ac[zt] & bc[zt];
            for (auto &h : learned) {
              if (!(h.visible[i][aa / 64] >> (aa % 64) & 1) &&
                  !(h.visible[j][bb / 64] >> (bb % 64) & 1))
                if (!intersection(z, h.visible[l]))
                  break;
            }
            for (auto h : holes) {
              int v = h.id;
              if (((ah[v / 64] & bh[v / 64]) >> (v % 64)) & 1) {
                if (!intersection(z, visibility[l][v]))
                  break;
              }
            }
            for (int w3 = 0; w3 < words(c); ++w3)
              for (U f3 = z[w3]; f3; f3 &= f3 - 1) {
                int cc = w3 * 64 + __builtin_ctzll(f3);
                candidate[c] = domain[c][cc].first;
                bool ac_good = true;
                for (auto rel : between[i][l])
                  if (!accepted(*rel, rel->a == a ? aa : cc,
                                rel->a == a ? cc : aa)) {
                    ac_good = false;
                    break;
                  }
                for (auto rel : between[j][l])
                  if (!accepted(*rel, rel->a == b ? bb : cc,
                                rel->a == b ? cc : bb)) {
                    ac_good = false;
                    break;
                  }
                if (!ac_good)
                  continue;
                if (physical_cover(candidate))
                  return true;
                learned.emplace_back(recent_holes.front());
                goto refine;
              }
          }
      }
  }
  return false;
}
} // namespace completion
