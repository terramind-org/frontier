// Simulated annealing for (13,7,4) covering designs with exactly b blocks that are invariant
// under a permutation g of prime order p. Such a design is a union of orbits of <g> on 7-subsets:
// na orbits of size p and nc = b - p*na blocks fixed by g. Cost: number of uncovered 4-subsets.
// Moves: replace one size-p orbit by the orbit of a block that differs from one of its blocks in
// one point, or replace one fixed block by another fixed block chosen at random.
//
// Build: gcc -O2 -o symsa symsa.c -lm
// Usage: symsa "<cycles of g>" <b> <na> <seconds> <seed> <Thot> <Tcold> <moves per cycle>
//   cycles: points 1..13, "/" between cycles, e.g. "1,2,3/4,5,6" (unlisted points are fixed).
//   Prints {"blocks": ...} and exits 0 at cost 0; otherwise a summary on stderr and exit 1.
//
// Runs in this attempt:
//   Checks with more blocks, g = "1,2,3/4,5,6/7,8,9/10,11,12", seed 7, T = 1.5, 50,000 moves per cycle:
//   coverings found at b = 36, 33, 32 and 31, and at b = 30 both with na = 10 (ten full orbits, found after
//   40,261 moves) and with na = 9 (plus 3 fixed blocks). `bun frontier diagnose` accepted the b = 36 design.
//   b = 29: sym_driver.py ran every cycle type of order 2, 3 and 5 with every split into full orbits and
//   fixed blocks: 119 runs of 15 s, 4.19e9 moves in all, T = 0.5 p, 50,000 moves per cycle. None found a
//   covering. Fewest uncovered 4-subsets per cycle type:
//     order 2: one transposition 18, two 3, three 4, four 4, five 4, six 10
//     order 3: one 3-cycle 33, two 27, three 8, four 9
//     order 5: one 5-cycle 142, two 45
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
#include <time.h>
#define V 13
#define K 7
#define NB 1716
static int idx4[1<<V], bidx[1<<V], bmask[NB];
static short sub4[NB][35];
static int orb[NB], osize[NB], omem[NB][13], norb;
static int fulls[NB], nfull, fixes[NB], nfix;
static int cnt[715], cost;
static uint64_t s;
static inline uint64_t rnd(void){ s^=s<<13; s^=s>>7; s^=s<<17; return s; }
static int g[V];
static int img(int m){ int r=0; for(int i=0;i<V;i++) if(m>>i&1) r|=1<<g[i]; return r; }
static inline void add_orbit(int o){ for(int j=0;j<osize[o];j++){ const short*t=sub4[omem[o][j]]; for(int x=0;x<35;x++) if(cnt[t[x]]++==0) cost--; } }
static inline void rem_orbit(int o){ for(int j=0;j<osize[o];j++){ const short*t=sub4[omem[o][j]]; for(int x=0;x<35;x++) if(--cnt[t[x]]==0) cost++; } }
int main(int argc,char**argv){
  if(argc<9){ fprintf(stderr,"usage: symsa <cycles> <b> <na> <seconds> <seed> <Thot> <Tcold> <moves per cycle>\n"); return 2; }
  for(int i=0;i<V;i++) g[i]=i;
  { char*buf=strdup(argv[1]); char*sv1; for(char*cy=strtok_r(buf,"/",&sv1);cy;cy=strtok_r(0,"/",&sv1)){ int c[V],n=0; char*sv2; for(char*t=strtok_r(cy,",",&sv2);t;t=strtok_r(0,",",&sv2)) c[n++]=atoi(t)-1; for(int i=0;i<n;i++) g[c[i]]=c[(i+1)%n]; } free(buf); }
  int b=atoi(argv[2]), na=atoi(argv[3]); double secs=atof(argv[4]); s=strtoull(argv[5],0,10)*2654435761ULL+88172645463325252ULL;
  double Th=atof(argv[6]), Tc=atof(argv[7]); long long lim=atoll(argv[8]);
  int n4=0,nb=0; for(int m=0;m<(1<<V);m++){ int pc=__builtin_popcount(m); if(pc==4) idx4[m]=n4++; if(pc==K){ bidx[m]=nb; bmask[nb++]=m; } }
  for(int i=0;i<NB;i++){ int m=bmask[i],k=0; for(int q=m;q;q=(q-1)&m) if(__builtin_popcount(q)==4) sub4[i][k++]=idx4[q]; orb[i]=-1; }
  int p=1;
  for(int i=0;i<NB;i++) if(orb[i]<0){ int m=bmask[i],k=0; do{ orb[bidx[m]]=norb; omem[norb][k++]=bidx[m]; m=img(m); }while(m!=bmask[i]); osize[norb]=k; if(k>p) p=k; norb++; }
  for(int o=0;o<norb;o++){ if(osize[o]==p) fulls[nfull++]=o; else if(osize[o]==1) fixes[nfix++]=o; else { fprintf(stderr,"g must have prime order\n"); return 2; } }
  int nc=b-p*na;
  if(na<0||nc<0||na>60||nc>60||(nc>0&&nfix==0)){ fprintf(stderr,"bad split: p=%d na=%d nc=%d nfix=%d\n",p,na,nc,nfix); return 2; }
  int cf[64], cx[64]; int best=1<<30, cbest=1<<30; time_t st=time(0);
  long long it=0, cycles=0, hist[12]={0};
  restart:
  if(cycles>0) hist[cbest>11?11:cbest]++;
  cycles++; cbest=1<<30;
  memset(cnt,0,sizeof cnt); cost=715;
  for(int i=0;i<na;i++){ cf[i]=fulls[rnd()%nfull]; add_orbit(cf[i]); }
  for(int i=0;i<nc;i++){ cx[i]=fixes[rnd()%nfix]; add_orbit(cx[i]); }
  double T=Th; long long k=0;
  for(;;k++,it++){
    if((it&0x3ffff)==0 && difftime(time(0),st)>secs) break;
    if(k>=lim) goto restart;
    if((k&0xfff)==0) T=Th*pow(Tc/Th,(double)k/lim);
    int slot=rnd()%(na+nc), o, o2;
    if(slot<na){
      o=cf[slot]; int m=bmask[omem[o][rnd()%p]], po, qi;
      do po=rnd()%V; while(!(m>>po&1)); do qi=rnd()%V; while(m>>qi&1);
      o2=orb[bidx[m^(1<<po)^(1<<qi)]];
      if(osize[o2]!=p||o2==o) continue;
    } else { o=cx[slot-na]; o2=fixes[rnd()%nfix]; if(o2==o) continue; }
    int old=cost; rem_orbit(o); add_orbit(o2); int d=cost-old;
    if(d<=0 || (double)(rnd()>>11)*(1.0/9007199254740992.0) < exp(-d/T)){
      if(slot<na) cf[slot]=o2; else cx[slot-na]=o2;
      if(cost<cbest) cbest=cost;
      if(cost<best) best=cost;
      if(cost==0){
        printf("{\"blocks\":["); int first=1;
        for(int i=0;i<na+nc;i++){ int oo=i<na?cf[i]:cx[i-na]; for(int j=0;j<osize[oo];j++){ printf("%s[",first?"":","); first=0; int f=1,m=bmask[omem[oo][j]]; for(int x=0;x<V;x++) if(m>>x&1){ printf("%s%d",f?"":",",x+1); f=0; } printf("]"); } }
        printf("]}\n");
        fprintf(stderr,"FOUND g=%s p=%d b=%d na=%d nc=%d seed=%s moves=%lld\n",argv[1],p,b,na,nc,argv[5],it); return 0; }
    } else { rem_orbit(o2); add_orbit(o); }
  }
  fprintf(stderr,"g=%s p=%d b=%d na=%d nc=%d (orbits: %d of size p, %d fixed) T=%s..%s cycle=%s: best %d, moves %lld, cycles %lld, cycles by best cost 0..10,11+:",argv[1],p,b,na,nc,nfull,nfix,argv[6],argv[7],argv[8],best,it,cycles);
  for(int i=0;i<12;i++) fprintf(stderr," %lld",hist[i]);
  fprintf(stderr,"\n"); return 1;
}
