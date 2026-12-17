# Runs symsa (built from symsa.c, expected next to this script) over every cycle type of order 2, 3 and 5
# and every split of b blocks into full orbits and fixed blocks.
# Usage: sym_driver.py <b> <seconds per run> <parallel runs> <output directory> [first seed]
# Run in this attempt: sym_driver.py 29 15 4 sym29   (119 runs; the results are in the header of symsa.c)
import sys, os, subprocess, itertools, time
b=int(sys.argv[1]); secs=sys.argv[2]; par=int(sys.argv[3]); out=sys.argv[4]; seed0=int(sys.argv[5]) if len(sys.argv)>5 else 1
os.makedirs(out, exist_ok=True)
def cyc(p,n):
    return "/".join(",".join(str(p*i+j+1) for j in range(p)) for i in range(n))
from math import comb
def nfix(p,n):
    f=13-p*n
    return sum(comb(n,a)*comb(f,7-p*a) for a in range(n+1) if 0<=7-p*a<=f)
configs=[]
for p,ns in ((5,(2,1)),(3,(4,3,2,1)),(2,(6,5,4,3,2,1))):
    for n in ns:
        nf=nfix(p,n)
        for nc in range(b%p, b+1, p):
            if nc>nf: break
            configs.append((p,n,(b-nc)//p,nc))
print(len(configs),"configs",flush=True)
running=[]; res=open(os.path.join(out,"summary.txt"),"a")
def reap(block):
    global running
    while True:
        for pr,tag,lf in list(running):
            if pr.poll() is not None:
                running.remove((pr,tag,lf)); lf.close()
                last=open(os.path.join(out,tag+".log")).read().strip().split("\n")[-1]
                res.write(last+"\n"); res.flush(); print(last[:230],flush=True)
        if not block or len(running)<par: return
        time.sleep(0.5)
for i,(p,n,na,nc) in enumerate(configs):
    reap(True)
    tag=f"p{p}_n{n}_na{na}_nc{nc}"
    lf=open(os.path.join(out,tag+".log"),"w"); jf=open(os.path.join(out,tag+".json"),"w")
    T=str(0.5*p)
    pr=subprocess.Popen([os.path.join(os.path.dirname(os.path.abspath(__file__)),"symsa"),cyc(p,n),str(b),str(na),secs,str(seed0+i),T,T,"50000"],stdout=jf,stderr=lf)
    running.append((pr,tag,lf))
while running:
    reap(False); time.sleep(0.5)
print("done",flush=True)
