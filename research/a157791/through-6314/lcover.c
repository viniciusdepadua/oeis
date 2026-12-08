// lcover.c -- independent exact solver for OEIS A157791 (written from scratch).
//
// Question decided:  is there some n in [side, limit] and a set Q of at most K lattice points on the
// two adjacent sides x=0 / y=0 of {0..n-1}^2 such that every point of the n x n grid is visible from Q?
// (visible: gcd(|dx|,|dy|) <= 1, so an observer sees itself).
//
// Reduction used: a set Q is admissible for n iff maxcoord(Q) <= n-1. If Q covers the n-grid it covers the
// S(Q)-grid with S(Q) = max(side, maxcoord(Q)+1) <= n.  Conversely a point hidden in the S(Q)-grid stays
// hidden in every larger grid.  So it suffices to test every Q (|Q|<=K, coords < limit) on its own S(Q)-grid.
// UNSAT  ==>  a(n) > K for every n in [side, limit].       SAT ==> prints a witness and its grid side.
//
// Search: branch on an uncovered constraint (target) with fewest remaining candidate observers; siblings
// exclude earlier candidates.  Constraints are learned lazily from full scans of the grid.
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <limits.h>

#define MAXW 8
typedef struct { uint64_t w[MAXW]; } mask;
typedef struct { mask m; int need; int tx, ty; } row;

static int side, limit, K, C, W;
static int *cmaxc, *ccx, *ccy;
static mask *vis; static int *tneed; static int *order; static int norder;
static row *core; static int ncore = 0, capcore = 0;
static unsigned long long nodes = 0, fullchecks = 0;
static mask witness; static int witnessS = 0;

static int gcd(int a, int b) { while (b) { int t = a % b; a = b; b = t; } return a; }
static inline int any_and(const mask *a, const mask *b) { uint64_t r = 0; for (int i = 0; i < W; i++) r |= a->w[i] & b->w[i]; return r != 0; }
static inline int popc_and(const mask *a, const mask *b) { int c = 0; for (int i = 0; i < W; i++) c += __builtin_popcountll(a->w[i] & b->w[i]); return c; }
static inline int is_zero(const mask *a) { uint64_t r = 0; for (int i = 0; i < W; i++) r |= a->w[i]; return r == 0; }
static inline void and_into(mask *a, const mask *b) { for (int i = 0; i < W; i++) a->w[i] &= b->w[i]; }
static inline int getbit(const mask *a, int i) { return (a->w[i >> 6] >> (i & 63)) & 1; }
static inline void setbit(mask *a, int i) { a->w[i >> 6] |= 1ULL << (i & 63); }
static inline void clrbit(mask *a, int i) { a->w[i >> 6] &= ~(1ULL << (i & 63)); }

static int popcnt_of_target;
static int *pc;
static int cmp_order(const void *a, const void *b) { int x = *(const int *)a, y = *(const int *)b; if (pc[x] != pc[y]) return pc[x] - pc[y]; return x - y; }

static int full_check(const mask *chosen, int S) {
    fullchecks++;
    for (int j = 0; j < norder; j++) { int t = order[j]; if (tneed[t] > S) continue; if (!any_and(&vis[t], chosen)) return t; }
    return -1;
}
static void add_row(int t) {
    if (ncore == capcore) { capcore = capcore ? 2 * capcore : 256; core = realloc(core, capcore * sizeof(row)); }
    core[ncore].m = vis[t]; core[ncore].need = tneed[t]; core[ncore].tx = t / limit; core[ncore].ty = t % limit; ncore++;
}
static inline void promote(int r) { if (r > 0) { int q = r / 2; row tmp = core[r]; core[r] = core[q]; core[q] = tmp; } }

