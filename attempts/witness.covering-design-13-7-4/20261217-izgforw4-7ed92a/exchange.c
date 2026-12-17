// Exhaustive exchange test for (13,7,4) designs.
// Input: a file with one design per line, written as space-separated block bitmasks (bit x set means
// point x+1 is in the block; every block has 7 of the 13 points). A design may leave 4-subsets uncovered.
// For each design and for every set of <r> of its blocks, the program decides by exhaustive search whether
// the other blocks together with <a> arbitrary new blocks cover every 4-subset of the 13 points.
//   r = a      : can the design be repaired by replacing r blocks?
//   a = r - 1  : on a covering, is there a covering with one block fewer that keeps all but r of its blocks?
// The search for the new blocks branches on the block that holds one chosen uncovered 4-subset and prunes
// with two bounds: no block holds more of the uncovered 4-subsets than the fullest block does (counted
// exactly, at most 35), and 4-subsets whose union has more than 7 points need different blocks.
//
// Build: gcc -O2 -o exchange exchange.c
// Usage: exchange <file> <r> <a> [first design, counted from 0] [number of designs]
//   prints one line per design; on success prints the new design as {"blocks": ...} and exits 0;
//   exits 1 when no design in the range passed the test.
//
// Runs in this attempt:
//   30-block coverings. "anneal_gen 13 7 4 30 420 777 0.5 50000 3000 0" gave 2,911 coverings before its time
//   was up, and classify_13_7_4.py sorted them into 66 isomorphism classes; coverings_30.txt has one covering
//   of each class.
//     exchange coverings_30.txt 5 4   (run in four parts)  -> none works: for each of the 66 coverings and
//       each of the 142,506 choices of 5 blocks, no 4 blocks complete the other 25; about 22 s per covering.
//   So no covering with 29 blocks has 25 or more blocks in common with any of the 2,911 sampled coverings.
//   Near-misses. 126 states of "anneal_gen 13 7 4 29 ... 3" with exactly 3 uncovered 4-subsets (seed not
//   recorded) fall into 8 isomorphism classes; near_misses_29.txt has one of each class. A second sample,
//   "anneal_gen 13 7 4 29 600 5 0.5 50000 300 3", gave 300 such states in the same 8 classes.
//     exchange near_misses_29.txt 0 1 <i> 1, i = 0..7      -> SUCCESS each time: every one of them is a
//       30-block covering with one block removed (the same holds for all 126 states of the first sample)
//     exchange near_misses_29.txt 4 4                      -> none works: replacing 4 blocks never gives a
//       covering; about 8 s per design
//   Cross-check of derived_exact.c (its header explains the search). With "partial" that program prints its
//   partial designs: the 15 blocks through a point x and the blocks through a second point y that avoid x.
//   Of the 1,651,380 partial designs with 23 blocks, every 50th of each of its four processes was taken,
//   33,026 in all:
//     exchange <sample> 0 6                                -> none works: no 6 blocks complete any of them
//       to a covering; about 13 ms per design (all of them would take about 6 hours of CPU time).
//   Check for this use: from each covering of coverings_30.txt, 6 blocks that avoid two points lying in
//   exactly 15 blocks were removed, chosen at random; "0 6" found a completion for all 66.
// Checks of the program: on 30-block coverings in which 3 blocks (or 4) had been replaced by random blocks,
// "3 3" (or "4 4") found a repair and "2 2" found none; "1 1" on a covering succeeds at once.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define V 13
#define K 7
#define ALL ((1<<V)-1)
static int idx[1<<V], m4[715], bidx[1<<V];
static short sub4[1716][35];
static unsigned long long covcalls;
static short sup[715][84]; static int bcount[1716];
// the largest number of the n 4-subsets in F that one block can hold (at most 35)
static int maxinblock(const int*F,int n){
  int best=0;
  for(int i=0;i<n;i++){ const short*s=sup[idx[F[i]]]; for(int j=0;j<84;j++) if(++bcount[s[j]]>best) best=bcount[s[j]]; }
  for(int i=0;i<n;i++){ const short*s=sup[idx[F[i]]]; for(int j=0;j<84;j++) bcount[s[j]]=0; }
  return best;
}
// can the n 4-subsets in F (bitmasks) be covered by k blocks, when no block holds more than cap of them?
// out[] receives the blocks (0 = any block)
static int cover(const int*F,int n,int k,int*out,int cap){
  covcalls++;
  if(n==0){ for(int i=0;i<k;i++) out[i]=0; return 1; }
  if(k==0 || n>cap*k) return 0;
  if(k==1){ int u=0; for(int i=0;i<n;i++) u|=F[i]; if(__builtin_popcount(u)<=K){ out[0]=u; return 1; } return 0; }
  // greedy list of 4-subsets no two of which fit in one block: each needs a block of its own
  int C[8], nc=0;
  for(int i=0;i<n;i++){
    int ok=1; for(int j=0;j<nc;j++) if(__builtin_popcount(F[i]|C[j])<=K){ ok=0; break; }
    if(ok){ if(nc==k) return 0; C[nc++]=F[i]; }
  }
  int U=F[0];
  if(nc==k){
    // k such 4-subsets and k blocks: every block holds exactly one of them, so a 4-subset that fits
    // with only one of them lies in that one's block. Branch on the block with the largest forced part.
    int Uj[8]; for(int j=0;j<k;j++) Uj[j]=C[j];
    for(int i=0;i<n;i++){ int who=-1,c=0; for(int j=0;j<k;j++) if(__builtin_popcount(F[i]|C[j])<=K){ who=j; if(++c>1) break; } if(c==1) Uj[who]|=F[i]; }
    int bp=0; for(int j=0;j<k;j++){ int pc=__builtin_popcount(Uj[j]); if(pc>K) return 0; if(pc>bp){ bp=pc; U=Uj[j]; } }
  }
  int rest=ALL&~U, need=K-__builtin_popcount(U), G[715];
  for(int x=rest;;x=(x-1)&rest){
    if(__builtin_popcount(x)==need){
      int N=U|x, m=0;
      for(int i=0;i<n;i++) if((F[i]&N)!=F[i]) G[m++]=F[i];
      if(m<=cap*(k-1) && cover(G,m,k-1,out+1,cap)){ out[0]=N; return 1; }
    }
    if(!x) break;
  }
  return 0;
}
static int nb, B[80], c2[715], F[715], nF, r, a, sel[16], out[16];
static unsigned long long tested;
static void print_design(const int*D,int n){
  printf("{\"blocks\":["); for(int i=0;i<n;i++){ printf("%s[",i?",":""); int f=1; for(int x=0;x<V;x++) if(D[i]>>x&1){ printf("%s%d",f?"":",",x+1); f=0; } printf("]"); } printf("]}\n"); }
