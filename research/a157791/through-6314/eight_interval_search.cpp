// Enumerate eight-observer covers that work for at least one side in [lo,hi].
// Build with C++17 and -O3. Add -DEIGHT_WIDE for upper sides above 3810.
// Pass the first and last side as positional arguments.
// The eight-observer profile theorem is used only to form the 1296 residue
// profiles. All subsequent constraints are necessary conditions from grid cells.
#include "interval_profile_search.h"

int main(int argc, char **argv) {
  if (argc != 3) {
    std::cerr << "Usage: eight_interval_search LO HI\n";
    return 2;
  }
  const int lo = std::stoi(argv[1]), hi = std::stoi(argv[2]);
  if (lo < 2311 || hi < lo || hi > 30 * (capacity - 1)) {
    std::cerr << "Require 2311 <= LO <= HI <= " << 30 * (capacity - 1) << "\n";
    return 2;
  }
  Geometry geometry(lo, hi);
  int profiles = 0;
  size_t witnesses = 0;
  // Up to swapping axes, H has the three residues 1,5,0 modulo 6 and V
  // the five residues 3,2,4,5,1. The H residues modulo 5 are nonzero
  // and distinct; all five V residues occur. H(1) or V(1) sees (0,0).
  for (int anchor : {0, 7}) {
    std::array<int, 4> horizontal = {1, 2, 3, 4};
    do {
      if (anchor == 0 && horizontal[0] != 1)
        continue;
      std::array<int, 5> vertical = {0, 1, 2, 3, 4};
      do {
        if (anchor == 7 && vertical[4] != 1)
          continue;
        const std::array<int, 8> mod6 = {1, 5, 0, 3, 2, 4, 5, 1};
        std::array<int, 8> r{};
        std::array<bool, 8> axis = {false, false, false, true,
                                    true,  true,  true,  true};
        for (int j = 0; j < 8; j++) {
          int target = j < 3 ? horizontal[j] : vertical[j - 3], x = mod6[j];
          while (x % 5 != target)
            x += 6;
          r[j] = x;
        }
        std::swap(r[0], r[anchor]);
        std::swap(axis[0], axis[anchor]);
        Profile<8> job(geometry, r, axis);
        job.run();
        witnesses += job.witnesses;
        ++profiles;
        if (profiles % 100 == 0)
          std::cerr << profiles << " profiles checked\n";
      } while (std::next_permutation(vertical.begin(), vertical.end()));
    } while (std::next_permutation(horizontal.begin(), horizontal.end()));
  }
  if (profiles != 1296)
    throw std::logic_error("profile count");
  std::cout << "COMPLETE " << lo << " " << hi << " profiles " << profiles
            << " witnesses " << witnesses << "\n";
}
