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
int main(void){
 fixtures();for(size_t i=0;i<sizeof wall;i++)wall[i]=i%4==3?255:(uint8_t)(i*13+i/411);PlzHomeToolbar toolbar;plz_home_toolbar_defaults(&toolbar);
 const int w=1920,h=1080;const size_t bytes=(size_t)w*h*4;uint8_t*p=malloc(bytes);assert(p);PlzRaster r;assert(plz_raster_init(&r,p,(size_t)w*4,w,h));PlzPaint paint=plz_raster_paint(&r);
 const unsigned runs=32;
 for(unsigned st=0;st<PLZ_STYLE_COUNT;st++)for(unsigned high=0;high<2;high++){
  PlzMenuLayout l;assert(plz_menu_layout((PlzStyle)st,N,53,&l));PlzToolbarPresentation t;plz_home_toolbar_present(&toolbar,(PlzStyle)st,NULL,&t);plz_home_toolbar_fit(&t,&l);l.toolbar=&t;l.category="Home / All applications";l.background_rgba=wall;l.background_w=w;l.background_h=h;if(high)plz_menu_apply_accessibility(&l,140,125,120,150,true,true);
  plz_raster_clear(&r,0x141d2a);plz_menu_paint_status(&l,NULL,entries,N,&paint,"21:05","Fri Jan 1","Battery 78%");uint64_t before=checksum(p,bytes);
  uint64_t start=now();for(unsigned i=0;i<runs;i++){plz_raster_clear(&r,0x141d2a);plz_menu_paint_status(&l,NULL,entries,N,&paint,"21:05","Fri Jan 1","Battery 78%");}uint64_t end=now();assert(checksum(p,bytes)==before);
  printf("style %u high %u caller CPU %.3f ms hash %016llx\n",st,high,(double)(end-start)/(runs*1e6),(unsigned long long)before);
 }
 uint64_t start=now();for(unsigned i=0;i<runs;i++){PlzStyle st=(PlzStyle)(i%PLZ_STYLE_COUNT);PlzMenuLayout l;assert(plz_menu_layout(st,N,53+i,&l));PlzToolbarPresentation t;plz_home_toolbar_present(&toolbar,st,NULL,&t);plz_home_toolbar_fit(&t,&l);l.toolbar=&t;l.background_rgba=wall;l.background_w=w;l.background_h=h;plz_raster_clear(&r,0x141d2a);plz_menu_paint_status(&l,NULL,entries,N,&paint,"21:05","Fri Jan 1","Battery 78%");}printf("tabs %u caller CPU %.3f ms/frame\n",runs,(double)(now()-start)/(runs*1e6));free(p);
}
