# A157791: first value 6, and exact extension through n=190

**a(n)=6 for every n from 163 through 190.** This adds 28 terms beyond the
previously audited extension through n=162. In particular, the plateau of value
5 ends at 162: **a(163)=6**.

## Upper bound: six explicit observers

Use (1,1), (1,68), (1,72), (68,1), (72,1), and **(1,11)**.
These six points belong to both adjacent sides of every grid in the interval
and cover the entire 190-by-190 grid. Thus they cover every intermediate grid.
Visibility follows the source OEIS program: gcd of the coordinate differences
is at most 1, with an observer covering itself.

`validate.py` checks all 36,100 points directly using integer gcd. In 191 the
same configuration fails precisely at (106,191) and (191,106). **The value of
a(191) has not been determined here.** Failure of this witness does not exclude
another six-observer witness, and no monotonicity assumption is used.

## Lower bound: exclude every five-observer subset

`prefix_five.cpp` exhausts all 63,461,484,450 = binomial(379,5) five-subsets
of the 379 permitted boundary candidates through n=190. Observers are ordered
in coordinate shells. For each subset Q the program searches for a point hidden
from all five within the square of side

    max(163, maximum coordinate of any observer in Q).

Every subset has such a hidden point. That point stays hidden in larger squares.
The histogram for each side n has cumulative count binomial(2n-1,5), so every
admissible five-subset is rejected in each of the 28 claimed squares. Smaller
covers are also excluded: they could be augmented to five distinct candidates.

The initial n=163 bin contains 29,296,150,065 = binomial(325,5) subsets.
Therefore 163 cannot be covered by five observers of any configuration, not
just by the symmetric witnesses explored during discovery.

## Independent computation

`independent_range.cpp` repeats the complete enumeration using geometric rows
and 64-bit masks per row. It does not rank points, form square point-prefixes,
or use the prefix mask in the first implementation. Both programs test all
63,461,484,450 subsets and produce exactly the same histogram.

The first implementation checks all square prefixes for bounds and duplicates.
The second clips each row and its final word to the current side length. Both
check cumulative combination counts. `validate.py` additionally checks that
both programs detect a genuine five-cover at n=106; the reported positive
witness is independently validated by gcd.

## Reproduce

Requires Python 3 and a C++17 compiler. No SAT solver or external Python package
is required for these certificates.

```sh
g++ -O3 -std=c++17 prefix_five.cpp -o /tmp/a157791-prefix-five
g++ -O3 -std=c++17 independent_range.cpp -o /tmp/a157791-row-five
/tmp/a157791-prefix-five 163 190 > prefix-result.json
/tmp/a157791-row-five 163 190 > independent-result.json
python3 validate.py
```

`prefix-result.json` and `independent-result.json` are the observed full-run
certificates; `validation.json` records their agreement, the coverage check,
positive controls and source hashes. The extended b-file preserves the earlier
terms and gives the newly certified values through 190.

The programs are specialized to five-subsets; `prefix_five.cpp` accepts
8<=firstN<=maxN<=1000 and `independent_range.cpp` accepts
64<=firstN<=maxN<=1000. A very large requested interval can take substantial time.
A witness found during enumeration means the proposed lower bound failed.
The prefix program prints that witness; the independent program exits with
status 1 instead of claiming a certificate.

## Discovery and scope

An exhaustive restricted search of corner-plus-two-symmetric-pairs with positions
at most 163 found no extension of the five-observer witness past 162. A search
retaining two points of the previous witness also failed. MILP and SAT attempts
were inconclusive and are not used in the proof. The unrestricted exhaustive
five-subset search settled n=163. Adding the sixth observer (1,11) gave coverage
through 190, motivating the full interval certification above.

The novelty claim is relative to the source entry and the previously audited
results in this repository, not a guarantee about the entire literature.
The OEIS draft has not been edited by this work; publication here does not mean
acceptance by OEIS. Source sequence: https://oeis.org/A157791 .
