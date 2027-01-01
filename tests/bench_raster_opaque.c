/* SPDX-License-Identifier: ISC
 * Deterministic host benchmark; no hardware FPS promises. */
#define _POSIX_C_SOURCE 200809L
#include "raster.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#define W 1920
#define H 1080
#define ART 256
#define COVERS 12
static uint64_t now(void){struct timespec t;assert(clock_gettime(CLOCK_THREAD_CPUTIME_ID,&t)==0);return (uint64_t)t.tv_sec*1000000000u+(uint64_t)t.tv_nsec;}
static uint64_t hash(const uint8_t*p,size_t n){uint64_t h=UINT64_C(1469598103934665603);for(size_t i=0;i<n;i++)h=(h^p[i])*UINT64_C(1099511628211);return h;}
static uint8_t covers[COVERS][ART*ART*4],wall[W*H*4];
static void scene(PlzRaster*r,PlzPaint*p,int kind){
 if(kind==0||kind==3){plz_raster_clear(r,0x263344);p->rect(p->ctx,(PlzRect){0,0,1280,720},0,0xf6f7fa);}
 if(kind==4||kind==5||kind==6){p->image(p->ctx,(PlzRect){0,0,1280,720},0,wall,W,H);}
 if(kind==1||kind==3){p->image(p->ctx,(PlzRect){0,0,1280,720},0,wall,W,H);
  for(unsigned i=0;i<COVERS;i++){
   int x=(int)(i%6)*195+52,y=(int)(i/6)*230+125;
   p->rect(p->ctx,(PlzRect){x-3,y-3,174,174},12,0xffffff);
   p->image(p->ctx,(PlzRect){x,y,168,168},9,covers[i],ART,ART);
  }
 }
 if(kind==2||kind==3){
  p->text(p->ctx,(PlzRect){30,24,1220,80},38,0xffffff,PLZ_TEXT_LEFT,"Plaza-NX2 / 日本語・漢字 ゼルダの伝説");
  for(unsigned i=0;i<COVERS;i++){int x=(int)(i%6)*195+50,y=(int)(i/6)*230+299;
   p->text(p->ctx,(PlzRect){x,y,180,44},22,0xffffff,PLZ_TEXT_CENTER,i%3?"Application name":"時のオカリナ");
  }
 }
}
int main(int argc,char**argv){
 for(unsigned k=0;k<COVERS;k++)for(size_t i=0;i<ART*ART*4;i++)covers[k][i]=(i%4==3)?(k==11?(uint8_t)(i/17):255):(uint8_t)(i*97+k*41+i/103);
 for(size_t i=0;i<sizeof wall;i++)wall[i]=i%4==3?255:(uint8_t)(i*13+i/411);
 const size_t stride=W*4+32,n=stride*H;uint8_t*buf=malloc(n);assert(buf);memset(buf,0x5a,n);
 PlzRaster r;assert(plz_raster_init(&r,buf,stride,W,H));PlzPaint p=plz_raster_paint(&r);
 PlzRasterWorker*worker=argc>2?plz_raster_worker_open():NULL;
 if(argc>2)assert(worker);
 plz_raster_set_worker(&r,worker);
 unsigned runs=argc>1?(unsigned)strtoul(argv[1],NULL,10):24u;assert(runs>0&&runs<=500u);
 for(int kind=0;kind<7;kind++){
  if(kind==5)for(size_t i=3;i<sizeof wall;i+=4)wall[i]=(i%31)?255:70;
  if(kind==6)for(size_t i=3;i<sizeof wall;i+=4)wall[i]=((i+1)%(W*4))?255:70;
  plz_raster_clear(&r,0x263344);scene(&r,&p,kind);
  uint64_t start=now();for(unsigned i=0;i<runs;i++)scene(&r,&p,kind);double ms=(double)(now()-start)/(runs*1000000.0);
  uint64_t h=hash(buf,n);
  printf("%s caller CPU mean %.3f ms hash %016llx\n",((const char*[]){"fills","wall + 12 covers","text","complete scene","1:1 opaque wall","1:1 mixed wall","1:1 late-alpha wall"})[kind],ms,(unsigned long long)h);
 }
 for(unsigned y=0;y<H;y++)for(unsigned x=W*4;x<stride;x++)assert(buf[(size_t)y*stride+x]==0x5a);
 PlzRasterWorkerStats stats=plz_raster_worker_stats(worker);
 printf("workers submitted=%llu completed=%llu available=%d\n",(unsigned long long)stats.submitted,(unsigned long long)stats.completed,stats.available);
 if(worker)assert(stats.submitted>0&&stats.completed==stats.submitted);
 plz_raster_worker_close(worker);free(buf);return 0;
}
