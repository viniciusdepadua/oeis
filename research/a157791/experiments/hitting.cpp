// Restricted-point branching for the L-board. A growing core learns hidden points
// only from candidate covers. A fixed core is also accepted on standard input.
#include <algorithm>
#include <array>
#include <bitset>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <numeric>
#include <stdexcept>
#include <string>
#include <vector>

using Mask = std::bitset<512>;
struct Row {
    int x, y;
    Mask visible;
};
struct Search {
    int limit, budget;
    bool learn;
    std::vector<Row> grid, core;
    std::uint64_t nodes = 0;

    Search(int side, int n, int k, bool discover) : limit(n), budget(k), learn(discover) {
        auto make_row = [n](int x, int y) {
            Row r{x, y, {}};
            for (int i = 1; i <= n; i++)
                r.visible[i - 1] = std::gcd(x - i, y - 1) <= 1;
            for (int i = 2; i <= n; i++)
                r.visible[n + i - 2] = std::gcd(x - 1, y - i) <= 1;
            return r;
        };
        if (learn) {
            for (int x = 1; x <= side; x++)
                for (int y = 1; y <= side; y++)
                    grid.push_back(make_row(x, y));
            std::stable_sort(grid.begin(), grid.end(), [](const Row &a, const Row &b) {
                return a.visible.count() < b.visible.count();
            });
        } else {
            int x, y;
            while (std::cin >> x) {
                if (!(std::cin >> y) || x < 1 || x > side || y < 1 || y > side)
                    throw std::runtime_error("invalid core point");
                core.push_back(make_row(x, y));
            }
            if (!std::cin.eof())
                throw std::runtime_error("invalid core file");
        }
    }
    bool counterexample(const Mask &chosen) {
        if (learn)
            for (const Row &r : grid)
                if ((r.visible & chosen).none()) {
                    core.push_back(r);
                    return true;
                }
        return false;
    }

    bool solve(Mask chosen, Mask available, int left) {
        ++nodes;
        Mask options = available;
        bool uncovered = false;
        size_t best = available.size() + 1;
        for (const Row &r : core) {
            if ((chosen & r.visible).any())
                continue;
            uncovered = true;
            if (left == 1) {
                options &= r.visible;
            } else {
                auto possible = available & r.visible;
                if (possible.count() < best) {
                    best = possible.count();
                    options = possible;
                }
            }
            if (options.none())
                return false;
        }
        if (!uncovered) {
            if (!counterexample(chosen))
                return true;
            options &= core.back().visible;
        }
        for (int i = 0; i < 2 * limit - 1; i++)
            if (options[i]) {
                chosen.set(i);
                available.reset(i);
                if (left == 1) {
                    if (!counterexample(chosen))
                        return true;
                    options &= core.back().visible;
                } else if (solve(chosen, available, left - 1))
                    return true;
                chosen.reset(i);
            }
        return false;
    }
};

int main(int argc, char **argv) {
    if (argc != 5)
        return 2;
    int side = std::atoi(argv[1]), limit = std::atoi(argv[2]), k = std::atoi(argv[3]);
    std::string mode = argv[4];
    if (side < 1 || limit < 1 || limit > 256 || k < 1 || (mode != "learn" && mode != "fixed"))
        return 2;
    Search search(side, limit, k, mode == "learn");
    Mask all;
    for (int i = 0; i < 2 * limit - 1; i++)
        all.set(i);
    auto start = std::chrono::steady_clock::now();
    bool sat = search.solve({}, all, k);
    std::cerr << (sat ? "SAT" : "UNSAT") << " nodes " << search.nodes << " rows "
              << search.core.size() << " seconds "
              << std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count()
              << "\n";
    if (mode == "learn")
        for (auto &r : search.core)
            std::cout << r.x << " " << r.y << "\n";
    return sat ? 10 : 20;
}
