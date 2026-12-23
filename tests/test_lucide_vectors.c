/* SPDX-License-Identifier: ISC */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define NANOSVG_IMPLEMENTATION
#include "../switch2/third_party/nanosvg/nanosvg.h"
#define NANOSVGRAST_IMPLEMENTATION
#include "../switch2/third_party/nanosvg/nanosvgrast.h"
#include "../switch2/third_party/lucide/icons.h"
int main(void){
 NSVGrasterizer *r=nsvgCreateRasterizer();assert(r);
 for(int i=0;i<5;i++){
  char *s=strdup(actionSvgs[i]);assert(s);NSVGimage *v=nsvgParse(s,"px",96);free(s);assert(v&&v->shapes&&v->width==24);
  for(int n=48;n<=192;n*=2){unsigned char *px=malloc((size_t)n*n*4);assert(px);nsvgRasterize(r,v,0,0,n/v->width,px,n,n,n*4);unsigned filled=0,partial=0,clear=0;for(int j=0;j<n*n;j++){unsigned a=px[j*4+3];if(a==255)filled++;else if(a)partial++;else clear++;}assert(filled&&partial&&clear);free(px);}
  nsvgDelete(v);
 }
 nsvgDeleteRasterizer(r);puts("All five Lucide vectors rasterize with antialiased coverage at 48/96/192 pixels");return 0;
}
