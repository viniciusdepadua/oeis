# A157791: six observers also suffice at n=191 through n=200

**a(n)=6 for every integer 191 <= n <= 200.** Ten new exact terms are certified
beyond the previously established range through 190.

## New six-observer construction

The following asymmetric set covers the entire 200-by-200 grid:

    (1,2), (11,1), (1,18), (45,1), (48,1), (82,1).

It does not include the corner (1,1). Every observer already belongs to the
191-by-191 grid, so the construction covers every square in the claimed range.
`validate.py` checks all 40,000 points by integer gcd, independently of the
search's masks. At 201, exactly (201,106) is hidden from this particular set.
That does not establish the value of a(201).

An earlier witness found during the same search covered through 192:
(1,1), (2,1), (1,3), (18,1), (1,40), (1,74). Thus 191 was first settled by
replacing the previous symmetric configuration rather than adding a seventh
point. The stronger witness above handles the full interval through 200.

## Exact lower bound: no five-observer cover

Two independent enumeration implementations certify the lower bound using the
same point-persistence argument as the previous extension. Their data agree in
every histogram bin.

- `prefix-base.json` and `independent-base.json`: complete enumerations for
  191..192, each rejecting binomial(383,5) = **66,900,393,631** subsets. The
  initial 191 bin contains binomial(381,5) = 65,162,792,331 subsets.
- `prefix-extension.json` and `independent-extension.json`: inherit that verified
  result through 192 and enumerate only subsets containing a new candidate
  beyond 192. Each checks **15,277,973,948** additional subsets for 193..200.
- Total certified through 200 per implementation:
  binomial(399,5) = **82,178,367,579** subsets.

For every new subset Q, the point searched for is hidden from all five within
side max(firstN, largest observer coordinate). A point hidden there remains
hidden in every larger square. For an inherited subset whose observer coordinates
are all <=192, its previously certified hidden point already lies inside side
192 and therefore also inside every new square. No monotonicity of a(n) is
assumed. Covers of fewer than five can be augmented and are excluded as well.

The prefix implementation ranks an initial square's points and appends shells;
it validates every square prefix for duplicates and bounds. The independent
implementation clips geometric rows and their final 64-bit words, without
ranking or square point-prefixes.

## Reproduce the lower bound

Requirements: Python 3 and C++17. No external Python library is required.

```sh
g++ -O3 -std=c++17 prefix_five.cpp -o /tmp/a157791-prefix
g++ -O3 -std=c++17 independent_range.cpp -o /tmp/a157791-row
/tmp/a157791-prefix 191 192 > prefix-base.json
/tmp/a157791-row 191 192 > independent-base.json
/tmp/a157791-prefix 193 200 192 > prefix-extension.json
/tmp/a157791-row 193 200 192 > independent-extension.json
python3 validate.py
```

The optional third argument is an **inherited bound**, not a self-contained
certificate: use it only with the completed parent enumerations. The validation
script checks both dependency chains and all cumulative binomial counts. In a
seeded result `tested` is cumulative, while `inheritedSubsets` and
`enumeratedSubsets` distinguish old evidence from newly examined subsets.

## Reproduce the search

```sh
g++ -O3 -std=c++17 search_six.cpp -o /tmp/a157791-search-six
/tmp/a157791-search-six 200
```

Every cover of (1,1) needs at least one of (1,1), (1,2), (2,1). The search treats
covers containing the corner first. If the corner is absent, reflection reduces
the remaining case to a cover containing (1,2). Within each case it exhausts
five remaining distinct candidates until it finds a six-cover. The discovered
witness is stored in `search-result.json`; it is checked by gcd before use.
The search result is an upper-bound witness, not an exclusion of other covers.

The source code accepts a largest side of 1000 to bound arithmetic and memory;
large searches may still be impractical. The seeded prefix verifier requires
firstN>=8 and the row verifier requires firstN>=64. All published calls satisfy
these restrictions.

## Status

This result extends the computation in this repository. It is not a claim of
priority over all literature or of OEIS editorial acceptance. No change to the
OEIS draft was made. Source definition: https://oeis.org/A157791 .
