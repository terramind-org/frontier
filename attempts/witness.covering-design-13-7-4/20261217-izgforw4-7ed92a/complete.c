// Completion search. In a (13,7,4) covering with 29 blocks at least five points lie in exactly 15
// blocks (every point lies in at least C(12,6,3) = 15 blocks and 7*29 = 13*15 + 8). For such a
// point x, the 15 blocks through x, with x removed, form an optimal (12,6,3) covering D of the
// other 12 points, and the remaining 14 blocks are 7-subsets of those 12 points that cover every
// 4-subset of them not already inside a block of D. This program takes a list of (12,6,3)
// coverings D and, for each, anneals <nb> 7-subsets of the 12 points to cover those 4-subsets.
//
// Build: gcc -O2 -o complete complete.c -lm
// Usage: complete <file of D, one per line as 15 block bitmasks> <nb> <cycles per D> <moves per cycle> <T> <seed> [first] [count] [all]
//   Prints one line per D on stdout: its index, the fewest uncovered 4-subsets reached, and the cycles used.
//   When a completion is found it prints the full design as {"blocks": ...} on stdout and exits 0
//   (with a 9th argument it only records the find and goes on to the next D).
//
// Runs in this attempt:
//   The coverings D: 30,000 coverings from anneal_gen (12 6 3 15, T = 0.5, 50,000 moves per cycle; seed not
//   recorded) fall into 68 isomorphism classes; "classify_12_6_3.py <sample> 5 coverings_12_6_3.txt" wrote
//   5 of each class, largest class first, 340 lines. A second sample, "anneal_gen 12 6 3 15 600 1 0.5 50000
//   30000", has the same 68 classes. When these runs were made the 68 were not known to be all classes of
//   15-block (12,6,3) coverings; derived_exact.c later listed all such coverings and found exactly these 68.
//   14 extra blocks (a 29-block covering), 1,000 cycles of 50,000 moves for every D:
//     complete coverings_12_6_3.txt 14 1000 50000 0.5 31 0 114
//     complete coverings_12_6_3.txt 14 1000 50000 0.5 32 114 113
//     complete coverings_12_6_3.txt 14 1000 50000 0.5 33 227 113
//   -> no completion. Fewest uncovered 4-subsets: 3 for 1 class, 4 for 3 classes, 5 for 2, 7 for 24, 8 for
//      26, 9 for 1, 10 for 11; the 5 coverings of a class always gave the same number.
//   15 extra blocks (a 30-block covering), up to 300 cycles per D, as a check that the search can succeed:
//     complete coverings_12_6_3.txt 15 300 50000 0.5 41 0 114 all     (and seeds 42, 43 for the other parts)
//   -> completed for all 5 coverings of 13 classes (65 of the 340) and for none of the other 55 classes,
//      which stopped at 1 to 4 uncovered. `bun frontier diagnose` accepted a design found this way as a
//      valid 30-block covering.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
#define V 12
#define K 7
static int idx[1<<V], cnt0[495], cnt[495];
static uint64_t s;
static inline uint64_t rnd(void){ s^=s<<13; s^=s>>7; s^=s<<17; return s; }
int main(int argc,char**argv){
  if(argc<7){ fprintf(stderr,"usage: complete <file> <nb> <cycles per D> <moves per cycle> <T> <seed> [first] [count] [all]\n"); return 2; }
  FILE*f=fopen(argv[1],"r"); if(!f){ perror(argv[1]); return 2; }
  int nb=atoi(argv[2]), ncyc=atoi(argv[3]); long long lim=atoll(argv[4]); double T=atof(argv[5]);
  s=strtoull(argv[6],0,10)*2654435761ULL+88172645463325252ULL;
  int first=argc>7?atoi(argv[7]):0, count=argc>8?atoi(argv[8]):1<<30, keepgoing=argc>9;
  int n=0; for(int m=0;m<(1<<V);m++) if(__builtin_popcount(m)==4) idx[m]=n++;
  char line[4096]; int di=-1, D[64], blk[64]; long long hist[12]={0}, nD=0;
  while(fgets(line,sizeof line,f)){
    di++; if(di<first||di>=first+count) continue;
    int nd=0; for(char*t=strtok(line," \n");t;t=strtok(0," \n")) D[nd++]=atoi(t);
    memset(cnt0,0,sizeof cnt0);
    for(int i=0;i<nd;i++){ int m=D[i]; for(int q=m;q;q=(q-1)&m) if(__builtin_popcount(q)==4) cnt0[idx[q]]++; }
    int best=1<<30;
    int cyc_used=0;
    for(int cy=0;cy<ncyc&&best>0;cy++){ cyc_used=cy+1;
      memcpy(cnt,cnt0,sizeof cnt);
      for(int i=0;i<nb;i++){ int m=0; while(__builtin_popcount(m)<K) m|=1<<(rnd()%V); blk[i]=m; for(int q=m;q;q=(q-1)&m) if(__builtin_popcount(q)==4) cnt[idx[q]]++; }
      int cost=0; for(int i=0;i<495;i++) if(!cnt[i]) cost++;
      if(cost<best) best=cost;
      for(long long k=0;k<lim&&best>0;k++){
        int i=rnd()%nb, m=blk[i]; int p,q;
        do p=rnd()%V; while(!(m>>p&1)); do q=rnd()%V; while(m>>q&1);
        int rest=m&~(1<<p); int d=0;
        int tr[20],nt=0; for(int x=rest;x;x=(x-1)&rest) if(__builtin_popcount(x)==3) tr[nt++]=x;
        for(int j=0;j<20;j++){ if(cnt[idx[tr[j]|1<<p]]==1) d++; if(cnt[idx[tr[j]|1<<q]]==0) d--; }
        if(d<=0 || (double)(rnd()>>11)*(1.0/9007199254740992.0) < exp(-d/T)){
          for(int j=0;j<20;j++){ cnt[idx[tr[j]|1<<p]]--; cnt[idx[tr[j]|1<<q]]++; }
          blk[i]=rest|1<<q; cost+=d; if(cost<best) best=cost;
        }
      }
    }
    printf("%d %d %d\n",di,best,cyc_used); fflush(stdout); hist[best>11?11:best]++; nD++;
    if(best==0&&!keepgoing){
      printf("{\"blocks\":["); int fst=1;
      for(int i=0;i<nd+nb;i++){ int m=i<nd?(D[i]|1<<12):blk[i-nd]; printf("%s[",fst?"":","); fst=0; int g=1; for(int x=0;x<13;x++) if(m>>x&1){ printf("%s%d",g?"":",",x+1); g=0; } printf("]"); }
      printf("]}\n"); fprintf(stderr,"FOUND a completion of D number %d with %d blocks\n",di,nb); return 0; }
  }
  fprintf(stderr,"%lld coverings D tried with %d extra blocks, %d cycles of %lld moves each: D by best cost 0..10,11+:",nD,nb,ncyc,lim);
  for(int i=0;i<12;i++) fprintf(stderr," %lld",hist[i]);
  fprintf(stderr,"\n"); return 1;
}
