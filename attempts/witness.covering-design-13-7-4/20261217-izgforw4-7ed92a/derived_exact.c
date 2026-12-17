/* Exhaustive search for (13,7,4) coverings with at most b blocks, built on derived designs.
 * Result of the runs below: no covering with 29 or fewer blocks. This is a computer search. The verifier of
 * this repository does not check it, and nobody has reviewed the program.
 *
 * WHY THE SEARCH IS COMPLETE (b = 29)
 * 1. In a (13,7,4) covering, the blocks through a point, without that point, form a (12,6,3) covering; those
 *    through two points form an (11,5,2) covering, those through three a (10,4,1) covering. So every triple
 *    lies in at least 3 blocks, every pair in at least 7 (in an (11,5,2) covering every point lies in at
 *    least 3 blocks, and 33 incidences need 7 blocks of size 5), and every point in at least 14.
 * 2. Mode p1 lists the 7-block (11,5,2) coverings. Such a covering has a point in exactly 3 blocks (35
 *    incidences on 11 points). Without the point, these blocks are three 4-subsets that cover the other 10
 *    points, and there are only three ways for them to overlap. For each, the other 4 blocks are searched.
 *    Result: 621 coverings, 2 isomorphism classes (isoclass.py).
 * 3. Mode p2 extends each of the 2 classes E by m six-subsets of the 11 points that cover every triple
 *    outside the blocks of E. m = 7: nothing, so there is no 14-block (12,6,3) covering (in one, every point
 *    lies in exactly 7 blocks) and every point of a (13,7,4) covering lies in at least 15 blocks. m = 8:
 *    3,528 + 3,532 sets. A 15-block (12,6,3) covering has a point in exactly 7 blocks (90 incidences on 12
 *    points), so this lists all of them: 68 isomorphism classes (coverings_12_6_3_all.txt). These results
 *    and the 2 classes of point 2 agree with Gordon, Patashnik, Petro and Taylor, "Minimum (12,6,3)
 *    covers" (1994).
 * 4. A covering with 29 blocks has 203 incidences = 13*15 + 8, so at least 5 points lie in exactly 15
 *    blocks. (A covering with fewer blocks becomes one with 29 by adding blocks.) Let x be such a point and
 *    D the 15 blocks through x without x; after renumbering, D is one of the 68 representatives. At least 4
 *    of the other 12 points lie in exactly 15 blocks. Mode p3 takes each of the 12 points as y in turn and
 *    assumes only that y lies in exactly 15 blocks. With d = number of blocks of D through y:
 *    step 1 lists every possible set S of the 15 - d blocks through y that avoid x (without y, they are
 *      six-subsets of the 11 other points that cover each triple T for which no block of D contains T+y);
 *    step 2 decides for each S whether b - 30 + d seven-subsets of the 11 points cover every 4-subset that
 *      is in no block of D or S.
 *    A covering would be found for each of its ordered pairs (x, y) of points in exactly 15 blocks.
 *    (The program keeps at most 9 needed blocks per point. That is enough for b = 29: no point lies in
 *    more than 10 blocks of any D, so step 2 has at most 9 blocks. With b = 30 a run with d = 10 would not
 *    be complete.)
 *
 * THE SEARCH (dfs): choose at most m blocks of size k on 11 points so that every listed t-subset lies in a
 * chosen block. It branches on an uncovered t-subset and tries the blocks through it; a block that was
 * tried is forbidden in the later branches of that node, so each solution is produced once. A branch is
 * cut only by counts that every solution satisfies: the uncovered t-subsets, and the numbers of blocks that
 * points, pairs and triples still need (from point 1 above, from "y lies in exactly 15 blocks", and from
 * the 8 spare incidences), must fit into the blocks that are left. dfs_simple is the same search with plain
 * bounds only, kept as a cross-check.
 *
 * USAGE (designs: one per line, block bitmasks, bit i = point i+1)
 *   derived_exact p1
 *   derived_exact p2 <file of E> <m> [simple]        (simple: use dfs_simple)
 *   derived_exact p3 <file of D> <b> <first> <count> <step> <y list> [options]
 *       takes the designs number first, first+step, ... (count of them, numbered from 0); y list is
 *       "1,2,..." or deg7 (the points in exactly 7 blocks of D) or deg8 (the points in more).
 *       options: printall (print every covering found, not only the first 3 per run), first (stop step 2
 *       at the first completion), simple1 / simple2 (use dfs_simple in step 1 / step 2), limit=N (give up
 *       on a step 2 instance after N nodes and count it as stopped), dump (print every step 2 instance),
 *       partial (print, for every S, the blocks through x and the blocks of S as one line of bitmasks).
 * Build: gcc -O2 -march=native -o derived_exact derived_exact.c
 *
 * RUNS IN THIS ATTEMPT: see the end of this file.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef unsigned long long u64;
#define NPT 11          /* points of the search */
#define MAXB 462        /* blocks: 5- or 6-subsets (462), 7-subsets (330) */
#define NW 6            /* words for a set of t-subsets (at most 330) */
#define NFW 8           /* words for a set of blocks */
#define MAXC 84         /* blocks through a t-subset */
#define QLV 9           /* a point needs at most 9 more blocks */
#define PLV 7           /* a pair at most 7 */
#define TLV 3           /* a triple at most 3 */

