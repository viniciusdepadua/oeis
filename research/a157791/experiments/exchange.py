"""Fixed-size one-observer exchanges for the side-500 experiment."""

import json
import random
import numpy as np
from upper import Grid, SEED_COVER, verify
from dominance import candidates


def improve(n=500, k=8, steps=300, seed=1):
    grid = Grid(n)
    obs = candidates(n)
    uv = np.array(obs)
    rng = random.Random(seed)
    chosen = SEED_COVER.copy()
    chosen += rng.sample([p for p in obs if p not in chosen], k - len(chosen))
    for step in range(steps):
        j = rng.randrange(k)
        rows = [grid.full] * n
        for i, p in enumerate(chosen):
            if i != j:
                rows = grid.add(rows, p)
        scores = np.zeros(len(obs), dtype=int)
        for y, bits in enumerate(rows, 1):
            while bits:
                bit = bits & -bits
                scores += np.gcd(uv[:, 0] - bit.bit_length(), uv[:, 1] - y) > 1
                bits ^= bit
        for i, p in enumerate(chosen):
            if i != j:
                scores[obs.index(p)] = n * n + 1
        best = int(scores.min())
        # An occasional sideways/worsening move escapes a coordinate-wise optimum.
        tol = 2 if step % 11 == 10 and best else 0
        chosen[j] = obs[rng.choice(np.flatnonzero(scores <= best + tol).tolist())]
        if not best:
            verify(n, chosen)
            return dict(n=n, upper=k, witness=chosen, steps=step + 1, seed=seed)
    return None


if __name__ == "__main__":
    print(json.dumps(improve()))
