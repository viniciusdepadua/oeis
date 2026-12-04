"""Check the independent range enumeration and the upper witnesses using gcd."""

import json
import math
from pathlib import Path
import sys

from upper import verify


def main():
    root = Path(__file__).resolve().parent
    results = json.loads((root / "results.json").read_text())
    lines = (
        Path(sys.argv[1] if len(sys.argv) > 1 else root / "range-231.txt")
        .read_text()
        .splitlines()
    )
    expected = {
        (a, e): math.comb(e - a - 1, 4) for a in (0, 1) for e in range(a + 5, 461)
    }
    batches = {}
    for line in lines:
        tag, a, e, count = line.split()
        assert tag == "batch", line
        key = int(a), int(e)
        assert key not in batches
        batches[key] = int(count)
    assert batches == expected
    total = sum(batches.values())
    assert total == math.comb(460, 5) + math.comb(459, 5)
    for task in results["hitting_set"]:
        pts = [
            tuple(map(int, s.split()))
            for s in (root / task["file"]).read_text().splitlines()
        ]
        assert len(set(pts)) == len(pts) == task["points"]
        assert all(1 <= x <= task["side"] and 1 <= y <= task["side"] for x, y in pts)
    seven = results["upper_221_231"]
    assert len(seven) == 7 and all(max(p) <= 221 for p in seven)
    verify(231, seven)
    assert all(math.gcd(232 - u, 205 - v) > 1 for u, v in seven)
    for record in results["large_boards"]:
        assert len(record["witness"]) == record["upper"]
        verify(record["n"], record["witness"])
    print(f"{total:,} anchored subsets, no survivors. All upper witnesses verified.")


if __name__ == "__main__":
    if not __debug__:
        raise RuntimeError("Run with assertions enabled")
    main()
