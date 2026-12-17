# Test of derived_exact.c on known coverings: it must find them again.
# For every covering in the file (one per line, block bitmasks on 13 points, bit i = point i+1), every point
# x in exactly 15 blocks and every other such point y, the script writes the 15 blocks through x (without
# x, the other 12 points renumbered 1..12 in increasing order, x becoming point 13), runs
#     derived_exact p3 <those 15 blocks> <b> 0 1 1 <y> printall
# and checks whether the covering itself, renumbered the same way, is among the coverings printed.
# One output line per run: <covering number> <x> <y> <common blocks of x and y> | printed .. original among
# them 0 or 1 | the result line of derived_exact.
# Usage: python3 validate_known.py <file of coverings> <b> <worker> <workers>   (run number i goes to worker i mod workers)
# Run in this attempt: see the end of derived_exact.c.
import sys, os, subprocess, tempfile
here = os.path.dirname(os.path.abspath(__file__))
fn, b, worker, workers = sys.argv[1], sys.argv[2], int(sys.argv[3]), int(sys.argv[4])
i = 0
for ci, line in enumerate(open(fn)):
    bl = [int(t) for t in line.split()]
    if len(bl) != int(b): continue
    deg = [sum(m >> p & 1 for m in bl) for p in range(13)]
    p15 = [p for p in range(13) if deg[p] == 15]
    for x in p15:
        others = [p for p in range(13) if p != x]
        new = {p: j for j, p in enumerate(others)}; new[x] = 12
        full = sorted(sum(1 << new[p] for p in range(13) if m >> p & 1) for m in bl)
        D = sorted(m & 0xfff for m in full if m >> 12 & 1)
        for y in p15:
            if y == x: continue
            i += 1
            if (i - 1) % workers != worker: continue
            d = sum(1 for m in bl if m >> x & 1 and m >> y & 1)
            with tempfile.NamedTemporaryFile("w", suffix=".txt", delete=False) as f:
                f.write(" ".join(map(str, D)) + "\n"); name = f.name
            out = subprocess.run([os.path.join(here, "derived_exact"), "p3", name, b, "0", "1", "1", str(new[y] + 1), "printall"],
                                 capture_output=True, text=True).stdout.splitlines()
            os.unlink(name)
            cov = [sorted(int(t) for t in l.split(":")[1].split()) for l in out if l.startswith("COVERING")]
            res = [l for l in out if l.startswith("D ")]
            print("%d %d %d %d | printed %d original among them %d | %s" % (ci, x + 1, y + 1, d, len(cov), sum(c == full for c in cov), res[0] if res else "no result line"))
            sys.stdout.flush()
