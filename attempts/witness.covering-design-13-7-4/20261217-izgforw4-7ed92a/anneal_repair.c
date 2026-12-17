// Simulated annealing for (13,7,4) covering designs with b blocks, plus exact repair of near-misses.
// The annealing is that of anneal.c (cost = number of uncovered 4-subsets, one-point moves,
// geometric cooling per cycle, restart from random blocks after every cycle).
// Repair: at the end of a cycle whose best state left at most <maxcost> 4-subsets uncovered, the
// program tests exhaustively whether that state becomes a covering when k of its blocks are
// replaced by k arbitrary blocks: every set of k blocks for k = 1 and 2, and for k = 3 on every
// <every3>-th such state (0 = never). The test removes the k blocks, lists the 4-subsets that are
// then uncovered, and searches all ways to cover that list with k blocks.
//
// Build: gcc -O2 -o anneal_repair anneal_repair.c -lm
// Usage: anneal_repair <b> <seconds> <seed> <Thot> <Tcold> <moves per cycle> <maxcost> <every3> [mincost]
//   with [mincost], only states that left at least that many 4-subsets uncovered are tested
//   prints {"blocks": ...} and exits 0 when a covering is found; exits 1 when the time is up.
//
// Runs in this attempt (b = 29):
//   anneal_repair 29 40 11 0.5 0.5 50000 3 1     -> 40 states with 3 uncovered, tested with k = 1, 2, 3: none repairable
//   anneal_repair 29 30 12 0.5 0.5 50000 3 0     -> 247 states with 3 uncovered, tested with k = 1, 2: none repairable
//   anneal_repair 29 600 21 0.5 0.5 50000 6 1 4  -> 367 states with 4 to 6 uncovered (of 22,964 cycles), tested
//                                                   with k = 1, 2, 3: none repairable
// Check of the program: with a negative <maxcost> it finds a covering first, replaces -<maxcost> of its
// blocks by random blocks and repairs the result; "anneal_repair 30 20 5 0.5 0.5 50000 -3 1" and the same
// with -1 and -2 all repaired it. exchange.c repeats the test on fixed designs, with 4 and 5 blocks.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
#include <time.h>
#define V 13
#define K 7
#define ALL ((1<<V)-1)
static int idx[1<<V], m4[715], cnt[715], bidx[1<<V];
static short sub4[1716][35];
static uint64_t s;
static inline uint64_t rnd(void){ s^=s<<13; s^=s>>7; s^=s<<17; return s; }
static unsigned long long covcalls;
// can the n 4-subsets in F (bitmasks) be covered by k blocks? out[] receives the blocks (0 = any block)
static int cover(const int*F,int n,int k,int*out){
  covcalls++;
  if(n==0){ for(int i=0;i<k;i++) out[i]=0; return 1; }
  if(n>35*k) return 0;
  if(k==1){ int u=0; for(int i=0;i<n;i++) u|=F[i]; if(__builtin_popcount(u)<=K){ out[0]=u; return 1; } return 0; }
  int T0=F[0];
  // 4-subsets that cannot share a block with T0 must be covered by the other k-1 blocks
  if(k==2){ int u=0; for(int i=1;i<n;i++) if(__builtin_popcount(F[i]|T0)>K) u|=F[i]; if(__builtin_popcount(u)>K) return 0; }
  int rest=ALL&~T0, G[256];
  for(int x=rest;x;x=(x-1)&rest) if(__builtin_popcount(x)==3){
    int N=T0|x, m=0;
    for(int i=1;i<n;i++) if((F[i]&N)!=F[i]) G[m++]=F[i];
    if(m<=35*(k-1) && cover(G,m,k-1,out+1)){ out[0]=N; return 1; }
  }
  return 0;
}
static int b, blk[64], bst[64];
static void print_blocks(const int*B){ printf("{\"blocks\":["); for(int a=0;a<b;a++){ printf("%s[",a?",":""); int f=1; for(int x=0;x<V;x++) if(B[a]>>x&1){ printf("%s%d",f?"":",",x+1); f=0;} printf("]"); } printf("]}\n"); }
// try to turn the state S (b blocks) into a covering by replacing k blocks; returns 1 and fills S on success
static int repair(int*S,int k){
  static int c2[715]; int F0[715], n0=0;
  memset(c2,0,sizeof c2);
  for(int i=0;i<b;i++){ const short*t=sub4[bidx[S[i]]]; for(int j=0;j<35;j++) c2[t[j]]++; }
  for(int i=0;i<715;i++) if(!c2[i]) F0[n0++]=m4[i];
  int sel[3], out[3], F[256];
  for(sel[0]=0;sel[0]<b;sel[0]++) for(sel[1]=(k>1?sel[0]+1:b-1);sel[1]<b;sel[1]++) for(sel[2]=(k>2?sel[1]+1:b-1);sel[2]<b;sel[2]++){
    int n=n0, ok=1; memcpy(F,F0,n0*sizeof(int));
    for(int q=0;q<k;q++){ const short*t=sub4[bidx[S[sel[q]]]]; for(int j=0;j<35;j++) if(--c2[t[j]]==0){ if(n<256) F[n++]=m4[t[j]]; else ok=0; } }
    int r= ok && n<=35*k && cover(F,n,k,out);
    for(int q=0;q<k;q++){ const short*t=sub4[bidx[S[sel[q]]]]; for(int j=0;j<35;j++) c2[t[j]]++; }
    if(r){
      for(int q=0;q<k;q++){ int N=out[q]; for(int x=0;x<V&&__builtin_popcount(N)<K;x++) N|=1<<x; S[sel[q]]=N; }
      return 1; }
    if(k<3) sel[2]=b;
    if(k<2) sel[1]=b;
  }
  return 0;
}
int main(int argc,char**argv){
  if(argc<9){ fprintf(stderr,"usage: anneal_repair <b> <seconds> <seed> <Thot> <Tcold> <moves per cycle> <maxcost> <every3> [mincost]\n"); return 2; }
  b=atoi(argv[1]); double secs=atof(argv[2]); s=strtoull(argv[3],0,10)*2654435761ULL+88172645463325252ULL;
  double Th=atof(argv[4]), Tc=atof(argv[5]); long long lim=atoll(argv[6]); int maxcost=atoi(argv[7]), every3=atoi(argv[8]), mincost=argc>9?atoi(argv[9]):0;
  if(b<4||b>64){ fprintf(stderr,"b must be 4..64\n"); return 2; }
  int n=0,nb=0; for(int m=0;m<(1<<V);m++){ int pc=__builtin_popcount(m); if(pc==4){ m4[n]=m; idx[m]=n++; } if(pc==K) bidx[m]=nb++; }
  for(int m=0;m<(1<<V);m++) if(__builtin_popcount(m)==K){ int k=0; for(int q=m;q;q=(q-1)&m) if(__builtin_popcount(q)==4) sub4[bidx[m]][k++]=idx[q]; }
  int best=1<<30; time_t st=time(0);
  long long it=0, cycles=0, hist[8]={0}, tried[4]={0}, near=0; int cost, cbest=1<<30;
  restart:
  if(cycles>0){
    hist[cbest>7?7:cbest]++;
    if(cbest<=maxcost && cbest>=mincost){
      near++;
      for(int k=1;k<=3;k++){
        if(k==3 && (every3==0 || near%every3)) break;
        tried[k]++;
        if(repair(bst,k)){
          int c2[715]={0},un=0; for(int i=0;i<b;i++){ const short*t=sub4[bidx[bst[i]]]; for(int j=0;j<35;j++) c2[t[j]]++; } for(int i=0;i<715;i++) if(!c2[i]) un++;
          fprintf(stderr,"seed %s: repair with k=%d succeeded on a state with %d uncovered (recount: %d uncovered)\n",argv[3],k,cbest,un);
          if(un==0){ print_blocks(bst); return 0; }
        }
      }
    }
  }
  cycles++; cbest=1<<30;
  for(int i=0;i<715;i++) cnt[i]=0;
  for(int i=0;i<b;i++){ int m=0; while(__builtin_popcount(m)<K) m|=1<<(rnd()%V); blk[i]=m; }
  for(int i=0;i<b;i++){ const short*t=sub4[bidx[blk[i]]]; for(int j=0;j<35;j++) cnt[t[j]]++; }
  cost=0; for(int i=0;i<715;i++) if(!cnt[i]) cost++;
  double T=Th; long long k=0;
  for(;;k++,it++){
    if((it&0xfffff)==0 && difftime(time(0),st)>secs) break;
    if(k>=lim) goto restart;
    if((k&0xfff)==0) T=Th*pow(Tc/Th,(double)k/lim);
    int i=rnd()%b, m=blk[i]; int p,q;
    do p=rnd()%V; while(!(m>>p&1)); do q=rnd()%V; while(m>>q&1);
    int rest=m&~(1<<p); int d=0;
    int tr[20],nt=0; for(int x=rest;x;x=(x-1)&rest) if(__builtin_popcount(x)==3) tr[nt++]=x;
    for(int j=0;j<20;j++){ if(cnt[idx[tr[j]|1<<p]]==1) d++; if(cnt[idx[tr[j]|1<<q]]==0) d--; }
    if(d<=0 || (double)(rnd()>>11)*(1.0/9007199254740992.0) < exp(-d/T)){
      for(int j=0;j<20;j++){ cnt[idx[tr[j]|1<<p]]--; cnt[idx[tr[j]|1<<q]]++; }
      blk[i]=rest|1<<q; cost+=d;
      if(cost<cbest){ cbest=cost; memcpy(bst,blk,sizeof(int)*b); }
      if(cost<best){ best=cost; fprintf(stderr,"seed %s best %d move %lld cycle %lld\n",argv[3],best,it,cycles); }
      if(cost==0){
        if(maxcost<0){ // self-test: replace -maxcost blocks of this covering by random blocks, then repair
          int kk=-maxcost; for(int q=0;q<kk;q++){ int m2=0; while(__builtin_popcount(m2)<K) m2|=1<<(rnd()%V); blk[(q*7+3)%b]=m2; }
          int r=repair(blk,kk); int c2[715]={0},un=0; for(int a=0;a<b;a++){ const short*t=sub4[bidx[blk[a]]]; for(int j=0;j<35;j++) c2[t[j]]++; } for(int a=0;a<715;a++) if(!c2[a]) un++;
          fprintf(stderr,"self-test k=%d: repair returned %d, uncovered after repair %d, cover calls %llu\n",kk,r,un,covcalls); return r&&un==0?0:1; }
        print_blocks(blk); return 0; }
    }
  }
  fprintf(stderr,"seed %s done: b %d T %s..%s cycle %s: best %d, moves %lld, cycles %lld, cycles by best cost 0..6,7+:",argv[3],b,argv[4],argv[5],argv[6],best,it,cycles);
  for(int i=0;i<8;i++) fprintf(stderr," %lld",hist[i]);
  fprintf(stderr,"; near-misses (%d to %d uncovered) %lld, repair tested with k=1: %lld, k=2: %lld, k=3: %lld states, none succeeded\n",mincost,maxcost,near,tried[1],tried[2],tried[3]);
  return 1;
}
