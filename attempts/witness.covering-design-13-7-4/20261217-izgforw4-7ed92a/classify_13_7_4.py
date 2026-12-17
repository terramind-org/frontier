# Sort (13,7,4) designs into isomorphism classes and write up to R designs per class, largest class first.
# Designs are first grouped by an isomorphism invariant (colour refinement on points and blocks, starting
# from triple, pair and block-intersection counts); inside a group, a design joins a class when the script
# finds an explicit isomorphism (a point bijection that maps blocks onto blocks) to the first design of
# that class, and starts a new class when the exhaustive search for one fails.
# Input and output: one design per line, as block bitmasks (bit x = point x+1).
# Usage: python3 classify_13_7_4.py <file> <R> <output file>
# Runs in this attempt: see the header of exchange.c.
import sys, collections, itertools
V=13
TR=list(itertools.combinations(range(V),3)); TM=[sum(1<<x for x in T) for T in TR]
def load(fn):
    out=[]
    for line in open(fn):
        try: bl=sorted(set(int(t) for t in line.split()))
        except ValueError: continue
        if len(bl)>=20 and all(0<b<(1<<V) and bin(b).count('1')==7 for b in bl): out.append(bl)
    return out
def refine(blocks):
    n=len(blocks)
    td=[sum(1 for B in blocks if B&m==m) for m in TM]
    pc=[tuple(sorted(td[i] for i,T in enumerate(TR) if x in T)) for x in range(V)]
    bc=[tuple(sorted(bin(A&B).count('1') for B in blocks)) for A in blocks]
    pd=[[sum(1 for B in blocks if (B>>x&1) and (B>>y&1)) for y in range(V)] for x in range(V)]
    bi=[[bin(blocks[i]&blocks[j]).count('1') for j in range(n)] for i in range(n)]
    for _ in range(4):
        pc2=[hash((pc[x],tuple(sorted(bc[i] for i in range(n) if blocks[i]>>x&1)),tuple(sorted((pc[y],pd[x][y]) for y in range(V) if y!=x)))) for x in range(V)]
        bc2=[hash((bc[i],tuple(sorted(pc[x] for x in range(V) if blocks[i]>>x&1)),tuple(sorted((bc[j],bi[i][j]) for j in range(n) if j!=i)))) for i in range(n)]
        pc,bc=pc2,bc2
    return pc,bc
def inv2(blocks):
    pc,bc=refine(blocks)
    return (len(blocks),tuple(sorted(pc)),tuple(sorted(bc)))

def iso(A, pcA, B, pcB):
    """Search for a bijection of the points that keeps the point colours and maps the blocks of B onto the
    blocks of A. Returns True, False, or None when the search was stopped after 20,000,000 steps."""
    setA = set(A); byc = {}
    for x in range(V): byc.setdefault(pcA[x], []).append(x)
    order = sorted(range(V), key=lambda y: len(byc.get(pcB[y], ())))
    pdA = [[sum(1 for b in A if (b >> x & 1) and (b >> y & 1)) for y in range(V)] for x in range(V)]
    pdB = [[sum(1 for b in B if (b >> x & 1) and (b >> y & 1)) for y in range(V)] for x in range(V)]
    s = [-1] * V; used = [False] * V; steps = [0]
    def rec(i):
        steps[0] += 1
        if steps[0] > 20000000: raise OverflowError
        if i == V:
            return set(sum(1 << s[y] for y in range(V) if b >> y & 1) for b in B) == setA
        y = order[i]
        for x in byc.get(pcB[y], ()):
            if not used[x] and all(pdA[x][s[z]] == pdB[y][z] for z in order[:i]):
                s[y] = x; used[x] = True
                if rec(i + 1): return True
                used[x] = False
        return False
    try: return rec(0)
    except OverflowError: return None
if __name__=="__main__":
    R=int(sys.argv[2]); out=sys.argv[3]
    A=load(sys.argv[1])
    bykey=collections.defaultdict(list); cls=[]; undecided=0     # cls: [count, first member, its point colours, members kept]
    for bl in A:
        pc,bc=refine(bl); k=(len(bl),tuple(sorted(pc)),tuple(sorted(bc)))
        hit=None
        for ci in bykey[k]:
            r=iso(cls[ci][1],cls[ci][2],bl,pc)
            if r: hit=ci; break
            if r is None: undecided+=1
        if hit is None: bykey[k].append(len(cls)); cls.append([1,bl,pc,[bl]])
        else:
            cls[hit][0]+=1
            if len(cls[hit][3])<R: cls[hit][3].append(bl)
    order=sorted(range(len(cls)),key=lambda i:(-cls[i][0],i))
    print("samples",len(A),"| classes of the invariant",len(bykey),"| isomorphism classes",len(cls),"| isomorphism tests left undecided",undecided)
    print("class sizes",[cls[i][0] for i in order])
    with open(out,'w') as f:
        for i in order:
            for bl in cls[i][3]: f.write(" ".join(map(str,bl))+"\n")
