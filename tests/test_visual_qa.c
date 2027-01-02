/* SPDX-License-Identifier: ISC */
#include "menu_view.h"
#include "home_toolbar.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static bool within(PlzRect a,PlzRect b){return a.w>0&&a.h>0&&a.x>=b.x&&a.y>=b.y&&a.x+a.w<=b.x+b.w&&a.y+a.h<=b.y+b.h;}
static bool apart(PlzRect a,PlzRect b){return a.x>=b.x+b.w||a.y>=b.y+b.h||b.x>=a.x+a.w||b.y>=a.y+a.h;}
#include "plaza_font.inc"
typedef struct {char reported[PLZ_TOOLBAR_LABEL_CAP];PlzRect glyphs[2],boxes[2];unsigned lines;} DockLabel;
typedef struct {PlzMenuLayout*l;bool page,focus;DockLabel label[PLZ_TOOLBAR_MAX];} Trace;
static void rect(void*c,PlzRect r,int radius,uint32_t color){(void)c;(void)radius;(void)color;assert(within(r,(PlzRect){0,0,1280,720}));}
/* Same logical metrics as the actual CPU/GPU Plaza Sans painter: this
 * fixture's ASCII words must fit without any clipped glyph or ellipsis.
 * Compare occupied glyph area, not harmless padding of caption boxes. */
static PlzRect exact_ascii_glyphs(PlzRect r,int size,const char*s){
 int max_size=r.h*PLZ_FONT_SIZE/(PLZ_FONT_ASCENT+PLZ_FONT_DESCENT);if(max_size<1)max_size=1;if(size>max_size)size=max_size;
 int width=0;for(const unsigned char*c=(const unsigned char*)s;*c;c++){assert(*c>=32&&*c<127);const PlzGlyph*g=&plz_glyphs[*c-32];assert(g->cp==*c);int adv=(g->advance64*size+g->em*32)/(g->em*64);if(g->advance64)width+=adv>0?adv:1;}
 assert(width>0&&width<=r.w);
 int pen=r.x+(r.w-width)/2,line=(PLZ_FONT_ASCENT+PLZ_FONT_DESCENT)*size/PLZ_FONT_SIZE;
 int baseline=r.y+(r.h-line)/2+PLZ_FONT_ASCENT*size/PLZ_FONT_SIZE;
 int left=r.x+r.w,top=r.y+r.h,right=r.x,bottom=r.y;
 for(const unsigned char*c=(const unsigned char*)s;*c;c++){const PlzGlyph*g=&plz_glyphs[*c-32];if(g->w&&g->h){int w=(g->w*size+g->em/2)/g->em,h=(g->h*size+g->em/2)/g->em;if(w<1)w=1;if(h<1)h=1;int x=pen+g->x*size/g->em,y=baseline+g->y*size/g->em;if(x<left)left=x;if(y<top)top=y;if(x+w>right)right=x+w;if(y+h>bottom)bottom=y+h;}int adv=(g->advance64*size+g->em*32)/(g->em*64);if(g->advance64)pen+=adv>0?adv:1;}
 PlzRect actual={left,top,right-left,bottom-top};assert(within(actual,r));return actual;
}
static void txt(void*c,PlzRect r,int px,uint32_t color,PlzTextAlign a,const char*s){(void)color;Trace*t=c;assert(within(r,(PlzRect){0,0,1280,720})&&px>0&&px<=r.h);
 if(!strncmp(s,"Items ",6)||!strncmp(s,"Page ",5)){assert(strlen(s)*(unsigned)px*65u<=(unsigned)r.w*100u+150u);t->page=true;}
 if(!strcmp(s,"Long shortcut name")&&r.w>1000){t->focus=true;return;}
 if(!strcmp(s,"Long shortcut name")||!strcmp(s,"Long shortcut")||!strcmp(s,"name")||!strcmp(s,"Test dock")){
  assert(t->l->toolbar);unsigned slot=t->l->toolbar->count;
  for(unsigned i=0;i<t->l->toolbar->count;i++)if(within(r,t->l->toolbar->slot[i].rect)){assert(slot==t->l->toolbar->count);slot=i;}
  assert(slot<t->l->toolbar->count);
  DockLabel*d=&t->label[slot];bool modern=t->l->style==PLZ_SWITCH_2&&!t->l->custom;
  assert(d->lines<(modern?2u:1u));size_t used=strlen(d->reported),len=strlen(s);assert(used+len+2<=sizeof d->reported);
  if(used)d->reported[used++]=' ';
  memcpy(d->reported+used,s,len+1);
  if(modern){assert(a==PLZ_TEXT_CENTER);PlzRect actual=exact_ascii_glyphs(r,px,s);assert(within(actual,t->l->toolbar->slot[slot].rect));if(d->lines)assert(apart(r,d->boxes[0])&&apart(actual,d->glyphs[0])&&actual.y>=d->glyphs[0].y+d->glyphs[0].h);d->glyphs[d->lines]=actual;d->boxes[d->lines]=r;}
  d->lines++;
 }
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
  if(i==counts[n]-1){Trace trace={.l=&l};PlzPaint paint={rect,txt,&trace,NULL};plz_menu_paint_status(&l,NULL,e,counts[n],&paint,"21:05","Fri Jan 1","Battery 78%");assert(trace.page);for(unsigned j=0;j<t.count;j++){DockLabel*d=&trace.label[j];assert(!strcmp(d->reported,t.slot[j].label));assert(d->lines==(st==PLZ_SWITCH_2&&j==0?2u:1u));}if(st>=PLZ_SWITCH)assert(trace.focus);}
  for(unsigned k=0;k<l.visible;k++){PlzRect tile=plz_menu_visual_tile_rect(&l,k);PlzFolderDecorations d;assert(plz_menu_folder_decorations(&l,k,4352,&d));assert(within(d.badge,tile));
   if(st==PLZ_DS&&l.ds_asymmetric){int icon=large?tile.h-20:tile.h-26;int text_x=tile.x+icon+24;assert(d.badge.x+d.badge.w<text_x);for(unsigned j=0;j<4;j++)if(d.preview[j].w)assert(d.preview[j].x+d.preview[j].w<text_x);}
   for(unsigned j=0;j<4;j++)if(d.preview[j].w){assert(within(d.preview[j],tile)&&apart(d.badge,d.preview[j]));for(unsigned k2=0;k2<j;k2++)assert(apart(d.preview[j],d.preview[k2]));if(st==PLZ_WII||st==PLZ_3DS||st==PLZ_WII_U)assert(d.preview[j].y+d.preview[j].h<=tile.y+tile.h-27);previews++;}
   cases++;
  }
 }
 printf("PASS %u real menu layouts / folder badge cases, %u non-overlapping thumbnail cases, page numbers and toolbar bounds incl 140%% text\n",cases,previews);
}