static int solve(mask chosen, mask avail, int left, int S) {
    nodes++;
    mask opts; int have = 0;
    if (left == 1) {
        opts = avail;
        for (int r = 0; r < ncore; r++) {
            if (core[r].need > S) continue;
            if (any_and(&core[r].m, &chosen)) continue;
            have = 1; and_into(&opts, &core[r].m);
            if (is_zero(&opts)) { promote(r); return 0; }
        }
    } else {
        int best = INT_MAX;
        for (int r = 0; r < ncore; r++) {
            if (core[r].need > S) continue;
            if (any_and(&core[r].m, &chosen)) continue;
            int c = popc_and(&avail, &core[r].m);
            if (c == 0) return 0;
            if (c < best) { best = c; have = 1; opts = avail; and_into(&opts, &core[r].m); }
        }
    }
    if (!have) {
        int t = full_check(&chosen, S);
        if (t < 0) { witness = chosen; witnessS = S; return 1; }
        add_row(t);
        opts = avail; and_into(&opts, &vis[t]);
        if (is_zero(&opts)) return 0;
    }
    for (int i = 0; i < C; i++) {
        if (!getbit(&opts, i)) continue;
        mask ch2 = chosen; setbit(&ch2, i); clrbit(&avail, i);
        int S2 = S > cmaxc[i] + 1 ? S : cmaxc[i] + 1;
        if (left == 1) {
            int ok = 1;
            if (S2 > S) for (int r = 0; r < ncore; r++) {   // constraints that only apply to the larger grid
                if (core[r].need <= S || core[r].need > S2) continue;
                if (!any_and(&core[r].m, &ch2)) { ok = 0; break; }
            }
            if (!ok) continue;
            int t = full_check(&ch2, S2);
            if (t < 0) { witness = ch2; witnessS = S2; return 1; }
            add_row(t);
            if (tneed[t] <= S) and_into(&opts, &vis[t]);
        } else if (solve(ch2, avail, left - 1, S2)) return 1;
    }
    return 0;
}

int main(int argc, char **argv) {
    if (argc != 4) { fprintf(stderr, "usage: lcover side limit K\n"); return 2; }
    side = atoi(argv[1]); limit = atoi(argv[2]); K = atoi(argv[3]);
    if (side < 1 || limit < side || limit > 256 || K < 1) return 2;
    C = 2 * limit - 1; W = (C + 63) / 64;
    cmaxc = malloc(C * sizeof(int)); ccx = malloc(C * sizeof(int)); ccy = malloc(C * sizeof(int));
    ccx[0] = ccy[0] = 0;
    for (int i = 1; i < limit; i++) { ccx[i] = i; ccy[i] = 0; ccx[limit - 1 + i] = 0; ccy[limit - 1 + i] = i; }
    for (int i = 0; i < C; i++) cmaxc[i] = ccx[i] > ccy[i] ? ccx[i] : ccy[i];
    int T = limit * limit;
    vis = calloc(T, sizeof(mask)); tneed = malloc(T * sizeof(int)); order = malloc(T * sizeof(int)); pc = malloc(T * sizeof(int));
    for (int x = 0; x < limit; x++) for (int y = 0; y < limit; y++) {
        int t = x * limit + y; tneed[t] = (x > y ? x : y) + 1; int c = 0;
        for (int i = 0; i < C; i++) { int dx = abs(x - ccx[i]), dy = abs(y - ccy[i]); if (gcd(dx, dy) <= 1) { setbit(&vis[t], i); c++; } }
        pc[t] = c; order[t] = t;
    }
    norder = T; qsort(order, T, sizeof(int), cmp_order);
    mask chosen, avail; memset(&chosen, 0, sizeof chosen); memset(&avail, 0, sizeof avail);
    for (int i = 0; i < C; i++) setbit(&avail, i);
    int sat = solve(chosen, avail, K, side);
    if (sat) {
        printf("SAT   side=%d limit=%d K=%d  grid=%d  witness:", side, limit, K, witnessS);
        for (int i = 0; i < C; i++) if (getbit(&witness, i)) printf(" (%d,%d)", ccx[i], ccy[i]);
        printf("  nodes=%llu core=%d fullchecks=%llu\n", nodes, ncore, fullchecks);
    } else printf("UNSAT side=%d limit=%d K=%d  => a(n) > %d for all %d <= n <= %d   nodes=%llu core=%d fullchecks=%llu\n", side, limit, K, K, side, limit, nodes, ncore, fullchecks);
    return sat ? 10 : 20;
}
