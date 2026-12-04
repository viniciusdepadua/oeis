"""Encode an explicit witness point set and optionally emit a CaDiCaL DRAT proof."""

import argparse
from math import gcd
from pathlib import Path
import time
from pysat.card import CardEnc, EncType
from pysat.solvers import Cadical195
from dominance import candidates


def encode(points, limit, k):
    obs = candidates(limit)
    cnf = CardEnc.atmost(range(1, len(obs) + 1), bound=k, encoding=EncType.seqcounter)
    for x, y in points:
        cnf.append([j for j, (u, v) in enumerate(obs, 1) if gcd(x - u, y - v) <= 1])
    return cnf


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("points", type=Path)
    parser.add_argument("limit", type=int)
    parser.add_argument("k", type=int)
    parser.add_argument("cnf", type=Path)
    parser.add_argument("--proof", type=Path)
    parser.add_argument("--cnf-only", action="store_true")
    args = parser.parse_args()
    points = [
        tuple(map(int, line.split())) for line in args.points.read_text().splitlines()
    ]
    cnf = encode(points, args.limit, args.k)
    cnf.to_file(str(args.cnf))
    if args.cnf_only:
        raise SystemExit(0)
    start = time.monotonic()
    with Cadical195(bootstrap_with=cnf.clauses, with_proof=bool(args.proof)) as solver:
        sat = solver.solve()
        print(
            "SAT" if sat else "UNSAT",
            time.monotonic() - start,
            solver.accum_stats(),
            flush=True,
        )
        if not sat and args.proof:
            args.proof.write_text("\n".join(solver.get_proof()) + "\n")