static int popc(u64 x) { return __builtin_popcountll(x); }

static unsigned pairmask[55], tripmask[165], quadmask[330];

static void build_indices(void)
{
    int a, b, c, d, n;
    n = 0;
    for (a = 0; a < NPT; a++) for (b = a + 1; b < NPT; b++) pairmask[n++] = 1u << a | 1u << b;
    n = 0;
    for (a = 0; a < NPT; a++) for (b = a + 1; b < NPT; b++) for (c = b + 1; c < NPT; c++)
        tripmask[n++] = 1u << a | 1u << b | 1u << c;
    n = 0;
    for (a = 0; a < NPT; a++) for (b = a + 1; b < NPT; b++) for (c = b + 1; c < NPT; c++)
        for (d = c + 1; d < NPT; d++) quadmask[n++] = 1u << a | 1u << b | 1u << c | 1u << d;
}

/* All k-subsets of the 11 points with the pairs, triples and t-subsets they contain. */
typedef struct {
    int k, t, nb, nt, nw, nc, capU, capT, capP;
    unsigned bmask[MAXB];
    u64 bpair[MAXB];
    u64 btrip[MAXB][3];
    u64 bcov[MAXB][NW];
    unsigned short cand[330][MAXC];     /* the blocks through each t-subset */
} engine;

static int binom(int n, int k) { int r = 1, i; for (i = 1; i <= k; i++) r = r * (n - k + i) / i; return r; }

static void build_engine(engine *e, int k, int t)
{
    unsigned m; int i, b, cnt[330];
    memset(e, 0, sizeof *e);
    e->k = k; e->t = t;
    for (m = 0; m < (1u << NPT); m++) {
        if (__builtin_popcount(m) != k) continue;
        b = e->nb++;
        e->bmask[b] = m;
        for (i = 0; i < 55; i++) if ((pairmask[i] & ~m) == 0) e->bpair[b] |= 1ULL << i;
        for (i = 0; i < 165; i++) if ((tripmask[i] & ~m) == 0) e->btrip[b][i >> 6] |= 1ULL << (i & 63);
        if (t == 2) e->bcov[b][0] = e->bpair[b];
        else if (t == 3) for (i = 0; i < 3; i++) e->bcov[b][i] = e->btrip[b][i];
        else for (i = 0; i < 330; i++) if ((quadmask[i] & ~m) == 0) e->bcov[b][i >> 6] |= 1ULL << (i & 63);
    }
    e->nt = t == 2 ? 55 : t == 3 ? 165 : 330;
    e->nw = (e->nt + 63) / 64;
    memset(cnt, 0, sizeof cnt);
    for (b = 0; b < e->nb; b++)
        for (i = 0; i < e->nt; i++)
            if (e->bcov[b][i >> 6] >> (i & 63) & 1) e->cand[i][cnt[i]++] = (unsigned short)b;
    e->nc = cnt[0];
    e->capU = binom(k, t); e->capT = binom(k, 3); e->capP = binom(k, 2);
}

/* Search state. U: t-subsets not yet covered. QL[j], PL[j], TL[j]: the points, pairs and triples that
 * still need at least j+1 more blocks. F: blocks that may not be used any more. */
typedef struct {
    u64 U[NW];
    u64 TL[TLV][3];
    u64 PL[PLV];
    unsigned QL[QLV];
    u64 F[NFW];
} state;

typedef struct ctx {
    const engine *e;
    int chosen[16];
    void (*sol)(struct ctx *, int nblocks);     /* called when nothing is left uncovered */
    u64 nodes;
    u64 limit;          /* stop after this many nodes (0 = no limit) */
    int stopped;        /* 1: limit reached, 2: stopped by sol */
} ctx;

/* The state after block b is added. */
static void add_block(const engine *e, const state *s, int b, state *c)
{
    int i, l;
    for (i = 0; i < e->nw; i++) c->U[i] = s->U[i] & ~e->bcov[b][i];
    for (i = e->nw; i < NW; i++) c->U[i] = 0;
    for (l = 0; l < QLV; l++)
        c->QL[l] = s->QL[l] & ~(e->bmask[b] & ~(l + 1 < QLV ? s->QL[l + 1] : 0u));
    for (l = 0; l < PLV; l++)
        c->PL[l] = s->PL[l] & ~(e->bpair[b] & ~(l + 1 < PLV ? s->PL[l + 1] : 0ULL));
    for (l = 0; l < TLV; l++)
        for (i = 0; i < 3; i++)
            c->TL[l][i] = s->TL[l][i] & ~(e->btrip[b][i] & ~(l + 1 < TLV ? s->TL[l + 1][i] : 0ULL));
}

