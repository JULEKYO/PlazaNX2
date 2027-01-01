/* SPDX-License-Identifier: ISC
 * Independent reference to pre-R36 bilinear sampling with translucent,
 * nonsquare fixtures; exact RGBA equivalence for scaling and aspect fit. */
#include "raster.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
static unsigned reference(const uint8_t*src,unsigned w,unsigned h,int x,int y,int dw,int dh,unsigned c){
 int sx=(int)(((int64_t)2*x+1)*w*128/dw-128),sy=(int)(((int64_t)2*y+1)*h*128/dh-128);
 if(sx<0)sx=0;
 if(sy<0)sy=0;
 if(sx>((int)w-1)*256)sx=((int)w-1)*256;
 if(sy>((int)h-1)*256)sy=((int)h-1)*256;
 int ix=sx/256,iy=sy/256,fx=sx%256,fy=sy%256,nx=ix+1<(int)w?ix+1:ix,ny=iy+1<(int)h?iy+1:iy;
 unsigned a=(unsigned)src[((size_t)iy*w+ix)*4+c]*(256-fx)+(unsigned)src[((size_t)iy*w+nx)*4+c]*fx;
 unsigned b=(unsigned)src[((size_t)ny*w+ix)*4+c]*(256-fx)+(unsigned)src[((size_t)ny*w+nx)*4+c]*fx;
 return (a*(256-fy)+b*fy+32768)/65536;
}
int main(int argc,char**argv){
 (void)argv;
 unsigned tested=0;uint8_t*buf=malloc(1280*720*4);assert(buf);PlzRaster raster;assert(plz_raster_init(&raster,buf,1280*4,1280,720));PlzRasterWorker*worker=argc>1?plz_raster_worker_open():NULL;if(argc>1)assert(worker);plz_raster_set_worker(&raster,worker);PlzPaint paint=plz_raster_paint(&raster);
 const uint8_t bg[]={19,53,87};uint8_t art[31*19*4];for(size_t i=0;i<sizeof art;i++)art[i]=(uint8_t)((i*97+i/13*89)%256);
 const PlzRect rects[]={{100,100,210,90},{100,100,45,210},{100,100,7,5},{100,100,31,19},{-8,20,50,53},{1250,690,80,90},{420,270,500,700}};
 const int radii[]={0,9,512};
 for(unsigned k=0;k<sizeof radii/sizeof radii[0];k++)for(unsigned i=0;i<sizeof rects/sizeof rects[0];i++){
  PlzRect p=rects[i];int radius=radii[k],limit=(p.w<p.h?p.w:p.h)/2;
  if(radius>limit)radius=limit;
  /* Reused artwork buffers can change contents; test current bytes, not a stale cache.
     Mix opaque, translucent and fully transparent variants across runs. */
  for(size_t j=0;j<sizeof art;j++)art[j]=(j%4==3&&k==1)?255:(uint8_t)((j*97+j/13*89+k*17)%256);
  plz_raster_clear(&raster,0x133557);paint.image(paint.ctx,p,radii[k],art,31,19);
  int dw=p.w,dh=p.h;if((int64_t)dw*19>(int64_t)dh*31)dw=dh*31/19;else dh=dw*19/31;
  int fx=p.x+(p.w-dw)/2,fy=p.y+(p.h-dh)/2;
  for(int y=0;y<720;y++)for(int x=0;x<1280;x++){const uint8_t*dst=buf+((size_t)y*1280+x)*4;
   int lx=x-p.x,ly=y-p.y,dx=lx<radius?radius-1-lx:lx>=p.w-radius?lx-(p.w-radius):0,dy=ly<radius?radius-1-ly:ly>=p.h-radius?ly-(p.h-radius):0;
   bool inside_corner=!(dx&&dy&&dx*dx+dy*dy>radius*radius);
   if(x>=fx&&x<fx+dw&&y>=fy&&y<fy+dh&&inside_corner){unsigned a=reference(art,31,19,x-fx,y-fy,dw,dh,3);
    for(unsigned c=0;c<3;c++){unsigned sample=reference(art,31,19,x-fx,y-fy,dw,dh,c);assert(dst[c]==(sample*a+bg[c]*(255-a)+127)/255);}
    ++tested;
   }else for(unsigned c=0;c<3;c++)assert(dst[c]==bg[c]);
   assert(dst[3]==255);
  }
 }
 PlzRasterWorkerStats s=plz_raster_worker_stats(worker);if(worker)assert(s.submitted&&s.completed==s.submitted);plz_raster_worker_close(worker);free(buf);printf("PASS exact pre-R36 bilinear RGBA reference for %u scaled/translucent/opaque/nonsquare/clipped/rounded pixels\n",tested);
}
