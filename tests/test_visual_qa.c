/* SPDX-License-Identifier: ISC */
#include "menu_view.h"
#include "home_toolbar.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static bool within(PlzRect a,PlzRect b){return a.w>0&&a.h>0&&a.x>=b.x&&a.y>=b.y&&a.x+a.w<=b.x+b.w&&a.y+a.h<=b.y+b.h;}
static bool apart(PlzRect a,PlzRect b){return a.x>=b.x+b.w||a.y>=b.y+b.h||b.x>=a.x+a.w||b.y>=a.y+a.h;}
typedef struct {PlzMenuLayout*l;bool page,focus;unsigned labels;} Trace;
static void rect(void*c,PlzRect r,int radius,uint32_t color){(void)c;(void)radius;(void)color;assert(within(r,(PlzRect){0,0,1280,720}));}
static void txt(void*c,PlzRect r,int px,uint32_t color,PlzTextAlign a,const char*s){(void)color;(void)a;Trace*t=c;assert(within(r,(PlzRect){0,0,1280,720})&&px>0&&px<=r.h);
 if(!strncmp(s,"Items ",6)||!strncmp(s,"Page ",5)){assert(strlen(s)*(unsigned)px*65u<=(unsigned)r.w*100u+150u);t->page=true;}
 if(!strcmp(s,"Long shortcut name")){if(r.w>1000)t->focus=true;else{assert(t->l->toolbar&&within(r,t->l->toolbar->slot[0].rect));t->labels++;}}
 if(!strcmp(s,"Test dock")){bool found=false;for(unsigned i=1;i<t->l->toolbar->count;i++)if(within(r,t->l->toolbar->slot[i].rect))found=true;assert(found);t->labels++;}
}
int main(void){
 static PlzVisualEntry e[500];for(unsigned i=0;i<500;i++)e[i]=(PlzVisualEntry){"長い名前のフォルダ 日本語ゲームコレクション","Virtual folder",0x497db0,"F",false,NULL,0,0,1};
 const size_t counts[]={1,10,50,100,500};unsigned cases=0,previews=0;
 for(unsigned st=0;st<PLZ_STYLE_COUNT;st++)for(unsigned n=0;n<5;n++)for(unsigned large=0;large<2;large++)for(unsigned i=0;i<counts[n];i++){
  PlzMenuLayout l;assert(plz_menu_layout((PlzStyle)st,counts[n],i,&l));
  if(large)plz_menu_apply_accessibility(&l,140,125,120,150,true,true);
  PlzHomeToolbar tb;plz_home_toolbar_defaults(&tb);PlzToolbarPresentation t;plz_home_toolbar_present(&tb,(PlzStyle)st,NULL,&t);t.count=plz_home_toolbar_capacity((PlzStyle)st);
  for(unsigned j=0;j<t.count;j++){t.slot[j].available=true;t.slot[j].icon=PLZ_SYS_LIBRARY;strcpy(t.slot[j].label,j?"Test dock":"Long shortcut name");}
  plz_home_toolbar_fit(&t,&l);l.toolbar=&t;l.dock_focus=true;l.dock_selected=0;
  if(i==counts[n]-1){Trace trace={.l=&l};PlzPaint paint={rect,txt,&trace,NULL};plz_menu_paint_status(&l,NULL,e,counts[n],&paint,"21:05","Fri Jan 1","Battery 78%");assert(trace.page&&trace.labels==t.count);if(st>=PLZ_SWITCH)assert(trace.focus);}
  for(unsigned k=0;k<l.visible;k++){PlzRect tile=plz_menu_visual_tile_rect(&l,k);PlzFolderDecorations d;assert(plz_menu_folder_decorations(&l,k,4352,&d));assert(within(d.badge,tile));
   if(st==PLZ_DS&&l.ds_asymmetric){int icon=large?tile.h-20:tile.h-26;int text_x=tile.x+icon+24;assert(d.badge.x+d.badge.w<text_x);for(unsigned j=0;j<4;j++)if(d.preview[j].w)assert(d.preview[j].x+d.preview[j].w<text_x);}
   for(unsigned j=0;j<4;j++)if(d.preview[j].w){assert(within(d.preview[j],tile)&&apart(d.badge,d.preview[j]));for(unsigned k2=0;k2<j;k2++)assert(apart(d.preview[j],d.preview[k2]));if(st==PLZ_WII||st==PLZ_3DS||st==PLZ_WII_U)assert(d.preview[j].y+d.preview[j].h<=tile.y+tile.h-27);previews++;}
   cases++;
  }
 }
 printf("PASS %u real menu layouts / folder badge cases, %u non-overlapping thumbnail cases, page numbers and toolbar bounds incl 140%% text\n",cases,previews);
}