/* Counts that every solution with at most `left` more blocks satisfies. Returns 0 when one fails; else
 * sets the points, pairs and triples that need all `left` blocks, which every further block must contain. */
static int bounds(const engine *e, const state *s, int left, int cnt, unsigned *qmust, u64 *pmust, u64 *tmust)
{
    int i, j, def;
    if (cnt > e->capU * left) return 0;               /* a block covers at most capU t-subsets */
    if (left < QLV && s->QL[left]) return 0;          /* a point needs more than `left` blocks */
    for (def = 0, j = 0; j < QLV; j++) def += __builtin_popcount(s->QL[j]);
    if (def > e->k * left) return 0;                  /* a block has k points */
    *qmust = left - 1 < QLV ? s->QL[left - 1] : 0u;
    if (left < PLV && s->PL[left]) return 0;
    for (def = 0, j = 0; j < PLV; j++) def += popc(s->PL[j]);
    if (def > e->capP * left) return 0;
    *pmust = left - 1 < PLV ? s->PL[left - 1] : 0;
    if (left < TLV && (s->TL[left][0] | s->TL[left][1] | s->TL[left][2])) return 0;
    for (def = 0, j = 0; j < TLV; j++) def += popc(s->TL[j][0]) + popc(s->TL[j][1]) + popc(s->TL[j][2]);
    if (def > e->capT * left) return 0;
    for (i = 0; i < 3; i++) tmust[i] = left - 1 < TLV ? s->TL[left - 1][i] : 0;
    return 1;
}
static int has_must(const engine *e, int b, unsigned qmust, u64 pmust, const u64 *tmust)
{
    return (qmust & ~e->bmask[b]) == 0 && (pmust & ~e->bpair[b]) == 0 &&
           ((tmust[0] & ~e->btrip[b][0]) | (tmust[1] & ~e->btrip[b][1]) | (tmust[2] & ~e->btrip[b][2])) == 0;
}

static void dfs(ctx *cx, const state *s, int left, int depth)
{
    const engine *e = cx->e;
    int i, j, b, cnt = 0, T = -1, best, thr, sum, top[16];
    u64 any = 0, pmust, tmust[3];
    unsigned qmust;
    u64 F[NFW];
    unsigned char cap[MAXB];
    state c;

    cx->nodes++;
    if (cx->limit && cx->nodes > cx->limit) { cx->stopped = 1; return; }
    for (i = 0; i < e->nw; i++) { any |= s->U[i]; cnt += popc(s->U[i]); }
    if (!any) { cx->sol(cx, depth); return; }
    if (left == 0) return;
    if (!bounds(e, s, left, cnt, &qmust, &pmust, tmust)) return;
    memcpy(F, s->F, sizeof F);
    if (left == 1) {
        /* one block must cover everything that is left */
        for (i = 0; i < e->nw; i++) if (s->U[i]) { T = i * 64 + __builtin_ctzll(s->U[i]); break; }
        for (j = 0; j < e->nc; j++) {
            u64 miss = 0;
            b = e->cand[T][j];
            if ((F[b >> 6] >> (b & 63) & 1) || !has_must(e, b, qmust, pmust, tmust)) continue;
            for (i = 0; i < e->nw; i++) miss |= s->U[i] & ~e->bcov[b][i];
            if (miss) continue;
            cx->chosen[depth] = b;
            cx->sol(cx, depth + 1);
            if (cx->stopped) return;
        }
        return;
    }
    /* cap[b]: how many uncovered t-subsets block b would cover now (0 for blocks that cannot be used).
     * The `left` best blocks together must reach cnt. */
    for (i = 0; i < left; i++) top[i] = 0;
    for (b = 0; b < e->nb; b++) {
        int cb = 0;
        if (!(F[b >> 6] >> (b & 63) & 1) && has_must(e, b, qmust, pmust, tmust)) {
            for (i = 0; i < e->nw; i++) cb += popc(s->U[i] & e->bcov[b][i]);
            if (cb > top[left - 1]) {
                for (i = left - 1; i > 0 && top[i - 1] < cb; i--) top[i] = top[i - 1];
                top[i] = cb;
            }
        }
        cap[b] = (unsigned char)cb;
    }
    for (sum = 0, i = 0; i < left; i++) sum += top[i];
    if (sum < cnt) return;
    /* a block is worth trying only if, with the best left-1 other blocks, it can reach cnt */
    thr = cnt - (sum - top[left - 1]);
    if (thr < 1) thr = 1;
    /* branch on the uncovered t-subset that has the fewest blocks worth trying */
    best = 1 << 30;
    for (i = 0; i < e->nw; i++) {
        u64 w = s->U[i];
        while (w) {
            int t = i * 64 + __builtin_ctzll(w), n = 0;
            w &= w - 1;
            for (j = 0; j < e->nc && n < best; j++) n += cap[e->cand[t][j]] >= thr;
            if (n < best) { best = n; T = t; if (n == 0) return; }
        }
    }
    for (j = 0; j < e->nc; j++) {
        b = e->cand[T][j];
        if (cap[b] < thr) continue;        /* this also skips the forbidden blocks: their cap is 0 */
        add_block(e, s, b, &c);
        memcpy(c.F, F, sizeof F);
        cx->chosen[depth] = b;
        dfs(cx, &c, left - 1, depth + 1);
        if (cx->stopped) return;
        F[b >> 6] |= 1ULL << (b & 63);
    }
}

