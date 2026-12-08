# A157791 — lattice visibility from two adjacent sides, through n = 6314

The [indexed table](through-6314/b157791.txt) gives the minimum number of observers for each square of side 1 through 6314. Coordinates start at zero. Observers lie on the two axes inside the square. An observer at `(u,v)` sees `(x,y)` when `gcd(x-u,y-v) <= 1`, including its own position. T. D. Noe contributed the sequence and Lars Blomberg contributed earlier terms. The first 87 entries reproduce their published data. Vinicius de Padua Dias Araujo compiled the extended table. [OEIS A157791](https://oeis.org/A157791)

| Side lengths, inclusive | Minimum |
|---|---:|
| 1–2 | 1 |
| 3–4 | 2 |
| 5–10 | 3 |
| 11–25 | 4 |
| 26–162 | 5 |
| 163–202 | 6 |
| 203–805 | 7 |
| 806–829 | 8 |
| 830–836 | 7 |
| 837–3302 | 8 |
| 3303–6314 | 9 |

The first decrease is from 8 at side 829 to 7 at side 830. Each run in the table needs both a covering set of the stated size and an exclusion of smaller sets. The following commands perform those checks separately. The [earlier computations through 231](README-through-231.md) include the original certificates for 88–105 and 106–162.

## Reproduce the certificates

From this directory, use Python 3 and a GCC or Clang toolchain with C++17 and 128-bit integer support.

```sh
cd through-6314
python3 verify_upper.py
python3 replay_lower.py
```

`verify_upper.py` scans the largest square for each of [24 explicit covers](through-6314/witnesses.json). Each listed set already lies on the two eligible sides at its first side length. If that same set sees the largest square, it sees every intervening square. Taking the best verified size for each index reproduces all 6314 lines. The lower-bound searches are the slower part. Each group in the table below can also be run as `python3 replay_lower.py GROUP`. The program compiles in a temporary directory and checks the terminal results.

| Lower bound needed | Evidence |
|---|---|
| 2, 3, 4, 5, 6, 7 on 3–4, 5–10, 11–25, 26–162, 163–202, 203–210 respectively | `short` runs six exact searches with [lcover.c](through-6314/lcover.c). A nonempty grid also requires at least one observer. |
| At least 7 from 211, including the return to 7 at 830 | The Chinese remainder argument below excludes six. |
| At least 8 on 806–829 and 837–2145 | `seven` runs [seven_range.cpp](through-6314/seven_range.cpp). The classification includes the positive controls 805 and 830–836. |
| At least 8 from 2146 | `seven` also runs the [fixed-square residue check](through-6314/verify_lower_eight.py) for both possible anchors. |
| At least 9 on 3303–5201 | `eight-interval` enumerates all 1296 profiles on 3136–3801 and 3802–5201. The first search finds 37 tuples, all ending by 3302. The second returns zero. The driver checks the count, endpoints and SHA-256 of each complete sorted output. [Transcripts](through-6314/eight_interval_results.txt) |
| At least 9 on 5202–6314 | `eight-bounded` tests both anchors on 5202–5500, 5500–5900 and 5900–6500. In each run even observers with coordinates up to the last side minus one cannot cover the first square. This excludes every intervening side. |

### Why the exclusions cover the possible placements

**Six observers.** There are five vector classes of points on the axes modulo 3, so two of six observers share one. Among the other four, two share one of the three vector classes modulo 2. Assign the remaining two to primes 5 and 7. The Chinese remainder theorem gives a point with both coordinates in 1–210 matching each observer in both coordinates modulo its assigned prime. It lies off the axes and is hidden from all six at every side of length at least 211.

**Seven observers.** Any cover must see the origin. Up to interchanging the axes, fix an anchor at `(0,0)` or `(0,1)`. The preceding argument applies to the six other positions. It fixes the target modulo 6 and leaves two positions to deal with. The interval search enumerates this pair, possible completions for the pairs assigned to 3 and 2, and tests surviving full sets by gcd on their smallest admissible square. The fixed-square check for side 2146 instead tests 15 prefixes modulo 6 and all 2415 unordered pairs of axis types modulo 35, for each anchor. It requires a representative hidden from the anchor off the axes, or two distinct such representatives on the axes in the same class modulo 210. At most one of the latter can be occupied: two observers congruent modulo 210 would reduce to at most six distinct classes, already excluded by the six-observer argument. The chosen hidden target remains in every larger square.

**Eight observers.** At side 2311 or above, a vector class modulo 2 and one modulo 3 cannot together contain five of the eight observers. If they did, use 5, 7 and 11 for the other three positions and apply the same argument with an off-axis target in 1–2310 in each coordinate. The routine `check_shapes` in [eight_profile_bound.cpp](through-6314/eight_profile_bound.cpp) enumerates all multisets of eight labels among the eleven axis types modulo 6. Only one shape and its reflection survive. In one orientation the types are horizontal residues 1–5, vertical residues 1 and 5, and the common zero class.

For any two labels in that shape, a parity class and a class modulo 3 can hit four other labels and miss the chosen pair. To see this, view the eight labels as a table with three parity rows of sizes 3, 3, 2 and five columns modulo 3 of sizes 2, 2, 2, 1, 1. Both size-three rows use exactly the three double columns. Choose a row missing the pair. If it has size three, choose any column missing the pair. If it has size two, choose a double column missing the pair. In each case the union contains four labels. A coincidence of the chosen pair modulo 5, 7 or 11 would let that prime hit both, leaving the other two primes for the last two labels. CRT would again supply a hidden target. The same argument works modulo a larger prime p when 210p is smaller than the side, using 5 and 7 on the last two labels.

The five horizontal coordinates must therefore exhaust the five residues modulo 5. The label in the common zero class modulo 6 must lie on the vertical axis, and each of the three vertical coordinates is nonzero modulo 5. This also excludes the origin as an observer. One of the two unit axis points must see the origin. Assigning the residues modulo 5 to these eight roles and fixing a unit anchor yields the 1296 anchored profiles visited by [eight_interval_search.cpp](through-6314/eight_interval_search.cpp). The program tests surviving coordinates by visibility on their smallest admissible square and extends each cover until failure or the end of the interval. The bounded search uses the same necessary residue conditions and checks candidates against the fixed lower square. Both C++ headers needed for compilation are included.

The independent computational report of December 4, 2026 supplied the short-interval C solver and the seven-observer constructions ending at sides 624 and 690. The earlier computations and their original descriptions are preserved in the record through 231. GPT (OpenAI) and Claude (Anthropic) assisted with the research and verification.