static int rec(int depth,int start){
  if(depth==r){ tested++; int cap=maxinblock(F,nF); return nF<=cap*a && cover(F,nF,a,out,cap); }
  for(int i=start;i<=nb-(r-depth);i++){
    int n0=nF; const short*t=sub4[bidx[B[i]]];
    for(int j=0;j<35;j++) if(--c2[t[j]]==0) F[nF++]=m4[t[j]];
    sel[depth]=i;
    int res= nF<=35*a && rec(depth+1,i+1);
    for(int j=0;j<35;j++) c2[t[j]]++;
    if(res) return 1;      // F and sel keep the successful choice; counts are restored
    nF=n0;
  }
  return 0;
}
int main(int argc,char**argv){
  if(argc<4){ fprintf(stderr,"usage: exchange <file> <r> <a> [first] [count]\n"); return 2; }
  r=atoi(argv[2]); a=atoi(argv[3]); int first=argc>4?atoi(argv[4]):0, count=argc>5?atoi(argv[5]):1<<30;
  if(r<0||r>8||a<0||a>8){ fprintf(stderr,"r and a must be 0..8\n"); return 2; }
  int n=0,nk=0; for(int m=0;m<(1<<V);m++){ int pc=__builtin_popcount(m); if(pc==4){ m4[n]=m; idx[m]=n++; } if(pc==K) bidx[m]=nk++; }
  for(int m=0;m<(1<<V);m++) if(__builtin_popcount(m)==K){ int k=0; for(int q=m;q;q=(q-1)&m) if(__builtin_popcount(q)==4) sub4[bidx[m]][k++]=idx[q]; }
  { static int ns[715]; for(int m=0;m<(1<<V);m++) if(__builtin_popcount(m)==K) for(int j=0;j<35;j++){ int t=sub4[bidx[m]][j]; sup[t][ns[t]++]=bidx[m]; } }
  FILE*f=fopen(argv[1],"r"); if(!f){ perror(argv[1]); return 2; }
  static char line[4096]; int di=-1, done=0;
  while(fgets(line,sizeof line,f)){
    nb=0; int bad=0; char*p=line,*e;
    for(;;){ long v=strtol(p,&e,10); if(e==p) break; p=e; if(v<=0||v>ALL||__builtin_popcount((int)v)!=K||nb>=80) bad=1; else B[nb++]=(int)v; }
    if(bad||nb<r) continue;
    di++; if(di<first) continue; if(done>=count) break; done++;
    memset(c2,0,sizeof c2); nF=0; tested=0;
    for(int i=0;i<nb;i++){ const short*t=sub4[bidx[B[i]]]; for(int j=0;j<35;j++) c2[t[j]]++; }
    for(int i=0;i<715;i++) if(!c2[i]) F[nF++]=m4[i];
    int un0=nF, res= nF<=35*a && rec(0,0);
    printf("design %d: %d blocks, %d uncovered, remove %d add %d: %llu selections searched, %s\n",di,nb,un0,r,a,tested,res?"SUCCESS":"none works");
    fflush(stdout);
    if(res){
      int D[96], nd=0;
      for(int i=0;i<nb;i++){ int s=0; for(int q=0;q<r;q++) if(sel[q]==i) s=1; if(!s) D[nd++]=B[i]; }
      for(int q=0;q<a;q++){ int N=out[q]; for(int x=0;x<V&&__builtin_popcount(N)<K;x++) N|=1<<x; D[nd++]=N; }
      memset(c2,0,sizeof c2); int un=0;
      for(int i=0;i<nd;i++){ const short*t=sub4[bidx[D[i]]]; for(int j=0;j<35;j++) c2[t[j]]++; }
      for(int i=0;i<715;i++) if(!c2[i]) un++;
      printf("new design: %d blocks, %d uncovered on recount\n",nd,un);
      print_design(D,nd);
      return un==0?0:3;
    }
  }
  fprintf(stderr,"%s remove %d add %d: designs %d..%d (%d tested), none passed; %llu calls of the cover search\n",argv[1],r,a,first,first+done-1,done,covcalls);
  return 1;
}