/* The same search with the plain bounds only: it branches on the first uncovered t-subset and tries every
 * block through it. Much slower; used to cross-check dfs (options simple1 and simple2 of mode p3). */
static void dfs_simple(ctx *cx, const state *s, int left, int depth)
{
    const engine *e = cx->e;
    int i, j, cnt = 0, T = -1;
    u64 any = 0, pmust, tmust[3];
    unsigned qmust;
    u64 F[NFW];
    state c;

    cx->nodes++;
    if (cx->limit && cx->nodes > cx->limit) { cx->stopped = 1; return; }
    for (i = 0; i < e->nw; i++) { any |= s->U[i]; cnt += popc(s->U[i]); }
    if (!any) { cx->sol(cx, depth); return; }
    if (left == 0) return;
    if (!bounds(e, s, left, cnt, &qmust, &pmust, tmust)) return;
    for (i = 0; i < e->nw; i++) if (s->U[i]) { T = i * 64 + __builtin_ctzll(s->U[i]); break; }
    memcpy(F, s->F, sizeof F);
    for (j = 0; j < e->nc; j++) {
        int b = e->cand[T][j];
        if (F[b >> 6] >> (b & 63) & 1) continue;
        if (has_must(e, b, qmust, pmust, tmust)) {
            add_block(e, s, b, &c);
            memcpy(c.F, F, sizeof F);
            cx->chosen[depth] = b;
            dfs_simple(cx, &c, left - 1, depth + 1);
            if (cx->stopped) return;
        }
        F[b >> 6] |= 1ULL << (b & 63);
    }
}

/* Record that a point, pair or triple needs n more blocks. Returns 0 when n is beyond the levels. */
static int set_q(state *s, int z, int n) { int j; if (n > QLV) return 0; for (j = 0; j < n; j++) s->QL[j] |= 1u << z; return 1; }
static int set_p(state *s, int p, int n) { int j; if (n > PLV) return 0; for (j = 0; j < n; j++) s->PL[j] |= 1ULL << p; return 1; }
static int set_t(state *s, int t, int n) { int j; if (n > TLV) return 0; for (j = 0; j < n; j++) s->TL[j][t >> 6] |= 1ULL << (t & 63); return 1; }

static engine E52, E63, E74;

/* ------------------------------------------------------------------ p1 */
static unsigned p1_fixed[3];
static u64 p1_count;
static void p1_sol(ctx *cx, int n)
{
    int i;
    if (n != 4) { printf("UNEXPECTED: pair covering with %d blocks\n", 3 + n); exit(1); }
    for (i = 0; i < 3; i++) printf("%u ", p1_fixed[i]);
    for (i = 0; i < 4; i++) printf("%u%c", cx->e->bmask[cx->chosen[i]], i == 3 ? '\n' : ' ');
    p1_count++;
}
static void mode_p1(void)
{
    /* the three blocks through point 1, without it, in the three possible patterns (points 2..11) */
    static const int pat[3][3][4] = {
        {{1, 2, 3, 4}, {1, 5, 6, 7}, {1, 8, 9, 10}},      /* one point in all three */
        {{1, 2, 3, 4}, {1, 2, 5, 6}, {7, 8, 9, 10}},      /* two blocks share two points */
        {{1, 2, 3, 4}, {1, 5, 6, 7}, {2, 8, 9, 10}}};     /* one block shares a point with each of the others */
    int p, i, j, b;
    for (p = 0; p < 3; p++) {
        ctx cx; state s;
        memset(&cx, 0, sizeof cx); memset(&s, 0, sizeof s);
        cx.e = &E52; cx.sol = p1_sol;
        for (i = 0; i < 3; i++) {
            p1_fixed[i] = 1u;
            for (j = 0; j < 4; j++) p1_fixed[i] |= 1u << pat[p][i][j];
        }
        for (i = 0; i < 55; i++) {
            int in = 0;
            for (j = 0; j < 3; j++) if ((pairmask[i] & ~p1_fixed[j]) == 0) in = 1;
            if (!in) s.U[0] |= 1ULL << i;
        }
        for (b = 0; b < E52.nb; b++) if (E52.bmask[b] & 1u) s.F[b >> 6] |= 1ULL << (b & 63);   /* no further block through point 1 */
        dfs(&cx, &s, 4, 0);
        fprintf(stderr, "pattern %d: nodes %llu, coverings so far %llu\n", p, cx.nodes, p1_count);
    }
}

