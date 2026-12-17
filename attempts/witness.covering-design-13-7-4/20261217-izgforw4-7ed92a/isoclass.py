# Sort designs (one per line, block bitmasks, bit i = point i+1) into isomorphism classes.
# Same method as classify_12_6_3.py, for any number of points V: designs are grouped by an isomorphism
# invariant (colour refinement), and inside a group a design joins a class when an explicit isomorphism to
# the first design of that class is found; it starts a new class when the exhaustive search for one fails.
# Usage: python3 isoclass.py <V> <file> <R> <output file> [reference file]
#   writes up to R designs per class (largest class first) and prints the class sizes. With a reference
#   file, also reports which classes of the input contain a design of the reference file and whether every
#   reference design falls into a class of the input.
import sys, collections, itertools

def make(V):
    TR = list(itertools.combinations(range(V), 3)); TM = [sum(1 << x for x in T) for T in TR]
    def refine(blocks):
        n = len(blocks)
        td = [sum(1 for B in blocks if B & m == m) for m in TM]
        pc = [tuple(sorted(td[i] for i, T in enumerate(TR) if x in T)) for x in range(V)]
        bc = [tuple(sorted(bin(A & B).count('1') for B in blocks)) for A in blocks]
        pd = [[sum(1 for B in blocks if (B >> x & 1) and (B >> y & 1)) for y in range(V)] for x in range(V)]
        bi = [[bin(blocks[i] & blocks[j]).count('1') for j in range(n)] for i in range(n)]
        for _ in range(4):
            pc2 = [hash((pc[x], tuple(sorted(bc[i] for i in range(n) if blocks[i] >> x & 1)),
                         tuple(sorted((pc[y], pd[x][y]) for y in range(V) if y != x)))) for x in range(V)]
            bc2 = [hash((bc[i], tuple(sorted(pc[x] for x in range(V) if blocks[i] >> x & 1)),
                         tuple(sorted((bc[j], bi[i][j]) for j in range(n) if j != i)))) for i in range(n)]
            pc, bc = pc2, bc2
        return pc, bc
    def iso(A, pcA, B, pcB, count=False, limit=20000000):
        """Bijections of the points that keep the point colours and map the blocks of B onto those of A.
        Returns True/False (None when stopped after `limit` steps), or their number when count is set."""
        setA = set(A); byc = {}
        for x in range(V): byc.setdefault(pcA[x], []).append(x)
        order = sorted(range(V), key=lambda y: len(byc.get(pcB[y], ())))
        pdA = [[sum(1 for b in A if (b >> x & 1) and (b >> y & 1)) for y in range(V)] for x in range(V)]
        pdB = [[sum(1 for b in B if (b >> x & 1) and (b >> y & 1)) for y in range(V)] for x in range(V)]
        s = [-1] * V; used = [False] * V; steps = [0]; found = [0]
        def rec(i):
            steps[0] += 1
            if steps[0] > limit: raise OverflowError
            if i == V:
                ok = set(sum(1 << s[y] for y in range(V) if b >> y & 1) for b in B) == setA
                if ok: found[0] += 1
                return ok and not count
            y = order[i]
            for x in byc.get(pcB[y], ()):
                if not used[x] and all(pdA[x][s[z]] == pdB[y][z] for z in order[:i]):
                    s[y] = x; used[x] = True
                    if rec(i + 1): return True
                    used[x] = False
            return False
        try: r = rec(0)
        except OverflowError: return None
        return found[0] if count else r
    return refine, iso

def load(fn):
    out = []
    for line in open(fn):
        bl = sorted(set(int(t) for t in line.split() if t.isdigit()))
        if bl: out.append(bl)
    return out

def classify(V, A):
    refine, iso = make(V)
    bykey = collections.defaultdict(list); cls = []; undecided = 0
    seen = {}
    for bl in A:
        t = tuple(bl)
        if t in seen: cls[seen[t]][0] += 1; continue
        pc, bc = refine(bl); k = (tuple(sorted(pc)), tuple(sorted(bc)))
        hit = None
        for ci in bykey[k]:
            r = iso(cls[ci][1], cls[ci][2], bl, pc)
            if r: hit = ci; break
            if r is None: undecided += 1
        if hit is None: bykey[k].append(len(cls)); cls.append([1, bl, pc, [bl]]); hit = len(cls) - 1
        else:
            cls[hit][0] += 1; cls[hit][3].append(bl)
        seen[t] = hit
    return bykey, cls, undecided

if __name__ == "__main__":
    V = int(sys.argv[1]); R = int(sys.argv[3]); out = sys.argv[4]
    A = load(sys.argv[2])
    bykey, cls, undecided = classify(V, A)
    order = sorted(range(len(cls)), key=lambda i: (-cls[i][0], i))
    print("designs", len(A), "| classes of the invariant", len(bykey), "| isomorphism classes", len(cls),
          "| isomorphism tests left undecided", undecided)
    print("class sizes", [cls[i][0] for i in order])
    with open(out, 'w') as f:
        for i in order:
            for bl in cls[i][3][:R]: f.write(" ".join(map(str, bl)) + "\n")
    if len(sys.argv) > 5:
        refine, iso = make(V)
        Bref = load(sys.argv[5]); hitc = set(); missing = 0; und = 0
        for bl in Bref:
            pc, bc = refine(bl); k = (tuple(sorted(pc)), tuple(sorted(bc))); hit = None
            for ci in bykey.get(k, ()):
                r = iso(cls[ci][1], cls[ci][2], bl, pc)
                if r: hit = ci; break
                if r is None: und += 1
            if hit is None: missing += 1
            else: hitc.add(hit)
        print("reference designs", len(Bref), "| not in any class of the input", missing,
              "| classes of the input that contain a reference design", len(hitc), "of", len(cls),
              "| undecided", und)
        print("classes without a reference design (position in the output, size):",
              [(p, cls[i][0]) for p, i in enumerate(order) if i not in hitc])
