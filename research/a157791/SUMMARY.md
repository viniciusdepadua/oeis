# A157791: computationally certified extension through n=190

The published OEIS entry consulted ends at n=87. The consolidated candidate b-file extends it by 103 terms: **a(n)=5 for 88 <= n <= 162**, followed by **a(n)=6 for 163 <= n <= 190**. No claim of novelty beyond the consulted sources is made.

For 88 <= n <= 105, the five observers (1,1), (1,42), (1,44), (42,1), (44,1) cover each grid. The original C++ checker independently excludes all four-observer subsets for each of the 18 grids (1,005,266,649 subsets in total).

For 106 <= n <= 162, the five observers (1,1), (1,68), (1,72), (68,1), (72,1) cover the 162 X 162 grid and belong to every grid in this interval. The optimized JavaScript verifier and the independent C++ implementation each exclude all 445,145,680 = binomial(323,4) admissible quartets. Their 57 histogram entries agree, including 80,260,180 = binomial(211,4) initial quartets at n=106.

For each quartet Q, the lower-bound check uses the grid of side max(106, maxCoord(Q)). A point hidden from all four observers in that grid remains hidden in every larger grid where Q is admissible. Thus every quartet is excluded throughout its applicable range, without assuming that a(n) is monotone. Fewer than four observers are excluded by extending any purported smaller cover to four distinct observers.

Visibility uses gcd of coordinate differences <= 1, including coverage of an observer by itself, as in the existing OEIS program. The proof uses integer computations; optimizer timeouts are not used as lower-bound evidence. No formal proof-assistant verification is claimed.

For 163 <= n <= 190, adding (1,11) to the preceding five observers covers the entire 190 X 190 grid. Two exhaustive C++ implementations exclude all 63,461,484,450 = binomial(379,5) five-observer subsets, testing each subset Q in the grid of side max(163,maxCoord(Q)). All 28 histogram entries agree; the initial n=163 bin contains 29,296,150,065 = binomial(325,5) subsets. Smaller covers are excluded by augmentation to five distinct observers. This certifies **a(163)=6**, and all 28 values through 190.

Fresh complete executions of both five-subset verifiers matched both saved certificates and every histogram entry. Direct gcd coverage checks and positive controls at n=106 passed. See [the transition certificate, sources, and reproduction commands](extension163-190/README.md).

At n=191 this particular six-point configuration misses exactly (106,191) and (191,106). **No value for a(191) is claimed.**

See [the original evidence](README.md), [the new verifiers and reproduction commands](extension106-162/README.md), and [the audit](extension106-162/AUDIT.md). Fresh reruns of the optimized JavaScript and independent C++ verifiers agreed with all saved histogram entries, and all nine JavaScript tests passed on 2026-12-03.

The existing proposal is https://oeis.org/draft/A157791. Its live status determines whether the changes are pending or accepted.
