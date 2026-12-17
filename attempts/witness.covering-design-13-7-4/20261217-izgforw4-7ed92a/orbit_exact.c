// Exhaustive search: is there a (13,7,4) covering design with at most b blocks that is invariant
// under a permutation g of prime order p? Such a design is a union of orbits of <g> on 7-subsets,
// and it is a covering exactly when one representative of every orbit of <g> on 4-subsets is covered.
//
// Method: depth-first search. Branch on the first uncovered 4-subset orbit (orbits with the fewest
// covering block orbits come first), trying every block orbit that covers it; an orbit that has been
// tried is excluded from the later branches of the same node. A branch is cut when
//   (1) the uncovered 4-subsets outnumber 35 x (blocks still allowed);
//   (2) the points' block counts already exceed what a covering with b blocks allows: every point
//       lies in at least L blocks, so the sum over points of max(0, count - L) is at most 7b - 13L;
//   (3) the same for pairs: every pair lies in at least 7 blocks (Schonheim bound for the derived
//       (11,5,2) covering), so the sum over pairs of max(0, count - 7) is at most 21b - 546.
// L = 14 is the Schonheim bound for the derived (12,6,3) covering and needs no assumption.
// L = 15 uses the published value C(12,6,3) = 15.
//
// Build: gcc -O2 -o orbit_exact orbit_exact.c
// Usage: orbit_exact "<cycles of g>" <b> <L> <max seconds> [progress depth]
//   cycles: points 1..13, "/" between cycles, e.g. "1,2,3,4,5/6,7,8,9,10" (unlisted points are fixed).
//   Prints INFEASIBLE, FEASIBLE with the design, or UNKNOWN when the time is up.
//
// Runs in this attempt, all with b = 29:
//   orbit_exact "1,2,3,4,5,6,7,8,9,10,11,12,13" 29 14 600  -> INFEASIBLE, 2,494 nodes
//   orbit_exact "1,2,3,4,5,6,7,8,9,10,11" 29 14 600        -> INFEASIBLE, 1,297 nodes
//   orbit_exact "1,2,3,4,5,6,7" 29 14 600                  -> INFEASIBLE, 543 nodes
//   orbit_exact "1,2,3,4,5" 29 14 600                      -> INFEASIBLE, 1,438,306 nodes, 1 s
//   orbit_exact "1,2,3,4,5/6,7,8,9,10" 29 14 3600          -> INFEASIBLE, 300,085,716 nodes, 147 s
//   orbit_exact "1,2,3/4,5,6/7,8,9/10,11,12" 29 14 45      -> UNKNOWN after 184,549,750 nodes; with L = 15 the same.
//     At that point the search had not finished the first of its 30 x 30 subtrees at depth 2, so order 3
//     is out of reach for this program. Order 2 was not tried.
// Every permutation of prime order p >= 5 of the 13 points is conjugate to one of the five above.
// Check of the program: "1,2,3,4,5,6,7" with b = 50 gives FEASIBLE and a 50-block design that
// `bun frontier diagnose` accepts as a valid covering. cover_exact.c repeats all five INFEASIBLE runs
// with separately written code.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>
#define V 13
#define K 7
#define NB 1716
#define W 12
static int idx4[1<<V], m4[715], bidx[1<<V], bmask[NB];
static int g[V];
static int img(int m){ int r=0; for(int i=0;i<V;i++) if(m>>i&1) r|=1<<g[i]; return r; }
static int orb[NB], osize[NB], omem[NB][13], norb, p=1;
static int eorb[715], esize[715], erep[715], ne;      // 4-subset orbits ("elements")
static int eord[715], epos[715];                      // branching order
static uint64_t cov[NB][W], Mfull[W], Mfix[W];
static unsigned char dv[NB][V], pv[NB][78];
static int *cands[715], ncand[715];
static int forb[NB], chosen[64];
static int dpt[V], dpr[78], B, L, maxPtEx, maxPrEx, nW;
static unsigned long long nodes; static time_t st; static double maxsecs; static int timed_out;
static int pairid[V][V];
static int progress=-1, prog[4], pn[4];
static int cmp_e(const void*a,const void*b){ int x=*(const int*)a,y=*(const int*)b; return ncand[x]!=ncand[y]?ncand[x]-ncand[y]:x-y; }
static int rec(const uint64_t*U,int R,int depth,int ptEx,int prEx){
  if((++nodes&0x3fffff)==0 && difftime(time(0),st)>maxsecs) timed_out=1;
  if(timed_out) return 0;
  int e=-1,wU=0;
  for(int i=0;i<nW;i++){ if(U[i]){ if(e<0) e=i*64+__builtin_ctzll(U[i]); wU+=p*__builtin_popcountll(U[i]&Mfull[i])+__builtin_popcountll(U[i]&Mfix[i]); } }
  if(e<0){ chosen[depth]=-1; return 1; }
  if(wU>35*R) return 0;
  int el=eord[e], npush=0, found=0; int pushed[128];
  for(int c=0;c<ncand[el]&&!found;c++){
    int o=cands[el][c];
    if(depth<=progress){ prog[depth]=c; pn[depth]=ncand[el]; if(depth==progress){ fprintf(stderr,"progress"); for(int i=0;i<=depth;i++) fprintf(stderr," %d/%d",prog[i],pn[i]); fprintf(stderr," nodes %llu t %.0fs\n",nodes,difftime(time(0),st)); } }
    if(forb[o]) continue;
    if(osize[o]<=R){
      int ex=ptEx; for(int x=0;x<V;x++){ int a=dpt[x], n=a+dv[o][x]; ex+=(n>L?n-L:0)-(a>L?a-L:0); }
      if(ex<=maxPtEx){
        int px=prEx; for(int q=0;q<78;q++) if(pv[o][q]){ int a=dpr[q], n=a+pv[o][q]; px+=(n>7?n-7:0)-(a>7?a-7:0); }
        if(px<=maxPrEx){
          uint64_t N[W]; for(int i=0;i<nW;i++) N[i]=U[i]&~cov[o][i];
          for(int x=0;x<V;x++) dpt[x]+=dv[o][x];
          for(int q=0;q<78;q++) dpr[q]+=pv[o][q];
          chosen[depth]=o;
          found=rec(N,R-osize[o],depth+1,ex,px);
          for(int x=0;x<V;x++) dpt[x]-=dv[o][x];
          for(int q=0;q<78;q++) dpr[q]-=pv[o][q];
        }
      }
    }
    if(!found){ forb[o]=1; pushed[npush++]=o; }
  }
  for(int i=0;i<npush;i++) forb[pushed[i]]=0;
  return found;
}
int main(int argc,char**argv){
  if(argc<5){ fprintf(stderr,"usage: orbit_exact <cycles> <b> <L> <max seconds>\n"); return 2; }
  for(int i=0;i<V;i++) g[i]=i;
  { char*buf=strdup(argv[1]); char*sv1; for(char*cy=strtok_r(buf,"/",&sv1);cy;cy=strtok_r(0,"/",&sv1)){ int c[V],n=0; char*sv2; for(char*t=strtok_r(cy,",",&sv2);t;t=strtok_r(0,",",&sv2)) c[n++]=atoi(t)-1; for(int i=0;i<n;i++) g[c[i]]=c[(i+1)%n]; } free(buf); }
  B=atoi(argv[2]); L=atoi(argv[3]); maxsecs=atof(argv[4]); if(argc>5) progress=atoi(argv[5]);
  maxPtEx=7*B-13*L; maxPrEx=21*B-546;
  int n4=0,nb=0,np=0;
  for(int m=0;m<(1<<V);m++){ int pc=__builtin_popcount(m); if(pc==4){ m4[n4]=m; idx4[m]=n4++; } if(pc==K){ bidx[m]=nb; bmask[nb++]=m; } }
  for(int x=0;x<V;x++) for(int y=x+1;y<V;y++) pairid[x][y]=pairid[y][x]=np++;
  for(int i=0;i<NB;i++) orb[i]=-1;
  for(int i=0;i<NB;i++) if(orb[i]<0){ int m=bmask[i],k=0; do{ orb[bidx[m]]=norb; omem[norb][k++]=bidx[m]; m=img(m); }while(m!=bmask[i]); osize[norb]=k; if(k>p) p=k; norb++; }
  for(int o=0;o<norb;o++) if(osize[o]!=p&&osize[o]!=1){ fprintf(stderr,"g must have prime order\n"); return 2; }
  for(int i=0;i<715;i++) eorb[i]=-1;
  for(int i=0;i<715;i++) if(eorb[i]<0){ int m=m4[i],k=0; do{ eorb[idx4[m]]=ne; k++; m=img(m); }while(m!=m4[i]); esize[ne]=k; erep[ne]=m4[i]; ne++; }
  nW=(ne+63)/64;
  // candidates of each element: block orbits containing a block that covers its representative
  static int tmp[715][128];
  for(int e=0;e<ne;e++){ int T=erep[e], rest=((1<<V)-1)&~T, n=0; for(int x=rest;x;x=(x-1)&rest) if(__builtin_popcount(x)==3){ int o=orb[bidx[T|x]],dup=0; for(int j=0;j<n;j++) if(tmp[e][j]==o) dup=1; if(!dup) tmp[e][n++]=o; } ncand[e]=n; cands[e]=tmp[e]; eord[e]=e; }
  qsort(eord,ne,sizeof(int),cmp_e);
  for(int i=0;i<ne;i++) epos[eord[i]]=i;
  for(int e=0;e<ne;e++){ int i=epos[e]; if(esize[e]==1) Mfix[i/64]|=1ULL<<(i%64); else Mfull[i/64]|=1ULL<<(i%64); for(int c=0;c<ncand[e];c++) cov[cands[e][c]][i/64]|=1ULL<<(i%64); }
  for(int o=0;o<norb;o++) for(int j=0;j<osize[o];j++){ int m=bmask[omem[o][j]]; for(int x=0;x<V;x++) if(m>>x&1){ dv[o][x]++; for(int y=x+1;y<V;y++) if(m>>y&1) pv[o][pairid[x][y]]++; } }
  uint64_t U[W]; for(int i=0;i<W;i++) U[i]=Mfull[i]|Mfix[i];
  int nfull=0,nfix=0; for(int o=0;o<norb;o++){ if(osize[o]==p) nfull++; else nfix++; }
  st=time(0);
  int r=rec(U,B,0,0,0);
  double secs=difftime(time(0),st);
  fprintf(stderr,"g=%s p=%d b<=%d L=%d: block orbits %d of size p and %d fixed, 4-subset orbits %d: %s, %llu nodes, %.0f s\n",argv[1],p,B,L,nfull,nfix,ne,r?"FEASIBLE":timed_out?"UNKNOWN":"INFEASIBLE",nodes,secs);
  if(r){ printf("{\"blocks\":["); int first=1; for(int d=0;chosen[d]>=0;d++){ int o=chosen[d]; for(int j=0;j<osize[o];j++){ printf("%s[",first?"":","); first=0; int f=1,m=bmask[omem[o][j]]; for(int x=0;x<V;x++) if(m>>x&1){ printf("%s%d",f?"":",",x+1); f=0; } printf("]"); } } printf("]}\n"); return 0; }
  return timed_out?3:1;
}
