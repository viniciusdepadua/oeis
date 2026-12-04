"""Exact subsumption of visibility clauses; the corner occurs once in the L."""

import argparse
import json
from math import gcd
from pathlib import Path


def candidates(n):
    return [(i, 1) for i in range(1, n + 1)] + [(1, i) for i in range(2, n + 1)]


def visibility_rows(side, limit):
    # visible[distance][offset] describes a whole side in one Python integer.
    visible = [
        [
            sum(1 << (i - 1) for i in range(1, limit + 1) if gcd(i - offset, d) <= 1)
            for offset in range(1, side + 1)
        ]
        for d in range(side)
    ]
    for x in range(1, side + 1):
        for y in range(1, side + 1):
            yield (x, y), visible[y - 1][x - 1] | (
                (visible[x - 1][y - 1] >> 1) << limit
            )


def minimal_rows(side, limit):
    distinct = {}
    for pt, row in visibility_rows(side, limit):
        distinct.setdefault(row, pt)
    minimal = []
    containing = [0] * (2 * limit - 1)
    universe = (1 << len(containing)) - 1
    for row in sorted(distinct, key=int.bit_count):
        # Start with all retained rows and remove any that see an observer outside row.
        subs = (1 << len(minimal)) - 1
        missing = universe ^ row
        while missing and subs:
            bit = missing & -missing
            subs &= ~containing[bit.bit_length() - 1]
            missing ^= bit
        if subs:
            continue
        flag = 1 << len(minimal)
        minimal.append((distinct[row], row))
        bits = row
        while bits:
            bit = bits & -bits
            containing[bit.bit_length() - 1] |= flag
            bits ^= bit
    return len(distinct), minimal


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("side", type=int)
    parser.add_argument("limit", type=int)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    distinct, rows = minimal_rows(args.side, args.limit)
    record = dict(
        side=args.side,
        limit=args.limit,
        total=args.side**2,
        distinct=distinct,
        minimal=len(rows),
        points=[p for p, _ in rows],
    )
    args.output.write_text(json.dumps(record) + "\n")
    print({k: v for k, v in record.items() if k != "points"})


if __name__ == "__main__":
    main()
