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
static uint8_t art[A][W*W*4];static PlzVisualEntry entries[N];static char names[N][96];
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
static uint64_t now(void){struct timespec t;assert(!clock_gettime(CLOCK_MONOTONIC,&t));return (uint64_t)t.tv_sec*UINT64_C(1000000000)+(uint64_t)t.tv_nsec;}
static uint64_t checksum(const uint8_t*p,size_t n){uint64_t h=UINT64_C(1469598103934665603);for(size_t i=0;i<n;i++)h=(h^p[i])*UINT64_C(1099511628211);return h;}
static void save(const uint8_t*p,int w,int h,const char*dir,unsigned s){char path[512];assert(snprintf(path,sizeof path,"%s/style-%u.ppm",dir,s)>0);FILE*f=fopen(path,"wb");assert(f);fprintf(f,"P6\n%d %d\n255\n",w,h);for(size_t i=0;i<(size_t)w*h;i++)assert(fwrite(p+i*4,1,3,f)==3);assert(!fclose(f));}
int main(int argc,char**argv){
 if(argc!=2)return 2;
 bool bench=!strcmp(argv[1],"--bench");fixtures();PlzHomeToolbar toolbar;plz_home_toolbar_defaults(&toolbar);
 for(unsigned mode=0;mode<(bench?2u:1u);mode++){
  int w=mode?1280:1920,h=mode?720:1080;size_t bytes=(size_t)w*h*4;uint8_t*p=malloc(bytes);assert(p);PlzRaster r;assert(plz_raster_init(&r,p,(size_t)w*4,w,h));PlzPaint paint=plz_raster_paint(&r);
  for(unsigned s=0;s<PLZ_STYLE_COUNT;s++){
   unsigned frames=bench?25:1;uint64_t elapsed=0;
   for(unsigned i=0;i<frames;i++){PlzMenuLayout l;assert(plz_menu_layout((PlzStyle)s,N,53+i,&l));PlzToolbarPresentation t;plz_home_toolbar_present(&toolbar,(PlzStyle)s,NULL,&t);l.toolbar=&t;l.category="All applications";uint64_t start=now();plz_raster_clear(&r,0x141d2a);plz_menu_paint_status(&l,NULL,entries,N,&paint,"21:05","Fri Jan 1","Battery 78%");elapsed+=now()-start;}
   printf("%dx%d style %u mean %.3f ms hash %016llx\n",w,h,s,(double)elapsed/(frames*1e6),(unsigned long long)checksum(p,bytes));
   if(!bench)save(p,w,h,argv[1],s);
  }
  if(!bench){PlzMenuLayout l;assert(plz_menu_layout(PLZ_SWITCH_2,N,53,&l));PlzToolbarPresentation t;plz_home_toolbar_present(&toolbar,PLZ_SWITCH_2,NULL,&t);l.toolbar=&t;plz_menu_apply_accessibility(&l,140,125,120,150,true,true);PlzCustomColors pal={0};plz_custom_color_set(&pal,PLZ_BG,"#10141C");plz_custom_color_set(&pal,PLZ_SURFACE,"#263147");plz_custom_color_set(&pal,PLZ_TEXT,"#FFFFFF");plz_custom_color_set(&pal,PLZ_ACCENT,"#FFCA55");plz_custom_color_set(&pal,PLZ_MUTED,"#F1F4F7");plz_raster_clear(&r,0x141d2a);plz_menu_paint_status(&l,&pal,entries,N,&paint,"21:05","Fri Jan 1","Battery 78%");save(p,w,h,argv[1],6);}
  free(p);
 }
 return 0;
}
