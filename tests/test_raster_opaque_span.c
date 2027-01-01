/* SPDX-License-Identifier: ISC — byte-exact 1:1 image spans, no source caching. */
#include "raster.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define W 1280
#define H 720
#define STRIDE (W*4+9)
static bool inside(PlzRect p,int x,int y,int round){if(x<p.x||y<p.y||x>=p.x+p.w||y>=p.y+p.h)return false;int lx=x-p.x,ly=y-p.y,dx=lx<round?round-1-lx:lx>=p.w-round?lx-(p.w-round):0,dy=ly<round?round-1-ly:ly>=p.h-round?ly-(p.h-round):0;return !(dx&&dy&&dx*dx+dy*dy>round*round);}
static unsigned char mix(unsigned v,unsigned bg,unsigned a){return (unsigned char)((v*a+bg*(255-a)+127)/255);}
int main(void){
 /* Deliberately odd row pitch and unaligned source/destination. */
 uint8_t*buffer=malloc((size_t)STRIDE*H+3),*source=malloc(1280u*720u*4u+3);assert(buffer&&source);uint8_t*dst=buffer+1,*art=source+1;PlzRaster r;assert(plz_raster_init(&r,dst,STRIDE,W,H));PlzPaint paint=plz_raster_paint(&r);
 const PlzRect rects[]={{0,0,1280,720},{-37,11,220,97},{1111,649,233,109},{321,100,17,17},{31,31,13,9},{100,100,200,75}};
 unsigned cases=0;uint64_t checked=0;
 for(unsigned i=0;i<sizeof rects/sizeof rects[0];i++)for(unsigned mode=0;mode<5;mode++)for(unsigned rn=0;rn<2;rn++){
  PlzRect p=rects[i];int radius=rn?20:0,max=(p.w<p.h?p.w:p.h)/2;if(radius>max)radius=max;
  for(size_t j=0;j<(size_t)p.w*p.h;j++){
   art[j*4]=(uint8_t)(j*31+mode*19);art[j*4+1]=(uint8_t)(j*13+1);art[j*4+2]=(uint8_t)(j*19+5);
   art[j*4+3]=mode==0?255:mode==1?(j%(unsigned)p.w==(unsigned)p.w-1?17:255):mode==2?(j%23?255:0):mode==3?128:255;
  }
  /* Reused exact source pointer and new bytes: no stale pixel cache. */
  memset(buffer,0x5a,(size_t)STRIDE*H+3);plz_raster_clear(&r,0x133557);paint.image(paint.ctx,p,radius,art,(unsigned)p.w,(unsigned)p.h);
  for(int y=0;y<H;y++){
   for(int x=0;x<W;x++){const uint8_t*q=dst+(size_t)y*STRIDE+x*4;unsigned char expect[4]={19,53,87,255};
    if(inside(p,x,y,radius)){const uint8_t*s=art+((size_t)(y-p.y)*(unsigned)p.w+(unsigned)(x-p.x))*4;for(unsigned c=0;c<3;c++)expect[c]=mix(s[c],expect[c],s[3]);}
    assert(!memcmp(q,expect,4));checked++;
   }
   for(int j=W*4;j<STRIDE;j++)assert(dst[(size_t)y*STRIDE+j]==0x5a);
  }assert(buffer[0]==0x5a&&buffer[(size_t)STRIDE*H+1]==0x5a);cases++;
 }
 /* Source overlaps target horizontally: preserve forward per-pixel behavior,
    never replace it with a block copy of the pre-write bytes. The old loop
    propagates the first pixel when destination is shifted right by one. */
 plz_raster_clear(&r,0x193355);
 for(unsigned i=0;i<40;i++){dst[i*4]=(uint8_t)i;dst[i*4+3]=255;}
 paint.image(paint.ctx,(PlzRect){1,0,32,1},0,dst,32,1);
 for(unsigned i=0;i<=32;i++)assert(dst[i*4]==0&&dst[i*4+3]==255);
 free(source);free(buffer);printf("PASS %u cases, %llu exact 1:1 pixels/guards, odd stride, clips, rounded, late alpha, reuse, alias ordering\n",cases,(unsigned long long)checked);
}
