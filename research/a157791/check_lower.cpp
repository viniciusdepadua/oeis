// Exhaustively test every 4-observer subset. No optimizer/dependencies.
// A nonempty intersection of hidden-point masks rejects that subset.
// For n >= 3, absence of a 4-cover also excludes every smaller cover:
// any smaller cover could be extended to four distinct observers.
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <numeric>
#include <utility>
#include <vector>

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    int n = std::atoi(argv[1]);
    if (n < 3 || n > 1000) return 2;
    std::vector<std::pair<int,int>> observers;
    for (int y=1; y<=n; ++y) observers.emplace_back(1,y);
    for (int x=2; x<=n; ++x) observers.emplace_back(x,1);
    int m=observers.size(), words=(n*n+63)/64;
    std::vector<std::vector<uint64_t>> hidden(m, std::vector<uint64_t>(words));
    for (int i=0; i<m; ++i) {
        auto [u,v]=observers[i];
        for (int x=1; x<=n; ++x) for (int y=1; y<=n; ++y) {
            int bit=(x-1)*n+y-1;
            if (std::gcd(std::abs(x-u), std::abs(y-v))>1)
                hidden[i][bit/64] |= uint64_t(1) << (bit%64);
        }
    }
    uint64_t tested=0;
    std::vector<uint64_t> pair(words), triple(words);
    for (int a=0; a<m-3; ++a) for (int b=a+1; b<m-2; ++b) {
        for (int w=0; w<words; ++w) pair[w]=hidden[a][w]&hidden[b][w];
        for (int c=b+1; c<m-1; ++c) {
            for (int w=0; w<words; ++w) triple[w]=pair[w]&hidden[c][w];
            for (int d=c+1; d<m; ++d) {
                ++tested;
                bool rejected=false;
                for (int w=0; w<words; ++w) if (triple[w]&hidden[d][w]) {
                    rejected=true; break;
                }
                if (!rejected) {
                    std::cout << "{\"n\":" << n << ",\"four_cover_exists\":true,\"observers\":[";
                    bool first=true;
                    for (int i : {a,b,c,d}) {
                        if (!first) std::cout << ',';
                        auto [x,y]=observers[i];
                        std::cout << '[' << x << ',' << y << ']'; first=false;
                    }
                    std::cout << "]}\n";
                    return 1;
                }
            }
        }
    }
    std::cout << "{\"n\":" << n << ",\"four_cover_exists\":false,\"subsets_checked\":" << tested << "}\n";
}
