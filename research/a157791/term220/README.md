# A157791: a(220)=7

A separate targeted computation establishes **a(220)=7**. This does not fill the
unresolved interval 201..219 and does not identify the first occurrence of 7.

## Seven-observer upper bound

The set

    (1,2), (11,1), (1,18), (45,1), (48,1), (82,1), (1,7)

covers the entire 220-by-220 square. `validate.py` checks all 48,400 points by
integer gcd, independently of the search's bitmasks.

## Complete six-observer exclusion using the corner

A point on either permitted side sees (1,1) only if it is one of
(1,1), (1,2), (2,1). Consequently every six-observer cover has one of these:

1. It contains (1,1). Fix that anchor and enumerate all five-subsets of the
   other 438 candidates: binomial(438,5) = **131,292,457,422**.
2. It excludes (1,1) and contains (1,2). Fix (1,2), exclude the corner, and
   enumerate five-subsets of the other 437 candidates:
   binomial(437,5) = **129,793,685,077**.
3. It excludes both (1,1) and (1,2), and contains (2,1). Reflecting x and y
   gives a cover of type 2, so exclusion of type 2 excludes this case too.

Every enumerated subset has a point hidden from all six. Thus neither of the
first two cases can be a cover, and reflection also excludes the third.
A cover with fewer than six could be augmented to six distinct candidates and
is likewise impossible. Together with the seven-cover this proves a(220)=7.

The search implementation is [search_six.cpp](../extension191-200/search_six.cpp).
For each anchor it retains only points hidden from that anchor, ranks them,
and computes hidden-point masks for all remaining candidate observers. It tests
all strictly ordered five-subsets, verifies the cumulative binomial count after
each outer-loop step, and rejects each subset only when the mask intersection
contains a hidden point. Points outside the square are never included.
Unused bits in the last word remain zero.

The two anchor cases enumerate **261,086,142,499 distinct subsets** in total;
additional reflected subsets are covered by the argument above, not counted as
explicitly enumerated. `exclusion-result.json` records completion of both cases
and a runtime of about 461 seconds in the execution environment used here.

## Reproduce

```sh
g++ -O3 -std=c++17 ../extension191-200/search_six.cpp -o /tmp/a157791-six-search
/tmp/a157791-six-search 220 > exclusion-result.json
python3 validate.py
```

This lower bound has one complete exhaustive implementation plus a mathematical
symmetry reduction. Unlike the lower bound for 191..200, it has not been repeated
with a separate exhaustive implementation. The positive seven-observer witness
was separately checked by direct gcd. No formal proof-assistant verification or
OEIS editorial acceptance is claimed.

This is an isolated certified term; no values for 201..219 should be inferred
from it. No OEIS draft was modified.
