// Simulated annealing for (v,k,t) covering designs with b blocks (v <= 16) that collects many solutions.
// Same moves and cost as anneal.c, at one fixed temperature T, with a restart from random blocks after
// every <moves per cycle> moves and after every solution.
//
// Build: gcc -O2 -o anneal_gen anneal_gen.c -lm
// Usage: anneal_gen <v> <k> <t> <b> <seconds> <seed> <T> <moves per cycle> <max solutions> [threshold]
//   Prints one design per line as space-separated block bitmasks (bit x = point x+1). A design is printed
//   when at most <threshold> t-subsets are uncovered (default 0: coverings only). The designs come in a
//   fixed order for a given seed; the time limit only decides how many are printed.
//
// Runs in this attempt:
//   anneal_gen 12 6 3 15 600 1 0.5 50000 30000     -> 30,000 coverings in 30,000 cycles
//   anneal_gen 12 6 3 14 20 2 0.5 50000 1          -> none in 2,937 cycles
//   anneal_gen 13 7 4 30 420 777 0.5 50000 3000 0  -> 2,911 coverings in 33,830 cycles when the time was up
//   anneal_gen 13 7 4 29 600 5 0.5 50000 300 3     -> 300 states with exactly 3 uncovered 4-subsets
//   anneal_gen 11 5 2 7 20 11 0.5 20000 3000 0     -> 3,000 coverings in 1 s; they fall into the 2 classes of
//                                                     coverings_11_5_2.txt, 2,745 and 255 of them (isoclass.py)
// Two earlier runs whose seeds were not recorded gave the 30,000 (12,6,3) coverings behind
// coverings_12_6_3.txt and the 126 near-misses behind near_misses_29.txt. The runs above gave the same 68
// and the same 8 isomorphism classes (classify_12_6_3.py, classify_13_7_4.py).
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#include <time.h>
static int idx[1<<16]; static int *cnt;
static uint64_t s;
static inline uint64_t rnd(void){ s^=s<<13; s^=s>>7; s^=s<<17; return s; }
int main(int argc,char**argv){
  int V=atoi(argv[1]),K=atoi(argv[2]),TT=atoi(argv[3]),b=atoi(argv[4]); double secs=atof(argv[5]); s=strtoull(argv[6],0,10)*2654435761ULL+88172645463325252ULL;
  double T=atof(argv[7]); long long lim=atoll(argv[8]); int maxsol=atoi(argv[9]); int thr=argc>10?atoi(argv[10]):0;
  int n=0; for(int m=0;m<(1<<V);m++) if(__builtin_popcount(m)==TT) idx[m]=n++;
  cnt=calloc(n,sizeof(int)); int blk[64]; time_t st=time(0); long long it=0,cycles=0; int found=0,cost;
  restart:
  cycles++; memset(cnt,0,n*sizeof(int));
  for(int i=0;i<b;i++){ int m=0; while(__builtin_popcount(m)<K) m|=1<<(rnd()%V); blk[i]=m; }
  for(int i=0;i<b;i++){ int m=blk[i]; for(int q=m;q;q=(q-1)&m) if(__builtin_popcount(q)==TT) cnt[idx[q]]++; }
  cost=0; for(int i=0;i<n;i++) if(!cnt[i]) cost++;
  for(long long k=0;;k++,it++){
    if((it&0xfffff)==0 && difftime(time(0),st)>secs) break;
    if(k>=lim) goto restart;
    int i=rnd()%b, m=blk[i]; int p,q;
    do p=rnd()%V; while(!(m>>p&1)); do q=rnd()%V; while(m>>q&1);
    int rest=m&~(1<<p); int d=0;
    for(int x=rest;x;x=(x-1)&rest) if(__builtin_popcount(x)==TT-1){ if(cnt[idx[x|1<<p]]==1) d++; if(cnt[idx[x|1<<q]]==0) d--; }
    if(d<=0 || (double)(rnd()>>11)*(1.0/9007199254740992.0) < exp(-d/T)){
      for(int x=rest;x;x=(x-1)&rest) if(__builtin_popcount(x)==TT-1){ cnt[idx[x|1<<p]]--; cnt[idx[x|1<<q]]++; }
      blk[i]=rest|1<<q; cost+=d;
      if(cost<=thr){ for(int a=0;a<b;a++) printf("%d%c",blk[a],a==b-1?'\n':' '); if(++found>=maxsol) break; goto restart; }
    }
  }
  fprintf(stderr,"(%d,%d,%d) b=%d: %d solutions, %lld cycles, %lld moves\n",V,K,TT,b,found,cycles,it); return 0;
}
