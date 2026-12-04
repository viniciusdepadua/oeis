"""Audit the enumeration and derive the exact terms using direct integer gcd."""

import json
import math
import sys
from collections import Counter
from itertools import combinations
from pathlib import Path


def observers(n):
    return [(1, 1)] + [p for i in range(2, n + 1) for p in [(1, i), (i, 1)]]


def visible(x, y, points):
    return any(math.gcd(x - u, y - v) <= 1 for u, v in points)


def covers(points, n):
    return all(visible(x, y, points) for x in range(1, n + 1) for y in range(1, n + 1))


def read_log(path, hi):
    m = 2 * hi - 1
    batches = {}
    solutions = set()
    for line in path.read_text().splitlines():
        tag, *fields = line.split()
        if tag == "batch":
            anchor, e, tested = map(int, fields)
            assert (anchor, e) not in batches
            batches[anchor, e] = tested
        else:
            assert tag == "cover"
            ids = tuple(map(int, fields))
            assert len(ids) == 6 and tuple(sorted(set(ids))) == ids
            assert ids[0] in (0, 1) and ids[-1] < m and ids not in solutions
            solutions.add(ids)
    expected = {
        (a, e): math.comb(e - a - 1, 4) for a in (0, 1) for e in range(a + 5, m)
    }
    assert expected == batches
    return [
        sum(v for (a, _), v in batches.items() if a == i) for i in (0, 1)
    ], solutions


def small_check(path, lo, hi):
    obs = observers(hi)
    _, solutions = read_log(path, hi)
    expected = {
        ids
        for ids in combinations(range(len(obs)), 6)
        if ids[0] in (0, 1) and covers([obs[i] for i in ids], lo)
    }
    assert expected == solutions
    print("Small-grid exhaustive comparison passed.")


def main():
    root = Path(__file__).resolve().parent
    lo, hi = 201, 219
    counts, solutions = read_log(root / "core.txt", hi)
    obs = observers(hi)
    seven = [(1, 2), (11, 1), (1, 18), (45, 1), (48, 1), (82, 1), (1, 7)]
    assert len(set(seven)) == 7 and all(p in observers(lo) for p in seven)
    assert covers(seven, hi)
    obstructions = Counter()
    six_counts = Counter()
    witness = {}
    for ids in sorted(solutions):
        pts = [obs[i] for i in ids]
        assert covers(pts, lo)
        missed = [p for p in [(106, 203), (203, 106)] if not visible(*p, pts)]
        assert len(missed) == 1
        obstructions[str(missed[0])] += 1
        first = max(lo, max(max(p) for p in pts))
        last = lo
        for side in range(lo + 1, hi + 1):
            if any(
                not visible(side, t, pts) or not visible(t, side, pts)
                for t in range(1, side + 1)
            ):
                break
            last = side
        if first <= last:
            # Any five-cover extends to an enumerated six-cover up to reflection.
            assert all(not covers(subset, first) for subset in combinations(pts, 5))
        for n in range(first, last + 1):
            six_counts[n] += 1
            witness.setdefault(n, pts)
    terms = {n: (6 if n in witness else 7) for n in range(lo, hi + 1)}
    print(
        json.dumps(
            dict(
                anchor_subsets=counts,
                core_survivors=len(solutions),
                missed_boundary_point=obstructions,
                six_counts=six_counts,
                six_witnesses=witness,
                seven_witness=seven,
                terms=terms,
            ),
            indent=2,
        )
    )


if __name__ == "__main__":
    if not __debug__:
        raise RuntimeError("Run with assertions enabled")
    if len(sys.argv) == 4:
        small_check(Path(sys.argv[1]), int(sys.argv[2]), int(sys.argv[3]))
    else:
        main()
