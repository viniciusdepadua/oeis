"""Certify a_L(n) >= 8 from a fixed side onward, using residues of two observers."""

from argparse import ArgumentParser
from math import gcd


def axes(modulus):
    return [(x, 0) for x in range(modulus)] + [(0, y) for y in range(1, modulus)]


def reachable(side, anchor_y):
    # 0 = no representative, 1 = one boundary representative, 2 = sufficient.
    states = bytearray(210 * 210)
    for x in range(side):
        offset = (x % 210) * 210
        for y in range(side):
            pos = offset + y % 210
            if states[pos] == 2 or gcd(x, y - anchor_y) <= 1:
                continue
            if x and y:
                states[pos] = 2
            else:
                states[pos] += 1
    return [divmod(pos, 210) for pos, state in enumerate(states) if state == 2]


def check(side, anchor_y):
    remaining = axes(35)
    prefixes = [(x, y) for x in range(6) for y in range(6) if x*y % 6 == 0]
    by_prefix = {key: [0] * len(remaining) for key in prefixes}
    for x, y in reachable(side, anchor_y):
        key = (x % 6, y % 6)
        if key not in by_prefix:
            continue
        # Bit j is set if prime 5 or 7 hides observer type j at this target.
        bits = 0
        for j, (u, v) in enumerate(remaining):
            if gcd(gcd(x - u, y - v), 35) > 1:
                bits |= 1 << j
        if bits:
            for j in range(len(remaining)):
                if bits & (1 << j):
                    by_prefix[key][j] |= bits
    all_types = (1 << len(remaining)) - 1
    for prefix, partners in by_prefix.items():
        for i, covered in enumerate(partners):
            if covered != all_types:
                j = next(j for j in range(len(remaining)) if not covered & (1 << j))
                raise ValueError(f"missing case at side {side}, anchor (0,{anchor_y}), "
                                 f"prefix {prefix}, types {remaining[i]}, {remaining[j]}")
    pairs = len(remaining) * (len(remaining) + 1) // 2
    print(f"anchor (0,{anchor_y}), side {side}: {len(prefixes)} prefixes x {pairs} unordered pairs verified")


if __name__ == "__main__":
    args = ArgumentParser(description=__doc__)
    args.add_argument("--side", type=int, default=2146)
    n = args.parse_args().side
    if n < 211:
        args.error("the argument for repeated projections requires side >= 211")
    for anchor in (0, 1):
        check(n, anchor)
