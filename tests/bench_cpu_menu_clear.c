/* SPDX-License-Identifier: ISC
 * Actual native-compatible software raster, synthetic sample app art only. */
#define _POSIX_C_SOURCE 200809L
#include "raster.h"
#include "home_toolbar.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#define N 500u
#define A 12u
#define W 128u
static uint8_t art[A][W*W*4],wall[1920u*1080u*4u];static PlzVisualEntry entries[N];static char names[N][96];
static const char*labels[]={"File Manager","Audio Studio","Retro Library","Photo Viewer","System Tools","Puzzle Lab","Game Collection","Clock","Media Library","Notes","Network Tools","Calculator","Pixel Editor","Local Games","Utilities","Archive Browser","Demo Gallery","Workshop"};
static const uint32_t colors[]={0x447cb5,0x765aaa,0x97633d,0x4c9589,0x576a7c,0xc27765,0x779553,0x5995ca,0x8b679c,0x9c8958,0x427e86,0x8a6c58};
static void fixtures(void){
 for(unsigned a=0;a<A;a++)for(unsigned y=0;y<W;y++)for(unsigned x=0;x<W;x++){
  uint8_t*p=&art[a][(y*W+x)*4];uint32_t c=colors[a];unsigned glow=(x+y)/5;
  p[0]=(uint8_t)((c>>16)*3/4+glow);p[1]=(uint8_t)(((c>>8)&255)*3/4+glow);p[2]=(uint8_t)((c&255)*3/4+glow);p[3]=255;
  unsigned dx=x>W/2?x-W/2:W/2-x,dy=y>W/2?y-W/2:W/2-y;
  bool mark=(a%4==0&&dx<29&&dy<29&&(dx>20||dy>20))||(a%4==1&&dx*dx+dy*dy<800&&dx*dx+dy*dy>420)||(a%4==2&&dx+dy<42&&dx+dy>26)||(a%4==3&&x>30&&x<98&&y>35&&y<93&&((x+y+a*7)/17)%2==0);
  if(mark){p[0]=240;p[1]=244;p[2]=250;}
 }
 for(unsigned i=0;i<N;i++){snprintf(names[i],sizeof names[i],"%s %03u",labels[i%(sizeof labels/sizeof labels[0])],i+1);unsigned a=i%A;bool folder=i%7==0;entries[i]=(PlzVisualEntry){names[i],folder?"Virtual folder":"Homebrew",colors[a],folder?"F":"",i%9==0,folder||i%11==0?NULL:art[a],W,W,folder?1u:0u};}
}
static uint64_t now(void){struct timespec t;assert(!clock_gettime(CLOCK_THREAD_CPUTIME_ID,&t));return (uint64_t)t.tv_sec*UINT64_C(1000000000)+(uint64_t)t.tv_nsec;}
static uint64_t checksum(const uint8_t*p,size_t n){uint64_t h=UINT64_C(1469598103934665603);for(size_t i=0;i<n;i++)h=(h^p[i])*UINT64_C(1099511628211);return h;}
static uint64_t wall_now(void){struct timespec t;assert(!clock_gettime(CLOCK_MONOTONIC,&t));return (uint64_t)t.tv_sec*UINT64_C(1000000000)+(uint64_t)t.tv_nsec;}
static void render(PlzRaster*r,const PlzPaint*p,const PlzMenuLayout*l,bool defer){
 if(defer)plz_raster_begin_menu(r,0x141d2a);else plz_raster_clear(r,0x141d2a);
 plz_menu_paint_status(l,NULL,entries,N,p,"21:05","Fri Jan 1","Battery 78%");
 if(defer)plz_raster_finish_menu(r);
}
int main(void){
 fixtures();for(size_t i=0;i<sizeof wall;i++)wall[i]=i%4==3?255:(uint8_t)(i*13+i/411);PlzHomeToolbar toolbar;plz_home_toolbar_defaults(&toolbar);
 const int w=1920,h=1080;const size_t bytes=(size_t)w*h*4;uint8_t*a=malloc(bytes),*b=malloc(bytes);assert(a&&b);PlzRaster r[2];assert(plz_raster_init(&r[0],a,(size_t)w*4,w,h)&&plz_raster_init(&r[1],b,(size_t)w*4,w,h));PlzPaint p[2]={plz_raster_paint(&r[0]),plz_raster_paint(&r[1])};
#ifdef PLZ_RASTER_PARALLEL
 PlzRasterWorker*worker=plz_raster_worker_open();assert(worker);plz_raster_set_worker(&r[0],worker);plz_raster_set_worker(&r[1],worker);puts("Worker enabled (host pthread)");
#else
 puts("Serial native-compatible raster");
#endif
 const unsigned runs=18;uint64_t total[2]={0},wall_total[2]={0};unsigned frames=0;
 for(unsigned bg=0;bg<2;bg++)for(unsigned st=0;st<PLZ_STYLE_COUNT;st++)for(unsigned high=0;high<2;high++){
  PlzMenuLayout l;assert(plz_menu_layout((PlzStyle)st,N,53,&l));PlzToolbarPresentation t;plz_home_toolbar_present(&toolbar,(PlzStyle)st,NULL,&t);plz_home_toolbar_fit(&t,&l);l.toolbar=&t;l.category="Home / All applications";if(bg){l.background_rgba=wall;l.background_w=w;l.background_h=h;}if(high)plz_menu_apply_accessibility(&l,140,125,120,150,true,true);
  render(&r[0],&p[0],&l,false);render(&r[1],&p[1],&l,true);assert(!memcmp(a,b,bytes));uint64_t before=checksum(a,bytes),cpu[2]={0},elapsed[2]={0};
  for(unsigned i=0;i<runs;i++){
   /* Alternate execution order AND buffer identity, comparing exact RGBA
    * outside timing. Includes focus changes across real menu layouts. */
   l.dock_focus=(i%3)==1;l.dock_selected=i%t.count;
   for(unsigned j=0;j<2;j++){unsigned defer=(i+j)%2,k=(i/2+j)%2;uint64_t wt=wall_now(),ct=now();render(&r[k],&p[k],&l,defer!=0);cpu[defer]+=now()-ct;elapsed[defer]+=wall_now()-wt;}
   assert(!memcmp(a,b,bytes));
  }
  total[0]+=cpu[0];total[1]+=cpu[1];wall_total[0]+=elapsed[0];wall_total[1]+=elapsed[1];frames+=runs;
  printf("style %u high %u wallpaper %u caller CPU old %.3f new %.3f ms wall old %.3f new %.3f ms hash %016llx\n",st,high,bg,(double)cpu[0]/runs/1e6,(double)cpu[1]/runs/1e6,(double)elapsed[0]/runs/1e6,(double)elapsed[1]/runs/1e6,(unsigned long long)before);
 }
 printf("TOTAL %u paired 1080p frames CPU old %.3f new %.3f ms wall old %.3f new %.3f ms (all exact)\n",frames,(double)total[0]/frames/1e6,(double)total[1]/frames/1e6,(double)wall_total[0]/frames/1e6,(double)wall_total[1]/frames/1e6);
#ifdef PLZ_RASTER_PARALLEL
 PlzRasterWorkerStats stats=plz_raster_worker_stats(worker);assert(stats.submitted&&stats.submitted==stats.completed);printf("Worker completed %llu row jobs\n",(unsigned long long)stats.completed);plz_raster_worker_close(worker);
#endif
 free(a);free(b);return 0;
}