/* ------------------------------------------------------------------ p2 */
static unsigned p2_E[16]; static int p2_m, p2_ne; static u64 p2_count;
static void p2_sol(ctx *cx, int n)
{
    int i;
    if (n != p2_m) { printf("UNEXPECTED: completion with %d instead of %d blocks\n", n, p2_m); exit(1); }
    for (i = 0; i < p2_ne; i++) printf("%u ", p2_E[i] | 1u << 11);
    for (i = 0; i < n; i++) printf("%u%c", cx->e->bmask[cx->chosen[i]], i == n - 1 ? '\n' : ' ');
    p2_count++;
}
static int read_design(FILE *f, unsigned *bl, int max)
{
    char line[4096]; int n = 0; char *p, *q;
    if (!fgets(line, sizeof line, f)) return -1;
    for (p = line;; p = q) { unsigned long v = strtoul(p, &q, 10); if (q == p) break; if (n < max) bl[n] = (unsigned)v; n++; }
    return n;
}
static void mode_p2(const char *fn, int m, int simple)
{
    FILE *f = fopen(fn, "r"); int n, idx = 0, i, j, z;
    if (!f) { perror(fn); exit(1); }
    p2_m = m;
    while ((n = read_design(f, p2_E, 16)) >= 0) {
        ctx cx; state s; u64 before = p2_count; clock_t t0 = clock();
        if (n == 0) continue;
        p2_ne = n;
        memset(&cx, 0, sizeof cx); memset(&s, 0, sizeof s);
        cx.e = &E63; cx.sol = p2_sol;
        for (i = 0; i < 165; i++) {
            int in = 0;
            for (j = 0; j < n; j++) if ((tripmask[i] & ~p2_E[j]) == 0) in = 1;
            if (!in) s.U[i >> 6] |= 1ULL << (i & 63);
        }
        for (i = 0; i < 55; i++) {             /* every pair of a (12,6,3) covering lies in at least 3 blocks */
            int c = 0;
            for (j = 0; j < n; j++) if ((pairmask[i] & ~p2_E[j]) == 0) c++;
            if (c < 3) set_p(&s, i, 3 - c);
        }
        for (z = 0; z < NPT; z++) {            /* every point lies in at least 7 blocks */
            int c = 0;
            for (j = 0; j < n; j++) if (p2_E[j] >> z & 1) c++;
            if (c < 7) set_q(&s, z, 7 - c);
        }
        if (simple) dfs_simple(&cx, &s, m, 0); else dfs(&cx, &s, m, 0);
        fprintf(stderr, "E %d: nodes %llu, completions %llu, %.1f s\n", idx, cx.nodes, p2_count - before,
                (double)(clock() - t0) / CLOCKS_PER_SEC);
        idx++;
    }
    fprintf(stderr, "total completions %llu\n", p2_count);
}

/* ------------------------------------------------------------------ p3 */
static struct {
    int b, d, e, r, y, pts[NPT], dD[NPT], lamy[NPT];
    unsigned Dm[15];          /* the blocks of D on the 11 points other than y */
    int Dy[15];               /* does the block contain y */
    unsigned Dfull[15];
    u64 nS, nS2, nodes2, maxnodes2, found, undecided;
    u64 limit2;
    int dump, partial, printall, simple1, simple2, firstonly;
} P3;

