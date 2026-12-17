# Exact search for (13,7,4) covering designs with at most b blocks that are invariant under a
# given permutation group G of the 13 points. The blocks of such a design are a union of orbits
# of G on 7-subsets, and it is a covering exactly when one representative of every orbit of G on
# 4-subsets is covered.
#
# Usage: symmetric_search.py "<generators>" <b> <seconds> <workers> <output file> [--backtrack | --dump]
#   generators: cycles on points 1..13, "/" between cycles, ";" between generators,
#               for example "1,2,3,4,5/6,7,8,9,10" (unlisted points are fixed).
#   default:     CP-SAT (OR-Tools) on one 0/1 variable per block orbit, with the redundant constraint
#                that every point lies in at least 14 blocks (the blocks through a point, with the point
#                removed, form a (12,6,3) covering, and the Schonheim bound for that is 14).
#   --backtrack: plain exhaustive backtracking in exact integer arithmetic, no solver and no
#                redundant constraint; <seconds> and <workers> are ignored.
#   --dump:      no search; write the orbit model to <output file> as text for cover_exact.c
#                (<seconds> and <workers> are ignored).
# Prints FEASIBLE/OPTIMAL (and writes the design), INFEASIBLE, or UNKNOWN (time ran out).
#
# Runs in this attempt, all with b = 29:
#   "1,2,3,4,5,6,7,8,9,10,11,12,13"  INFEASIBLE (CP-SAT 0.2 s; --backtrack agrees)
#   "1,2,3,4,5,6,7,8,9,10,11"        INFEASIBLE (CP-SAT 0.0 s; --backtrack agrees)
#   "1,2,3,4,5,6,7"                  INFEASIBLE (CP-SAT 114.8 s, 1 worker; --backtrack agrees)
#   "1,2,3,4,5/6,7,8,9,10"           UNKNOWN (150 s with 1 worker, then 180 s with 2 workers)
#   "1,2,3,4,5"                      UNKNOWN (240 s with 2 workers); --backtrack was stopped after 15 minutes
# The two order 5 cases were settled later by orbit_exact.c and by cover_exact.c (both INFEASIBLE);
# cover_exact.c read the models that --dump wrote for the five groups above.
# Sanity check of the encoding: "1,2,3,4,5,6,7" with b = 50 gives a 50-block design that
# `bun frontier diagnose` accepts as a valid covering.
import sys, json, itertools, time
V, K, T = 13, 7, 4

def perm(spec):
    p = list(range(V))
    for cyc in spec.split('/'):
        c = [int(x) - 1 for x in cyc.split(',')]
        for i in range(len(c)):
            p[c[i]] = c[(i + 1) % len(c)]
    return tuple(p)

args = [a for a in sys.argv[1:] if a not in ('--backtrack', '--dump')]
backtrack = '--backtrack' in sys.argv
dump = '--dump' in sys.argv
gens = [perm(s) for s in args[0].split(';')]
b = int(args[1]); tl = float(args[2]); workers = int(args[3]); out = args[4]

ident = tuple(range(V)); G = {ident}; todo = [ident]
while todo:
    g = todo.pop()
    for h in gens:
        gh = tuple(h[g[i]] for i in range(V))
        if gh not in G:
            G.add(gh); todo.append(gh)
G = list(G)

def orbits(k):
    seen = {}; orbs = []
    for S in itertools.combinations(range(V), k):
        if S in seen: continue
        orb = {tuple(sorted(g[i] for i in S)) for g in G}
        for X in orb: seen[X] = len(orbs)
        orbs.append(sorted(orb))
    return orbs, seen

borb, bidx = orbits(K); torb, _ = orbits(T)
# covers[t]: the block orbits that contain a block covering the representative of 4-subset orbit t
covers = []
for o in torb:
    S = o[0]; rest = [p for p in range(V) if p not in S]
    covers.append(sorted({bidx[tuple(sorted(S + E))] for E in itertools.combinations(rest, K - T)}))
head = (f"group order {len(G)} generators {args[0]} block-orbits {len(borb)} "
        f"(sizes {sorted(set(len(o) for o in borb))}) 4-subset-orbits {len(torb)} b<={b}")

def report(status, chosen, secs, how):
    print(f"{head}: {status} in {secs:.1f}s ({how})", flush=True)
    if chosen is not None:
        sol = [[p + 1 for p in B] for i in chosen for B in borb[i]]
        print("FOUND blocks:", len(sol)); json.dump({"blocks": sol}, open(out, "w"))

if dump:
    # write the orbit model as a text file for cover_exact.c: first line "<4-subset orbits> <block orbits>",
    # then one line per block orbit (its blocks as bitmasks, bit x = point x+1), then one line per
    # 4-subset orbit (its size, then the block orbits that cover it)
    with open(out, "w") as f:
        f.write(f"{len(torb)} {len(borb)}\n")
        for o in borb: f.write(" ".join(str(sum(1 << p for p in B)) for B in o) + "\n")
        for t, ids in enumerate(covers): f.write(f"{len(torb[t])} " + " ".join(map(str, ids)) + "\n")
    print(f"{head}: model written to {out}")
elif backtrack:
    t0 = time.time()
    order = sorted(range(len(torb)), key=lambda t: len(covers[t]))   # most constrained first
    pos = {t: i for i, t in enumerate(order)}
    cov = [0] * len(borb)
    for t, ids in enumerate(covers):
        for i in ids: cov[i] |= 1 << pos[t]
    size = [len(o) for o in borb]
    cand = [covers[t] for t in order]
    ratio = max(cov[i].bit_count() / size[i] for i in range(len(borb)))  # 4-subset orbits covered per block, at most
    nodes = 0
    def rec(unc, budget, chosen):
        global nodes
        nodes += 1
        if unc == 0: return chosen
        if unc.bit_count() > ratio * budget + 1e-9: return None
        t = (unc & -unc).bit_length() - 1
        for i in cand[t]:
            if size[i] <= budget:
                r = rec(unc & ~cov[i], budget - size[i], chosen + [i])
                if r is not None: return r
        return None
    sys.setrecursionlimit(10000)
    res = rec((1 << len(torb)) - 1, b, [])
    report("FEASIBLE" if res is not None else "INFEASIBLE", res, time.time() - t0, f"backtracking, {nodes} nodes")
else:
    from ortools.sat.python import cp_model
    m = cp_model.CpModel()
    y = [m.NewBoolVar(f"y{i}") for i in range(len(borb))]
    for ids in covers:
        m.AddBoolOr([y[i] for i in ids])
    m.Add(sum(len(borb[i]) * y[i] for i in range(len(borb))) <= b)
    for p in range(V):
        m.Add(sum(sum(1 for B in borb[i] if p in B) * y[i] for i in range(len(borb))) >= 14)
    s = cp_model.CpSolver(); s.parameters.max_time_in_seconds = tl; s.parameters.num_workers = workers
    r = s.Solve(m)
    ok = r in (cp_model.OPTIMAL, cp_model.FEASIBLE)
    report(s.StatusName(r), [i for i in range(len(borb)) if s.Value(y[i])] if ok else None, s.WallTime(), f"CP-SAT, {workers} workers")
