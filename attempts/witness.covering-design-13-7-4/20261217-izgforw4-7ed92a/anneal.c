// Simulated annealing for (13,7,4) covering designs with a fixed number of blocks b.
// State: b blocks (7-subsets of the 13 points, kept as bitmasks). Cost: the number of 4-subsets
// that lie in no block. Move: in a random block, replace one point by a point outside it, and
// accept by the Metropolis rule. One cycle cools geometrically from Thot to Tcold over <moves>
// moves; then the run restarts from random blocks.
//
// Build: gcc -O2 -o anneal anneal.c -lm
// Usage: anneal <b> <seconds> <seed> <Thot> <Tcold> <moves per cycle> [count]
//   prints {"blocks": ...} and exits 0 when the cost reaches 0; exits 1 when the time is up.
//   With "count" it does not stop at a covering: it restarts and reports how many cycles found one.
//   Progress and the final summary go to stderr.
//
// Runs in this attempt (one run per CPU core):
//   anneal 30 60 1 0.5 0.5 50000          -> witness.json (in under a second)
//   anneal 30 15 207 0.5 0.5 50000 count  -> 147 coverings in 1,581 cycles: 30 blocks is easy
//   anneal 29 420 301 0.5 0.5 50000       -> no covering; 38,924 cycles, best 3 uncovered (3,415 cycles)
//   anneal 29 420 302 0.5 0.5 200000      -> no covering; 10,056 cycles, best 3 uncovered (1,382 cycles)
//   anneal 29 420 303 0.4 0.4 100000      -> no covering; 19,913 cycles, best 3 uncovered (2,115 cycles)
//   anneal 29 420 304 1.0 0.3 1000000     -> no covering; 1,939 cycles, best 3 uncovered (213 cycles)
// Second round, 25 minutes each:
//   anneal 29 1500 401 0.5 0.5 50000      -> no covering; 124,236 cycles, best 3 uncovered (11,264 cycles)
//   anneal 29 1500 402 0.45 0.45 30000    -> no covering; 207,164 cycles, best 3 uncovered (7,321 cycles)
// Third round, 30 minutes each:
//   anneal 29 1800 501 0.5 0.5 50000      -> no covering; 158,734 cycles, best 3 uncovered (14,349 cycles)
//   anneal 29 1800 502 0.5 0.5 40000      -> no covering; 197,814 cycles, best 3 uncovered (14,256 cycles)
// The eight 29-block runs made 3.6e10 moves in 758,780 cycles. 54,315 cycles ended with exactly 3
// uncovered 4-subsets and none with fewer.
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <math.h>
#include <time.h>
#define V 13
#define K 7
static int idx[1<<V]; static int cnt[715];
static uint64_t s;
static inline uint64_t rnd(void){ s^=s<<13; s^=s>>7; s^=s<<17; return s; }
int main(int argc,char**argv){
  if(argc<7){ fprintf(stderr,"usage: anneal <b> <seconds> <seed> <Thot> <Tcold> <moves per cycle> [count]\n"); return 2; }
  int b=atoi(argv[1]); double secs=atof(argv[2]); s=strtoull(argv[3],0,10)*2654435761ULL+88172645463325252ULL;
  double Th=atof(argv[4]), Tc=atof(argv[5]); long long lim=atoll(argv[6]); int count=argc>7;
  if(b<1||b>64){ fprintf(stderr,"b must be 1..64\n"); return 2; }
  int n=0; for(int m=0;m<(1<<V);m++) if(__builtin_popcount(m)==4) idx[m]=n++;
  int blk[64]; int best=1<<30; time_t st=time(0);
  long long it=0, cycles=0, found=0, hist[8]={0}; int cost, cbest=1<<30;
  restart:
  if(cycles>0){ hist[cbest>7?7:cbest]++; }
  cycles++; cbest=1<<30;
  for(int i=0;i<715;i++) cnt[i]=0;
  for(int i=0;i<b;i++){ int m=0; while(__builtin_popcount(m)<K) m|=1<<(rnd()%V); blk[i]=m; }
  for(int i=0;i<b;i++){ int m=blk[i]; for(int q=m;q;q=(q-1)&m) if(__builtin_popcount(q)==4) cnt[idx[q]]++; }
  cost=0; for(int i=0;i<715;i++) if(!cnt[i]) cost++;
  double T=Th; long long k=0;
  for(;;k++,it++){
    if((it&0xfffff)==0 && difftime(time(0),st)>secs) break;
    if(k>=lim) goto restart;
    if((k&0xfff)==0) T=Th*pow(Tc/Th,(double)k/lim);
    int i=rnd()%b, m=blk[i]; int p,q;
    do p=rnd()%V; while(!(m>>p&1)); do q=rnd()%V; while(m>>q&1);
    int rest=m&~(1<<p); int d=0;
    // the 20 triples inside the block without p: with p they are the 4-subsets the block stops covering, with q the ones it starts covering
    int tr[20],nt=0; for(int x=rest;x;x=(x-1)&rest) if(__builtin_popcount(x)==3) tr[nt++]=x;
    for(int j=0;j<20;j++){ if(cnt[idx[tr[j]|1<<p]]==1) d++; if(cnt[idx[tr[j]|1<<q]]==0) d--; }
    if(d<=0 || (double)(rnd()>>11)*(1.0/9007199254740992.0) < exp(-d/T)){
      for(int j=0;j<20;j++){ cnt[idx[tr[j]|1<<p]]--; cnt[idx[tr[j]|1<<q]]++; }
      blk[i]=rest|1<<q; cost+=d;
      if(cost<cbest) cbest=cost;
      if(cost<best){ best=cost; fprintf(stderr,"seed %s best %d move %lld cycle %lld\n",argv[3],best,it,cycles); }
      if(cost==0){
        if(count){ found++; goto restart; }
        printf("{\"blocks\":["); for(int a=0;a<b;a++){ printf("%s[",a?",":""); int f=1; for(int x=0;x<V;x++) if(blk[a]>>x&1){ printf("%s%d",f?"":",",x+1); f=0;} printf("]"); } printf("]}\n"); return 0; }
    }
  }
  fprintf(stderr,"seed %s done: b %d Thot %s Tcold %s cycle %s: best %d, moves %lld, cycles %lld, coverings found %lld, cycles by best cost 0..6,7+:",argv[3],b,argv[4],argv[5],argv[6],best,it,cycles,found);
  for(int i=0;i<8;i++) fprintf(stderr," %lld",hist[i]);
  fprintf(stderr,"\n"); return 1;
}
