# Double count for the list of 15-block (12,6,3) coverings that derived_exact.c produces in mode p2.
# The completions of the 7-block (11,5,2) coverings E0, E1 that are isomorphic to a given covering D must
# number  (sum of |Aut(E(p))| over the points p in exactly 7 blocks of D) / |Aut(D)|,  where E(p) is the
# class of the blocks of D through p. The script sorts the completions into classes (isoclass.py), counts
# automorphisms by exhaustive search and compares the two numbers for every class.
# Usage: python3 count_check.py <file with E0 and E1> <output of "derived_exact p2 <that file> 8">
# Run in this attempt: python3 count_check.py coverings_11_5_2.txt p2_8.txt
#   -> automorphisms of E0, E1: [16, 96]; 68 classes, 7060 completions, 0 mismatches (2 minutes).
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import isoclass
ref12, iso12 = isoclass.make(12)
ref11, iso11 = isoclass.make(11)
E = isoclass.load(sys.argv[1])
Epc = [ref11(e)[0] for e in E]
autE = [iso11(E[i], Epc[i], E[i], Epc[i], count=True, limit=10**9) for i in range(len(E))]
print("automorphisms of E0, E1:", autE)
A = isoclass.load(sys.argv[2])
bykey, cls, und = isoclass.classify(12, A)
bad = 0; tot = 0
for c in cls:
    D = c[1]; pc = c[2]
    aut = iso12(D, pc, D, pc, count=True, limit=10**9)
    s = 0; types = []
    for p in range(12):
        if sum(b >> p & 1 for b in D) != 7: continue
        others = [q for q in range(12) if q != p]
        der = sorted(sum(1 << i for i, q in enumerate(others) if b >> q & 1) for b in D if b >> p & 1)
        dpc = ref11(der)[0]
        j = [i for i in range(len(E)) if iso11(E[i], Epc[i], der, dpc)]
        assert len(j) == 1
        types.append(j[0]); s += autE[j[0]]
    tot += c[0]
    if s != c[0] * aut: bad += 1
    print("class size", c[0], "| automorphisms", aut, "| classes of the 7-block points", "".join(map(str, types)),
          "| expected", s / aut, "OK" if s == c[0] * aut else "MISMATCH")
print("classes", len(cls), "| completions", tot, "| mismatches", bad, "| isomorphism tests left undecided", und)
