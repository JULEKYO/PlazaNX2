/* SPDX-License-Identifier: ISC
 * Actual native-compatible software raster, synthetic sample app art only. */
#define _POSIX_C_SOURCE 200809L
#include "raster.h"
#include "home_toolbar.h"
#include "accessibility.h"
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
 for(unsigned i=0;i<N;i++){snprintf(names[i],sizeof names[i],"%s %03u",i%7==0?"長い名前のフォルダ 日本語ゲームコレクション":i%3==0?"Zażółć gęślą jaźń – extraordinarily long application":labels[i%(sizeof labels/sizeof labels[0])],i+1);unsigned a=i%A;bool folder=i%7==0;entries[i]=(PlzVisualEntry){names[i],folder?"Virtual folder":"Homebrew",colors[a],folder?"F":"",i%9==0,folder||i%11==0?NULL:art[a],W,W,folder?1u:0u};}
}
static void save(const uint8_t*p,int w,int h,const char*dir,unsigned s,unsigned count,unsigned large){char path[512];assert(snprintf(path,sizeof path,"%s/style-%u-count-%u-large-%u.ppm",dir,s,count,large)>0);FILE*f=fopen(path,"wb");assert(f);fprintf(f,"P6\n%d %d\n255\n",w,h);for(size_t i=0;i<(size_t)w*h;i++)assert(fwrite(p+i*4,1,3,f)==3);assert(!fclose(f));}
int main(int argc,char**argv){
 if(argc!=2)return 2;
 fixtures();PlzHomeToolbar toolbar;plz_home_toolbar_defaults(&toolbar);
 unsigned count[]={1,10,50,100,500};int w=1280,h=720;uint8_t*p=malloc((size_t)w*h*4);assert(p);PlzRaster r;assert(plz_raster_init(&r,p,(size_t)w*4,w,h));PlzPaint paint=plz_raster_paint(&r);
 for(unsigned s=0;s<PLZ_STYLE_COUNT;s++)for(unsigned n=0;n<5;n++)for(unsigned large=0;large<2;large++){
  size_t selected=((count[n]-1)/7)*7;PlzMenuLayout l;assert(plz_menu_layout((PlzStyle)s,count[n],selected,&l));
  PlzToolbarPresentation t;plz_home_toolbar_present(&toolbar,(PlzStyle)s,NULL,&t);
  if(large){t.count=plz_home_toolbar_capacity((PlzStyle)s);for(unsigned j=0;j<t.count;j++){t.slot[j].available=j!=1;t.slot[j].icon=(PlzSystemIcon)(j%PLZ_SYS_ICON_COUNT);snprintf(t.slot[j].label,sizeof t.slot[j].label,"%s",j==1?"Unavailable app":j==0?"長い名前のショートカット":j==2?"Favourites":j==3?"Music Player":"Tools");}plz_menu_apply_accessibility(&l,140,125,120,150,true,true);}
  plz_home_toolbar_fit(&t,&l);l.toolbar=&t;l.category="Home > 長い名前のフォルダ — 500 applications";l.footer_hint_text="A Open   X Favourite   Y Options   + Settings"; 
  PlzCustomColors pal={0};PlzAccessibility acc=plz_accessibility_defaults();acc.high_contrast=large!=0;plz_accessibility_effective_palette((PlzStyle)s,NULL,&acc,&pal);
  plz_raster_clear(&r,0x141d2a);plz_menu_paint_status(&l,&pal,entries,count[n],&paint,"21:05","Fri Jan 1","Battery 78%");
#ifdef PLZ_QA_DECORATIONS
  for(unsigned k=0;k<l.visible;k++)if(entries[l.start+k].folder_shape){PlzFolderDecorations d;if(plz_menu_folder_decorations(&l,k,4352,&d)){paint.rect(paint.ctx,d.badge,7,0x293345);paint.text(paint.ctx,d.badge,12,0xffffff,PLZ_TEXT_CENTER,"4352");for(unsigned j=0;j<4;j++)if(d.preview[j].w)paint.image(paint.ctx,d.preview[j],3,art[j],W,W);}}
#endif
  save(p,w,h,argv[1],s,count[n],large);
 }
 free(p);return 0;
}
