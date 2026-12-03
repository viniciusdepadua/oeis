"""Exact set-cover formulation of OEIS A157791; coordinates start at 1.

The OEIS program counts a point as covered by itself (gcd(0,0)=0).
"""
import argparse
import json
import math
import time
from pathlib import Path

import numpy as np
from scipy.optimize import Bounds, LinearConstraint, milp
from scipy.sparse import csc_matrix


def solve(n, seconds):
    start = time.monotonic()
    observers = [(1, y) for y in range(1, n+1)] + [(x, 1) for x in range(2, n+1)]
    points = [(x, y) for x in range(1, n+1) for y in range(1, n+1)]
    matrix = csc_matrix(np.array([
        [math.gcd(x-u, y-v) <= 1 for u, v in observers]
        for x, y in points], dtype=float))
    result = milp(np.ones(len(observers)), integrality=np.ones(len(observers)),
                  bounds=Bounds(0, 1), constraints=LinearConstraint(matrix, 1, np.inf),
                  options={'time_limit': seconds, 'mip_rel_gap': 0.0})
    record = {'n': n, 'status': int(result.status), 'message': result.message,
              'seconds': time.monotonic()-start}
    if result.x is not None:
        chosen = [p for p, val in zip(observers, result.x) if val > 0.5]
        # Validate the witness directly, without consulting the matrix or solver.
        assert all(any(math.gcd(x-u,y-v) <= 1 for u,v in chosen) for x,y in points)
        record.update(upper_bound=len(chosen), observers=chosen,
                      solver_lower_bound=float(result.mip_dual_bound))
    return record


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('n', type=int, nargs='+')
    parser.add_argument('--seconds', type=float, default=40)
    parser.add_argument('--output', type=Path)
    args = parser.parse_args()
    records = []
    for n in args.n:
        if n < 1:
            parser.error('n must be positive')
        record = solve(n, args.seconds)
        records.append(record)
        print(json.dumps(record), flush=True)
        if args.output:
            args.output.write_text(json.dumps(records, indent=2)+'\n')
