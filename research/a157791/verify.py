"""Dependency-free witness validation and small-instance cross-checks."""
import itertools
import json
import math
from pathlib import Path

ROOT = Path(__file__).resolve().parent


def covers(n, observers):
    assert len(set(map(tuple, observers))) == len(observers)
    assert all(1 <= x <= n and 1 <= y <= n and (x == 1 or y == 1)
               for x, y in observers)
    return all(any(math.gcd(x-u, y-v) <= 1 for u, v in observers)
               for x in range(1, n+1) for y in range(1, n+1))


def brute(n):
    observers = [(1,y) for y in range(1,n+1)] + [(x,1) for x in range(2,n+1)]
    for k in range(1, len(observers)+1):
        if any(covers(n, choice) for choice in itertools.combinations(observers,k)):
            return k


if __name__ == '__main__':
    for n, expected in enumerate([1,1,2,2,3,3,3,3,3,3,4],1):
        assert brute(n) == expected, n
    records = json.loads((ROOT/'results.json').read_text())
    for r in records:
        assert covers(r['n'], r['observers'])
        assert len(r['observers']) == r['upper_bound']
    lower = json.loads((ROOT/'lower_bounds.json').read_text())
    assert [r['n'] for r in lower] == list(range(88,106))
    for r in lower:
        assert r['four_cover_exists'] is False
        assert r['subsets_checked'] == math.comb(2*r['n']-1,4)
    r88 = next(r for r in records if r['n'] == 88)
    assert r88['upper_bound'] == 5
    shared = json.loads((ROOT/'witness100.json').read_text())
    assert len(shared) == 5
    for n in range(88,106):
        assert covers(n, shared), n
    assert not covers(106, shared)  # This particular witness stops working here.
    print('Known values n=1..11 reproduced; all witnesses valid; a(88)..a(105)=5.')
    print('Rerun check_lower.cpp to independently reproduce the lower bounds.')
