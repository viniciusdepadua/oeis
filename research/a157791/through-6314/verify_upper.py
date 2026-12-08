"""Check the upper bounds for A157791 on all 6,314 sides by direct gcd tests."""

import json
from math import gcd
from pathlib import Path

HERE = Path(__file__).resolve().parent
LAST = 6314


def main():
    rows = json.loads((HERE / "witnesses.json").read_text())
    upper = [None] * (LAST + 1)
    for row in rows:
        first, last = row["first"], row["last"]
        points = [tuple(point) for point in row["points"]]
        if not (1 <= first <= last <= LAST and points and len(points) == len(set(points))):
            raise ValueError(f"Invalid interval or repeated observer at side {first}")
        if any(min(x, y) != 0 or max(x, y) >= first for x, y in points):
            raise ValueError(f"Observer outside the two sides at side {first}")
        for x in range(last):
            for y in range(last):
                if all(gcd(x - a, y - b) > 1 for a, b in points):
                    raise ValueError(f"Hidden target {(x, y)} at side {last}")
        k = len(points)
        for n in range(first, last + 1):
            if upper[n] is None or k < upper[n]:
                upper[n] = k
        print(f"{k} observers cover sides {first}..{last}", flush=True)
    expected = [(n, upper[n]) for n in range(1, LAST + 1)]
    table = [tuple(map(int, row.split())) for row in (HERE / "b157791.txt").read_text().splitlines()]
    if table != expected:
        raise ValueError("The b-file differs from the upper bounds supplied by the witnesses")
    print(f"{len(rows)} covers verified; all {LAST} indexed upper bounds match the b-file.")


if __name__ == "__main__":
    main()
