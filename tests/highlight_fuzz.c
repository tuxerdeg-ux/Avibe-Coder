/* Zufallstest (ASan/UBSan):
 *   gcc -g -fsanitize=address,undefined -Itests/stub -Ilibrary/include -o /tmp/hlfuzz tests/highlight_fuzz.c library/src/avibe_highlight.c && /tmp/hlfuzz */
#include <stdio.h>
#include <stdlib.h>
#include <exec/types.h>
#include "avibe_highlight.h"
int main(void){ struct AvibeToken t[8]; ULONG n,l,i,k,st; unsigned char b[300]; srand(1);
 for(l=0;l<AVIBE_LANG_COUNT;l++) for(i=0;i<200000;i++){ k=rand()%300; for(st=0;st<k;st++) b[st]="/*\"'\\#-[]=\n\r\t ;(){}.:$%0xaZ_\200"[rand()%30]; st=rand()%0x10000;
  AvibeHighlightLine(l,(char*)b,k,st,t,8,&n); if(n>8) {puts("FAIL n");return 1;} for(st=0;st<n;st++) if(t[st].start+t[st].length>k||!t[st].length){puts("FAIL range");return 1;} }
 puts("fuzz ok"); return 0;}
