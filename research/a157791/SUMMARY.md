# A157791: verified extension through n=105

The OEIS entry and b-file consulted stop at n=87. This investigation computes **a(n)=5 for 88 <= n <= 105**. No claim of novelty beyond the consulted sources is made.

The five observers (1,1), (1,42), (1,44), (42,1), (44,1) cover the 105-by-105 lattice. They also belong to and cover every lattice in the claimed range. The dependency-free Python verifier checks this with integer gcd calculations.

A separate exhaustive C++ checker rules out every four-observer subset for each of the 18 grids (1,005,266,649 subsets total). This also excludes fewer observers by augmentation. It reproduces the known four-to-five transition at n=26.

The optimizer was used only to discover upper-bound witnesses. Its timeout at n=88 is not used as evidence for optimality. No value for n=106 is claimed.

See [the detailed report](README.md) for sources and reproduction commands, and [the OEIS submission draft](OEIS-submission.txt) for a proposed direct contribution. Nothing has been submitted to OEIS.