static void p3_print(ctx *c1, ctx *c2, int n2)
{
    int i, z; unsigned m;
    printf("COVERING b<=%d:", P3.b);
    for (i = 0; i < 15; i++) printf(" %u", P3.Dfull[i] | 1u << 12);
    for (i = 0; i < P3.e; i++) {
        unsigned s = c1->e->bmask[c1->chosen[i]];
        for (m = 1u << P3.y, z = 0; z < NPT; z++) if (s >> z & 1) m |= 1u << P3.pts[z];
        printf(" %u", m);
    }
    for (i = 0; i < n2; i++) {
        unsigned s = c2->e->bmask[c2->chosen[i]];
        for (m = 0, z = 0; z < NPT; z++) if (s >> z & 1) m |= 1u << P3.pts[z];
        printf(" %u", m);
    }
    printf("\n"); fflush(stdout);
}
static ctx *p3_c1;
static void p3_sol2(ctx *cx, int n)
{
    P3.found++;
    if (P3.printall || P3.found <= 3) p3_print(p3_c1, cx, n);
    if (P3.firstonly) cx->stopped = 2;
}
/* Step 2, called for every set S that step 1 produces. */
static void p3_sol1(ctx *c1, int n)
{
    ctx c2; state s; unsigned S[16]; int i, j, z, excess = 0; u64 f0 = P3.found;
    if (n != P3.e) { printf("UNEXPECTED: step 1 solution with %d instead of %d blocks\n", n, P3.e); exit(1); }
    P3.nS++;
    for (i = 0; i < n; i++) S[i] = c1->e->bmask[c1->chosen[i]];
    memset(&s, 0, sizeof s);
    for (z = 0; z < NPT; z++) {                /* every point lies in at least 15 blocks */
        int need = 15 - P3.dD[z];
        for (i = 0; i < n; i++) need -= S[i] >> z & 1;
        if (need < 0) excess -= need;
        if (need > 0 && !set_q(&s, z, need)) return;
    }
    if (excess > 7 * P3.b - 195) return;       /* the 11 points have 7b - 30 incidences in all */
    for (i = 0; i < 55; i++) {                 /* every pair lies in at least 7 blocks */
        int c = 0;
        for (j = 0; j < 15; j++) if ((pairmask[i] & ~P3.Dm[j]) == 0) c++;
        for (j = 0; j < n; j++) if ((pairmask[i] & ~S[j]) == 0) c++;
        if (c < 7 && !set_p(&s, i, 7 - c)) return;
    }
    for (i = 0; i < 165; i++) {                /* every triple lies in at least 3 blocks */
        int c = 0;
        for (j = 0; j < 15; j++) if ((tripmask[i] & ~P3.Dm[j]) == 0) c++;
        for (j = 0; j < n; j++) if ((tripmask[i] & ~S[j]) == 0) c++;
        if (c < 3) set_t(&s, i, 3 - c);
    }
    for (i = 0; i < 330; i++) {                /* the 4-subsets that are in no block yet */
        int in = 0;
        for (j = 0; j < 15 && !in; j++) if ((quadmask[i] & ~P3.Dm[j]) == 0) in = 1;
        for (j = 0; j < n && !in; j++) if ((quadmask[i] & ~S[j]) == 0) in = 1;
        if (!in) s.U[i >> 6] |= 1ULL << (i & 63);
    }
    P3.nS2++;
    if (P3.partial) {                          /* the blocks through x and the blocks of S, on the 13 points */
        unsigned m;
        for (i = 0; i < 15; i++) printf("%u ", P3.Dfull[i] | 1u << 12);
        for (i = 0; i < n; i++) {
            for (m = 1u << P3.y, z = 0; z < NPT; z++) if (S[i] >> z & 1) m |= 1u << P3.pts[z];
            printf("%u%c", m, i == n - 1 ? '\n' : ' ');
        }
    }
    if (P3.dump) {
        printf("INSTANCE r=%d U=", P3.r);
        for (i = 0; i < 330; i++) if (s.U[i >> 6] >> (i & 63) & 1) printf("%u,", quadmask[i]);
        printf("\n");
    }
    memset(&c2, 0, sizeof c2);
    c2.e = &E74; c2.sol = p3_sol2; c2.limit = P3.limit2;
    p3_c1 = c1;
    if (P3.simple2) dfs_simple(&c2, &s, P3.r, 0); else dfs(&c2, &s, P3.r, 0);
    if (c2.stopped == 1) P3.undecided++;
    if (P3.dump) printf("RESULT %s nodes %llu\n", P3.found > f0 ? "yes" : c2.stopped == 1 ? "undecided" : "no", c2.nodes);
    P3.nodes2 += c2.nodes;
    if (c2.nodes > P3.maxnodes2) P3.maxnodes2 = c2.nodes;
}
static void p3_run(int idx, const unsigned *D, int b, int y)
{
    ctx c1; state s; int i, j, z, k = 0, d = 0;
    struct timespec t0, t1;
    clock_gettime(CLOCK_MONOTONIC, &t0);
    P3.nS = P3.nS2 = P3.nodes2 = P3.maxnodes2 = P3.found = P3.undecided = 0;
    P3.b = b; P3.y = y;
    for (z = 0; z < 12; z++) if (z != y) P3.pts[k++] = z;
    for (i = 0; i < 15; i++) {
        unsigned m = 0;
        P3.Dfull[i] = D[i];
        P3.Dy[i] = D[i] >> y & 1; d += P3.Dy[i];
        for (z = 0; z < NPT; z++) if (D[i] >> P3.pts[z] & 1) m |= 1u << z;
        P3.Dm[i] = m;
    }
    P3.d = d; P3.e = 15 - d; P3.r = b - 30 + d;
    for (z = 0; z < NPT; z++) {
        P3.dD[z] = P3.lamy[z] = 0;
        for (i = 0; i < 15; i++) if (P3.Dm[i] >> z & 1) { P3.dD[z]++; P3.lamy[z] += P3.Dy[i]; }
    }
    memset(&c1, 0, sizeof c1); memset(&s, 0, sizeof s);
    c1.e = &E63; c1.sol = p3_sol1;
    for (i = 0; i < 165; i++) {                /* triples T for which T+y is in no block of D */
        int in = 0;
        for (j = 0; j < 15; j++) if (P3.Dy[j] && (tripmask[i] & ~P3.Dm[j]) == 0) in = 1;
        if (!in) s.U[i >> 6] |= 1ULL << (i & 63);
    }
    for (i = 0; i < 55; i++) {                 /* every triple {y,z,w} lies in at least 3 blocks */
        int c = 0;
        for (j = 0; j < 15; j++) if (P3.Dy[j] && (pairmask[i] & ~P3.Dm[j]) == 0) c++;
        if (c < 3) set_p(&s, i, 3 - c);
    }
    for (z = 0; z < NPT; z++) {
        /* the pair {y,z} lies in at least 7 blocks; and z must reach 15 blocks with at most r later ones */
        int n1 = 7 - P3.lamy[z], n2 = 15 - P3.r - P3.dD[z];
        if (n2 > n1) n1 = n2;
        if (n1 > 0) set_q(&s, z, n1);
    }
    if (P3.simple1) dfs_simple(&c1, &s, P3.e, 0); else dfs(&c1, &s, P3.e, 0);
    clock_gettime(CLOCK_MONOTONIC, &t1);
    printf("D %d y %d d %d e %d r %d: step1 nodes %llu, S %llu, S tested %llu, step2 nodes %llu (max %llu), stopped %llu, found %llu, %.1f s\n",
           idx, y + 1, d, P3.e, P3.r, c1.nodes, P3.nS, P3.nS2, P3.nodes2, P3.maxnodes2,
           P3.undecided, P3.found, (t1.tv_sec - t0.tv_sec) + 1e-9 * (t1.tv_nsec - t0.tv_nsec));
    fflush(stdout);
}
static void mode_p3(int argc, char **argv)
{
    FILE *f = fopen(argv[2], "r");
    int b = atoi(argv[3]), first = atoi(argv[4]), count = atoi(argv[5]), step = atoi(argv[6]);
    unsigned D[16]; int n, idx = -1, a;
    if (!f) { perror(argv[2]); exit(1); }
    if (step < 1) step = 1;
    for (a = 8; a < argc; a++) {
        if (!strcmp(argv[a], "dump")) P3.dump = 1;
        else if (!strcmp(argv[a], "partial")) P3.partial = 1;
        else if (!strcmp(argv[a], "printall")) P3.printall = 1;
        else if (!strcmp(argv[a], "simple1")) P3.simple1 = 1;
        else if (!strcmp(argv[a], "simple2")) P3.simple2 = 1;
        else if (!strcmp(argv[a], "first")) P3.firstonly = 1;
        else if (!strncmp(argv[a], "limit=", 6)) P3.limit2 = strtoull(argv[a] + 6, NULL, 10);
        else { fprintf(stderr, "unknown option %s\n", argv[a]); exit(2); }
    }
    while ((n = read_design(f, D, 16)) >= 0) {
        int ys[12], ny = 0, i, z, deg[12];
        if (n == 0) continue;
        idx++;
        if (idx < first || (idx - first) % step || (idx - first) / step >= count) continue;
        if (n != 15) { printf("D %d: %d blocks, skipped\n", idx, n); continue; }
        for (z = 0; z < 12; z++) for (deg[z] = 0, i = 0; i < 15; i++) deg[z] += D[i] >> z & 1;
        if (!strcmp(argv[7], "deg7")) {
            for (z = 0; z < 12; z++) if (deg[z] == 7) ys[ny++] = z;
        } else if (!strcmp(argv[7], "deg8")) {
            for (z = 0; z < 12; z++) if (deg[z] > 7) ys[ny++] = z;
        } else {
            char *p = argv[7], *q;
            for (;; p = q + 1) {
                long v = strtol(p, &q, 10);
                if (q == p || v < 1 || v > 12 || ny == 12) break;
                ys[ny++] = (int)v - 1;
                if (*q != ',') break;
            }
        }
        for (i = 0; i < ny; i++) p3_run(idx, D, b, ys[i]);
    }
}

