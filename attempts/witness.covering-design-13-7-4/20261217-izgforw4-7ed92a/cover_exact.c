// Exhaustive search on an orbit model written by "symmetric_search.py ... --dump".
// The model lists the orbits of a permutation group on the 7-subsets of 13 points (block orbits) and on the
// 4-subsets, and for every 4-subset orbit the block orbits that cover it. The program decides whether some
// union of block orbits with at most b blocks in total covers every 4-subset, that is, whether a (13,7,4)
// covering design with at most b blocks is invariant under the group.
// It is a second, separately written check of orbit_exact.c: the orbits and the cover lists come from the
// Python script, not from this program.
//
// Search: depth first. Branch on the first uncovered 4-subset orbit, taking the orbits with the fewest
// covering block orbits first; a block orbit tried in one branch is excluded from the later branches of the
// same node. Bounds, each valid for every covering with at most b blocks (padded to exactly b blocks):
//   - a block covers at most 35 4-subsets, so uncovered 4-subsets <= 35 * (blocks left);
//   - every point lies in at least L blocks, so the sum over points of max(0, count - L) is <= 7b - 13L
//     (L = 14 is the Schonheim bound for the (12,6,3) covering formed by the blocks through a point);
//   - every pair lies in at least 7 blocks (Schonheim bound for (11,5,2)), so the sum over pairs of
//     max(0, count - 7) is <= 21b - 546.
//
// Build: gcc -O2 -o cover_exact cover_exact.c
// Usage: cover_exact <model file> <b> <L> [max seconds]
//   prints INFEASIBLE, or FEASIBLE and the design as {"blocks": ...}, or UNKNOWN when the time ran out.
//
// Runs in this attempt (models written by: symmetric_search.py "<cycles>" 29 0 0 <model file> --dump):
//   cover_exact p13.txt 29 14 120    "1,2,...,13"            -> INFEASIBLE, 2,694 nodes
//   cover_exact p11.txt 29 14 120    "1,2,...,11"            -> INFEASIBLE, 1,647 nodes
//   cover_exact p7.txt 29 14 120     "1,2,3,4,5,6,7"         -> INFEASIBLE, 3,982 nodes
//   cover_exact p5b.txt 29 14 120    "1,2,3,4,5"             -> INFEASIBLE, 8,455,495 nodes, 1 s
//   cover_exact p5a.txt 29 14 1800   "1,2,3,4,5/6,7,8,9,10"  -> INFEASIBLE, 2,073,826,894 nodes, 579 s
// All five agree with orbit_exact.c. Check of the program: cover_exact p7.txt 50 14 60 gives FEASIBLE and
// a 50-block design that `bun frontier diagnose` accepts as a valid covering.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#define V 13
#define MAXC 2048
#define MAXR 1024
static int nr, nc, B, L;
static int csize[MAXC], cblk[MAXC][13], cpc[MAXC][V], cqc[MAXC][78];
static int *crow[MAXC], ncrow[MAXC];          // rows covered by a column
static int rw[MAXR], *rcand[MAXR], nrcand[MAXR], order[MAXR];
static int rcnt[MAXR], pcnt[V], qcnt[78], forbidden[MAXC], chosen[64], depth;
static long long uncw; static unsigned long long nodes; static time_t t0; static double maxsec; static int timeout_hit;
static int cmp(const void*a,const void*b){ int x=*(const int*)a,y=*(const int*)b; return nrcand[x]!=nrcand[y]?nrcand[x]-nrcand[y]:x-y; }
static int dfs(int budget){
  nodes++;
  if((nodes&0xfffff)==0 && difftime(time(0),t0)>maxsec) timeout_hit=1;
  if(timeout_hit) return 0;
  if(uncw==0) return 1;
  if(uncw>35LL*budget) return 0;
  int pe=0,qe=0;
  for(int x=0;x<V;x++) if(pcnt[x]>L) pe+=pcnt[x]-L;
  if(pe>7*B-13*L) return 0;
  for(int q=0;q<78;q++) if(qcnt[q]>7) qe+=qcnt[q]-7;
  if(qe>21*B-546) return 0;
  int t=-1; for(int i=0;i<nr;i++) if(!rcnt[order[i]]){ t=order[i]; break; }
  int nf=0, *forb=malloc(sizeof(int)*(nrcand[t]+1));
  for(int i=0;i<nrcand[t];i++){
    int c=rcand[t][i]; if(forbidden[c]||csize[c]>budget) continue;
    for(int j=0;j<ncrow[c];j++) if(rcnt[crow[c][j]]++==0) uncw-=rw[crow[c][j]];
    for(int x=0;x<V;x++) pcnt[x]+=cpc[c][x];
    for(int q=0;q<78;q++) qcnt[q]+=cqc[c][q];
    chosen[depth++]=c;
    int r=dfs(budget-csize[c]);
    if(r){ free(forb); return 1; }
    depth--;
    for(int j=0;j<ncrow[c];j++) if(--rcnt[crow[c][j]]==0) uncw+=rw[crow[c][j]];
    for(int x=0;x<V;x++) pcnt[x]-=cpc[c][x];
    for(int q=0;q<78;q++) qcnt[q]-=cqc[c][q];
    forbidden[c]=1; forb[nf++]=c;
  }
  for(int i=0;i<nf;i++) forbidden[forb[i]]=0;
  free(forb);
  return 0;
}
int main(int argc,char**argv){
  if(argc<4){ fprintf(stderr,"usage: cover_exact <model file> <b> <L> [max seconds]\n"); return 2; }
  B=atoi(argv[2]); L=atoi(argv[3]); maxsec=argc>4?atof(argv[4]):1e18;
  FILE*f=fopen(argv[1],"r"); if(!f){ perror(argv[1]); return 2; }
  static char line[1<<16];
  if(!fgets(line,sizeof line,f)||sscanf(line,"%d %d",&nr,&nc)!=2||nr>MAXR||nc>MAXC){ fprintf(stderr,"bad header\n"); return 2; }
  int pairidx[V][V], np=0; for(int x=0;x<V;x++) for(int y=x+1;y<V;y++) pairidx[x][y]=np++;
  for(int c=0;c<nc;c++){
    if(!fgets(line,sizeof line,f)){ fprintf(stderr,"short file\n"); return 2; }
    char*p=line,*e; csize[c]=0;
    for(;;){ long v=strtol(p,&e,10); if(e==p) break; p=e;
      if(csize[c]>=13||__builtin_popcountl(v)!=7||v>=(1<<V)){ fprintf(stderr,"bad block orbit %d\n",c); return 2; }
      cblk[c][csize[c]++]=(int)v;
      for(int x=0;x<V;x++) if(v>>x&1){ cpc[c][x]++; for(int y=x+1;y<V;y++) if(v>>y&1) cqc[c][pairidx[x][y]]++; } }
    crow[c]=malloc(sizeof(int)*nr); ncrow[c]=0;
  }
  long long total=0;
  for(int t=0;t<nr;t++){
    if(!fgets(line,sizeof line,f)){ fprintf(stderr,"short file\n"); return 2; }
    char*p=line,*e; rw[t]=(int)strtol(p,&e,10); p=e; total+=rw[t];
    rcand[t]=malloc(sizeof(int)*nc); nrcand[t]=0;
    for(;;){ long v=strtol(p,&e,10); if(e==p) break; p=e; if(v<0||v>=nc){ fprintf(stderr,"bad cover list %d\n",t); return 2; } rcand[t][nrcand[t]++]=(int)v; crow[v][ncrow[v]++]=t; }
    order[t]=t;
  }
  if(total!=715){ fprintf(stderr,"the 4-subset orbits have %lld 4-subsets in all, expected 715\n",total); return 2; }
  long long nblocks=0; for(int c=0;c<nc;c++) nblocks+=csize[c];
  if(nblocks!=1716){ fprintf(stderr,"the block orbits have %lld blocks in all, expected 1716\n",nblocks); return 2; }
  qsort(order,nr,sizeof(int),cmp);
  uncw=total; t0=time(0);
  int r=dfs(B);
  double secs=difftime(time(0),t0);
  if(timeout_hit){ printf("%s b<=%d L=%d: UNKNOWN after %llu nodes, %.0f s\n",argv[1],B,L,nodes,secs); return 3; }
  if(!r){ printf("%s b<=%d L=%d: INFEASIBLE (%llu nodes, %.0f s)\n",argv[1],B,L,nodes,secs); return 1; }
  int nb=0; for(int i=0;i<depth;i++) nb+=csize[chosen[i]];
  printf("%s b<=%d L=%d: FEASIBLE with %d blocks (%llu nodes, %.0f s)\n{\"blocks\":[",argv[1],B,L,nb,nodes,secs);
  int first=1;
  for(int i=0;i<depth;i++) for(int j=0;j<csize[chosen[i]];j++){ printf("%s[",first?"":","); first=0; int g=1; for(int x=0;x<V;x++) if(cblk[chosen[i]][j]>>x&1){ printf("%s%d",g?"":",",x+1); g=0; } printf("]"); }
  printf("]}\n");
  return 0;
}
