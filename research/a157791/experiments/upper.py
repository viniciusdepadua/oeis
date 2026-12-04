"""Construct covers using shifted non-coprimality masks and sampled greedy additions."""

import argparse
from bisect import bisect_right
from itertools import accumulate
import json
from math import gcd
import random
import numpy as np

SEED_COVER = [(1, 2), (11, 1), (1, 18), (45, 1), (48, 1), (82, 1), (1, 7)]


class Grid:
    def __init__(self, n):
        self.n = n
        # For each possible vertical displacement d, store x displacements in [-n,n].
        # The mask for a prime is an arithmetic progression; OR it into its multiples.
        factors = [0] * n
        self.full = (1 << n) - 1
        for p in range(2, n):
            if factors[p]:
                continue
            offset = n % p
            length = (2 * n - offset) // p + 1
            progression = ((1 << (p * length)) - 1) // ((1 << p) - 1) << offset
            for d in range(p, n, p):
                factors[d] |= progression
        factors[0] = ((1 << (2 * n + 1)) - 1) ^ (7 << (n - 1))
        self.hidden = factors

    def add(self, rows, observer):
        u, v = observer
        return [
            row & (self.hidden[abs(y - v)] >> (self.n + 1 - u))
            for y, row in enumerate(rows, 1)
        ]


def sample_points(rows, rng, limit):
    ends = list(accumulate(r.bit_count() for r in rows))
    pts = []
    for t in rng.sample(range(ends[-1]), min(ends[-1], limit)):
        y = bisect_right(ends, t)
        k = t - (ends[y - 1] if y else 0)
        bits = rows[y]
        # Locate the k-th set bit by bisecting the word.
        offset = 0
        while bits.bit_length() > 1:
            mid = bits.bit_length() // 2
            low = bits & ((1 << mid) - 1)
            count = low.bit_count()
            if k < count:
                bits = low
            else:
                k -= count
                bits >>= mid
                offset += mid
        pts.append((offset + 1, y + 1))
    return pts


def construct(n, seed):
    rng = random.Random(seed)
    grid = Grid(n)
    cover = list(SEED_COVER)
    rows = [grid.full] * n
    for p in cover:
        rows = grid.add(rows, p)
    axis = np.arange(1, n + 1)
    history = []
    while any(rows):
        history.append(sum(r.bit_count() for r in rows))
        scores = np.zeros((2, n), dtype=int)
        for x, y in sample_points(rows, rng, 128):
            scores[0] += np.gcd(axis - x, y - 1) <= 1
            scores[1] += np.gcd(axis - y, x - 1) <= 1
        # Break ties using the seeded generator.
        which, i = rng.choice(np.argwhere(scores == scores.max()).tolist())
        point = (i + 1, 1) if which == 0 else (1, i + 1)
        cover.append(point)
        rows = grid.add(rows, point)
    # Remove redundant seed observers and additions.
    for p in cover.copy():
        rows = [grid.full] * n
        for q in cover:
            if q != p:
                rows = grid.add(rows, q)
        if not any(rows):
            cover.remove(p)
    return dict(
        n=n,
        seed=seed,
        upper=len(cover),
        witness=cover,
        uncovered_before_additions=history,
    )


def verify(n, points):
    assert len(set(map(tuple, points))) == len(points) and all(
        1 <= u <= n and 1 <= v <= n and min(u, v) == 1 for u, v in points
    )
    for y in range(1, n + 1):
        remaining = np.arange(1, n + 1)
        for u, v in points:
            remaining = remaining[np.gcd(remaining - u, y - v) > 1]
        assert not len(remaining), (remaining[0], y)


if __name__ == "__main__":
    p = argparse.ArgumentParser()
    p.add_argument("n", type=int)
    p.add_argument("--seed", default=1, type=int)
    args = p.parse_args()
    if args.n < 82:
        p.error("seed cover requires n >= 82")
    record = construct(args.n, args.seed)
    verify(args.n, record["witness"])
    print(json.dumps(record))