int main(int argc, char **argv)
{
    build_indices();
    build_engine(&E52, 5, 2); build_engine(&E63, 6, 3); build_engine(&E74, 7, 4);
    if (argc >= 2 && !strcmp(argv[1], "p1")) mode_p1();
    else if (argc >= 4 && !strcmp(argv[1], "p2")) mode_p2(argv[2], atoi(argv[3]), argc > 4 && !strcmp(argv[4], "simple"));
    else if (argc >= 8 && !strcmp(argv[1], "p3")) mode_p3(argc, argv);
    else { fprintf(stderr, "usage: see the header of derived_exact.c\n"); return 2; }
    return 0;
}

/* RUNS IN THIS ATTEMPT (a cloud machine with 4 cores; node counts are reproducible, times are not)
 *
 * The lists (points 2 and 3 of the header)
 *   derived_exact p1 > p1.txt
 *       621 coverings (7,741 nodes)
 *   python3 isoclass.py 11 p1.txt 1 coverings_11_5_2.txt
 *       2 isomorphism classes, 528 and 93 of the 621
 *   anneal_gen 11 5 2 7 20 11 0.5 20000 3000 0 > s.txt
 *   python3 isoclass.py 11 s.txt 1 out.txt coverings_11_5_2.txt
 *       3,000 annealed 7-block (11,5,2) coverings, all in these 2 classes (2,745 and 255 of them)
 *   derived_exact p2 coverings_11_5_2.txt 7
 *       no completion (13,922 nodes); with "simple" none either (45,750,119 nodes)
 *   derived_exact p2 coverings_11_5_2.txt 8 > p2_8.txt
 *       3,528 + 3,532 = 7,060 completions (6,052,373 nodes, 15 s); with "simple" the same 7,060 sets
 *       (13,308,549,055 nodes, 15 minutes)
 *   python3 isoclass.py 12 p2_8.txt 1 coverings_12_6_3_all.txt coverings_12_6_3.txt
 *       68 isomorphism classes, no isomorphism test left undecided. The 340 annealed coverings of
 *       coverings_12_6_3.txt all fall into these classes, and each class contains some of them.
 *   python3 count_check.py coverings_11_5_2.txt p2_8.txt
 *       the two (11,5,2) classes have 16 and 96 automorphisms, and each of the 68 class sizes is what
 *       these and the automorphisms of the class predict.
 *
 * The main search (point 4), one process per core, w = 0, 1, 2, 3:
 *   derived_exact p3 coverings_12_6_3_all.txt 29 $w 17 4 1,2,3,4,5,6,7,8,9,10,11,12 limit=20000000000
 *   -> derived_exact_29_log.txt (816 lines, sorted): no covering found, and no instance stopped by the limit.
 *       d   runs   sets S per run      sets S in all     step 1 nodes   step 2 nodes   largest step 2 instance
 *       7    468   3,528 or 3,532        1,651,380    1,910,452,061     51,664,029       1,390
 *       8    290   21 or 42                  9,282       18,692,341      2,977,293       4,711
 *       9     56   1 or 2                       64           42,707        546,310     106,944
 *      10      2   1                             2               10         13,672       6,836
 *     all    816                         1,660,728    1,929,187,119     55,201,304     106,944
 *   (d = number of blocks of D through y.) The search was run twice. The first run used an earlier build
 *   of this file (the same search; other option names, and code that was not used and has been removed)
 *   and took 5,033 s of CPU time. The second run used this file, with "partial" added to the command for the
 *   cross-check below. Both runs give the same counts in all 816 lines. The log is from the second run,
 *   which shared the machine with other jobs and was paused for 22 minutes, so the times in it are long.
 *
 * Test on known coverings: asked for 30 blocks, the search must find them again (w = 0, 1, 2, 3):
 *   python3 validate_known.py coverings_30.txt 30 $w 4
 *   -> validate_30_log.txt (792 lines, sorted): for each of the 66 coverings of coverings_30.txt and each
 *      ordered pair (x, y) of its points in exactly 15 blocks, the covering is among the coverings found
 *      (24 runs with d = 7, 104 with d = 8, 664 with d = 9; 825,117 coverings found in all).
 *   The log was made before this file had its final form: by the earlier build, whose lines say "case A"
 *   after y and "undecided" for "stopped", called by a shell script that did what validate_known.py does
 *   (with limit=2000000000, never reached). With this file, validate_known.py repeated 36 of these runs
 *   (the 24 with d = 7 and the 12 of the first covering) and gave the same counts.
 *
 * Cross-checks of the search at 29 blocks
 *   The plain routine dfs_simple in place of dfs (w = 0, 1, 2, 3):
 *     derived_exact p3 coverings_12_6_3_all.txt 29 $w 17 4 deg8 simple1 simple2 limit=3000000000
 *     derived_exact p3 coverings_12_6_3_all.txt 29 $w 17 4 deg7 simple2 limit=20000000000
 *     -> derived_exact_29_simple_log.txt (816 lines, sorted): the same number of sets S in every run, no covering,
 *        no instance stopped. deg8, both steps plain: 22,169,911,889 and 16,420,619,529 nodes, the
 *        largest step 2 instance 1,343,519,071. deg7, step 2 plain: 159,063,264,230 nodes, the largest
 *        instance 927,485.
 *     Step 1 of the deg7 runs was not repeated with dfs_simple, which would take days. It is the list of
 *     point 3 again: the blocks of D through y form a 7-block (11,5,2) covering and S runs over its
 *     completions, 3,528 or 3,532 of them, as "p2 ... 8 simple" found for the two classes.
 *   exchange.c, a separate program of this attempt that knows nothing of x, y or the counts used here:
 *     with "partial" the main search prints its partial designs (the 15 blocks through x and the blocks
 *     of S). From the 1,651,380 of them with 23 blocks (the runs with d = 7), every 50th of each process
 *     was taken, 33,026 in all:
 *       derived_exact p3 ... (as the main search) partial | awk 'NF==23 && ++n%50==0' > sample_$w.txt
 *       exchange sample_$w.txt 0 6
 *     -> for each of them, no 6 blocks of any kind complete it to a covering (56,523,176 calls of its search).
 */
