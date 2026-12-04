// Search all six-sets up to reflection, simultaneously on an interval of squares.
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <numeric>
#include <vector>

constexpr int max_side = 231;
using Word = uint64_t;
using Point = std::pair<int, int>;
bool hidden(Point p, Point o) { return std::gcd(p.first - o.first, p.second - o.second) > 1; }

int main(int argc, char **argv) {
    if (argc != 3)
        return 2;
    int lo = std::atoi(argv[1]), hi = std::atoi(argv[2]);
    if (lo < 3 || lo > max_side || hi < 4 || hi > max_side)
        return 2;
    std::vector<Point> obs{{1, 1}};
    for (int i = 2; i <= hi; i++) {
        obs.emplace_back(1, i);
        obs.emplace_back(i, 1);
    }
    int m = obs.size();
    for (int anchor = 0; anchor <= 1; anchor++) {
        std::vector<std::pair<int, Point>> ranked;
        for (int x = 1; x <= lo; x++)
            for (int y = 1; y <= lo; y++) {
                Point p{x, y};
                if (!hidden(p, obs[anchor]))
                    continue;
                int score = 0;
                for (Point o : obs)
                    score += hidden(p, o);
                ranked.push_back({score, p});
            }
        std::sort(ranked.rbegin(), ranked.rend());
        std::vector<Point> core;
        for (auto entry : ranked)
            core.push_back(entry.second);
        int words = (core.size() + 63) / 64;
        std::vector<std::vector<Word>> mask(m, std::vector<Word>(words));
        for (int i = anchor + 1; i < m; i++)
            for (size_t j = 0; j < core.size(); j++)
                if (hidden(core[j], obs[i]))
                    mask[i][j / 64] |= Word(1) << (j % 64);
        // Transpose the hottest mask words so adjacent candidates are contiguous.
        constexpr int hot = 4;
        // 2*max_side-1 candidates, plus padding for one SIMD batch.
        std::array<std::array<Word, 2 * max_side + 16>, hot> head{};
        for (int i = anchor + 1; i < m; i++)
            for (int w = 0; w < std::min(hot, words); w++)
                head[w][i] = mask[i][w];
#pragma omp parallel for schedule(dynamic)
        for (int e = anchor + 5; e < m; e++) {
            uint64_t tested = 0;
            for (int d = anchor + 4; d < e; d++)
                for (int c = anchor + 3; c < d; c++) {
                    std::array<Word, hot> triple;
                    for (int w = 0; w < hot; w++)
                        triple[w] = head[w][e] & head[w][d] & head[w][c];
                    for (int b = anchor + 2; b < c; b++) {
                        std::array<Word, hot> prefix;
                        for (int w = 0; w < hot; w++)
                            prefix[w] = triple[w] & head[w][b];
                        tested += b - anchor - 1;
                        for (int base = anchor + 1; base < b; base += 16) {
                            unsigned possible = 0;
#pragma omp simd reduction(| : possible)
                            for (int j = 0; j < 16; j++) {
                                int i = base + j;
                                Word hits = 0;
                                for (int w = 0; w < hot; w++)
                                    hits |= prefix[w] & head[w][i];
                                possible |= unsigned(hits == 0) << j;
                            }
                            possible &= (1u << std::min(16, b - base)) - 1;
                            while (possible) {
                                int a = base + __builtin_ctz(possible);
                                possible &= possible - 1;
                                int w = hot;
                                for (; w < words; w++)
                                    if (mask[e][w] & mask[d][w] & mask[c][w] & mask[b][w] &
                                        mask[a][w])
                                        break;
                                if (w < words)
                                    continue;
#pragma omp critical
                                std::cout << "cover " << anchor << " " << a << " " << b << " " << c
                                          << " " << d << " " << e << "\n";
                            }
                        }
                    }
                }
#pragma omp critical
            std::cout << "batch " << anchor << " " << e << " " << tested << "\n";
        }
    }
}
