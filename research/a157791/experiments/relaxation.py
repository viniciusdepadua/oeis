"""Solve the continuous covering LP by adding violated rows of the full grid."""

import sys
import json
import numpy as np
from scipy.optimize import linprog
from dominance import candidates


def relaxation(side, limit):
    obs = np.array(candidates(limit))
    m = len(obs)
    x, y = np.indices((side, side)).reshape(2, -1) + 1
    a = np.empty((len(x), m), dtype=float)
    for j, (u, v) in enumerate(obs):
        a[:, j] = np.gcd(x - u, y - v) <= 1
    rows = np.array([0])
    while True:
        lp = linprog(
            np.ones(m),
            A_ub=-a[rows],
            b_ub=-np.ones(len(rows)),
            bounds=(0, 1),
            method="highs",
        )
        if not lp.success:
            raise RuntimeError(lp.message)
        weights = a @ lp.x
        if weights.min() >= 1 - 1e-8:
            return dict(
                side=side,
                limit=limit,
                objective=lp.fun,
                rows_used=len(rows),
                minimum_coverage=weights.min(),
            )
        added = np.argsort(weights)[:64]
        rows = np.union1d(rows, added[weights[added] < 1 - 1e-8])


if __name__ == "__main__":
    print(json.dumps(relaxation(*map(int, sys.argv[1:]))))
