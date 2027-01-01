/* SPDX-License-Identifier: ISC */
#include "menu_view.h"
#include <stdio.h>
#include <string.h>
#define C(r,g,b) ((uint32_t)(((r)<<16)|((g)<<8)|(b)))
typedef struct {unsigned cols,rows;PlzRect grid,info,actions;} Geometry;
static const Geometry geometry[PLZ_STYLE_COUNT]={
 {4,3,{104,82,1072,450},{370,544,540,80},{32,610,1216,80}},
 {6,2,{108,335,1064,246},{112,24,1056,276},{110,604,1060,82}},
 {6,3,{186,126,908,426},{210,566,860,60},{20,26,1160,76}},
 {5,3,{142,108,996,445},{300,24,680,68},{170,570,940,115}},
 {5,1,{56,178,1168,260},{72,112,1136,55},{286,508,708,130}},
 {4,2,{48,151,876,448},{950,151,280,448},{42,616,1196,78}}
};
static const uint32_t defaults[PLZ_STYLE_COUNT][PLZ_COLOR_COUNT]={
 {0xf6f7fa,0xffffff,0x263e50,0x25a8db,0x6d8294},
 {0xc4c9c4,0xf5f8ee,0x22302a,0x497e69,0x5e7065},
 {0xe8ecf1,0xffffff,0x273b4a,0x38b4af,0x6a8192},
 {0xe9f7fc,0xffffff,0x214158,0x19a6cf,0x58758b},
 {0x242528,0x34363b,0xf5f6f7,0x19d0c3,0xa8aab1},
 {0x151b26,0x242f42,0xf4f7ff,0x55c5ff,0x91a3bd}
};
const char *plz_style_name(PlzStyle s){static const char*n[]={"Wii Channels","Nintendo DS","Nintendo 3DS","Wii U Plaza","Nintendo Switch","Nintendo Switch 2"};return (unsigned)s<PLZ_STYLE_COUNT?n[s]:"Invalid style";}
static int hexval(char x){if(x>='0'&&x<='9')return x-'0';if(x>='a'&&x<='f')return x-'a'+10;if(x>='A'&&x<='F')return x-'A'+10;return -1;}
bool plz_custom_color_set(PlzCustomColors*c,PlzColorSlot slot,const char*hex){
 if(!c||(unsigned)slot>=PLZ_COLOR_COUNT||!hex||strlen(hex)!=7||hex[0]!='#')return false;
 uint32_t color=0;for(int i=1;i<7;i++){int v=hexval(hex[i]);if(v<0)return false;color=(color<<4)|(unsigned)v;}
 c->color[slot]=color;c->mask|=1u<<slot;return true;
}
void plz_custom_color_clear(PlzCustomColors*c,PlzColorSlot s){if(c&&(unsigned)s<PLZ_COLOR_COUNT)c->mask&=~(1u<<s);}
uint32_t plz_theme_color(PlzStyle s,const PlzCustomColors*c,PlzColorSlot slot){
 if((unsigned)s>=PLZ_STYLE_COUNT||(unsigned)slot>=PLZ_COLOR_COUNT)return 0;
 return c&&(c->mask&(1u<<slot))?c->color[slot]&0xffffff:defaults[s][slot];
}
static PlzRect cell(PlzRect grid,unsigned cols,unsigned rows,unsigned i,int gap){
 int cw=grid.w/(int)cols,ch=grid.h/(int)rows;
 return (PlzRect){grid.x+(int)(i%cols)*cw+gap,grid.y+(int)(i/cols)*ch+gap,cw-2*gap,ch-2*gap};
}
bool plz_menu_layout(PlzStyle s,size_t count,size_t selected,PlzMenuLayout*l){
 if((unsigned)s>=PLZ_STYLE_COUNT||!l||count>4096)return false;
 const Geometry*g=&geometry[s];memset(l,0,sizeof*l);l->style=s;l->cols=g->cols;l->rows=g->rows;l->capacity=g->cols*g->rows;l->grid=g->grid;l->info=g->info;l->actions=g->actions;
 l->selected=count?(selected<count?selected:count-1):0;l->start=(l->selected/l->capacity)*l->capacity;
 l->visible=(unsigned)((count-l->start)<l->capacity?count-l->start:l->capacity);l->page=(unsigned)(l->start/l->capacity);l->pages=count?(unsigned)((count-1)/l->capacity+1):1;
 for(unsigned i=0;i<l->capacity;i++)l->tiles[i]=cell(g->grid,g->cols,g->rows,i,s==PLZ_3DS?8:s==PLZ_SWITCH?8:s==PLZ_DS?7:10);
 return true;
}
size_t plz_menu_move(PlzStyle s,size_t count,size_t selected,int dx,int dy,int page){
 PlzMenuLayout l;if(!count||!plz_menu_layout(s,count,selected,&l))return 0;
 int64_t n=(int64_t)l.selected;
 if(page)n+=(int64_t)(page<0?-1:1)*l.capacity;
 else if(s==PLZ_DS){int col=(int)(l.selected%l.cols),row=(int)((l.selected-l.start)/l.cols);
  if(dx<0&&col>0)col--;
  if(dx>0&&col<(int)l.cols-1)col++;
  if(dy<0&&row>0)row--;
  if(dy>0&&row<(int)l.rows-1)row++;
  n=(int64_t)l.start+row*l.cols+col;
 }else if(s==PLZ_SWITCH){n+=dx<0?-1:dx>0?1:0; /* carousel, vertical focus handled by view controller */}
 else{n+=dx<0?-1:dx>0?1:0;n+=(dy<0?-1:dy>0?1:0)*(int64_t)l.cols;}
 if(n<0)return 0;
 if((uint64_t)n>=count)return count-1;
 return(size_t)n;
}
bool plz_menu_touch(const PlzMenuLayout*l,int x,int y,int w,int h,size_t*entry){
 if(!l||!entry||w<=0||h<=0)return false;
 int64_t vw=w,vh=h;
 if(vw*PLZ_VIEW_H>vh*PLZ_VIEW_W)vw=vh*PLZ_VIEW_W/PLZ_VIEW_H;else vh=vw*PLZ_VIEW_H/PLZ_VIEW_W;
 int64_t ox=(w-vw)/2,oy=(h-vh)/2;if(!vw||!vh||x<ox||y<oy||x>=ox+vw||y>=oy+vh)return false;
 int px=(int)(((int64_t)x-ox)*PLZ_VIEW_W/vw),py=(int)(((int64_t)y-oy)*PLZ_VIEW_H/vh);
 for(unsigned i=0;i<l->visible;i++){PlzRect r=l->tiles[i];if(px>=r.x&&px<r.x+r.w&&py>=r.y&&py<r.y+r.h){*entry=l->start+i;return true;}}
 return false;
}
static uint32_t blend(uint32_t a,uint32_t b,unsigned mix){unsigned v=0;for(unsigned i=0;i<3;i++){unsigned n=((a>>(8*i)&255u)*(255-mix)+(b>>(8*i)&255u)*mix)/255;v|=n<<(8*i);}return v;}
static void R(const PlzPaint*p,int x,int y,int w,int h,int radius,uint32_t c){if(w>0&&h>0)p->rect(p->ctx,(PlzRect){x,y,w,h},radius,c);}
static void T(const PlzPaint*p,int x,int y,int w,int h,int size,uint32_t c,PlzTextAlign a,const char*label){if(w>0&&h>0)p->text(p->ctx,(PlzRect){x,y,w,h},size,c,a,label?label:"");}
static void chip(const PlzPaint*p,int x,int y,int w,const char*s,uint32_t surf,uint32_t text,int r){R(p,x,y,w,42,r,surf);T(p,x,y,w,42,18,text,PLZ_TEXT_CENTER,s);}
static void draw_icon(const PlzPaint*p,PlzRect r,const PlzVisualEntry*e,int radius,uint32_t muted){
 uint32_t base=e?e->icon_color:muted;R(p,r.x,r.y,r.w,r.h,radius,base);
 /* Original abstract application monogram, no console or protected artwork. */
 R(p,r.x+r.w/9,r.y+r.h/9,r.w*7/9,r.h*7/9,radius/2,blend(base,0xffffff,26));
 T(p,r.x,r.y,r.w,r.h,r.h*48/100,0xffffff,PLZ_TEXT_CENTER,e?e->symbol:"");
}
void plz_menu_paint(const PlzMenuLayout*l,const PlzCustomColors*c,const PlzVisualEntry*e,size_t count,const PlzPaint*p){
 if(!l||!p||!p->rect||!p->text||(unsigned)l->style>=PLZ_STYLE_COUNT)return;
 PlzStyle s=l->style;uint32_t bg=plz_theme_color(s,c,PLZ_BG),card=plz_theme_color(s,c,PLZ_SURFACE),txt=plz_theme_color(s,c,PLZ_TEXT),accent=plz_theme_color(s,c,PLZ_ACCENT),muted=plz_theme_color(s,c,PLZ_MUTED),line=blend(card,muted,65);
 const PlzVisualEntry*sel=e&&l->selected<count?&e[l->selected]:NULL;const char*title=sel?sel->name:"No applications";
 char page[64];snprintf(page,sizeof page,"PAGE %u / %u",l->page+1,l->pages);
 R(p,0,0,1280,720,0,bg);
 if(s==PLZ_WII){
  for(int y=0;y<540;y+=5)R(p,0,y,1280,1,0,blend(bg,muted,16));
  T(p,105,19,600,42,26,txt,PLZ_TEXT_LEFT,"Plaza Channels");T(p,850,19,320,42,18,muted,PLZ_TEXT_RIGHT,page);
  R(p,0,534,1280,186,35,accent);R(p,0,542,1280,178,34,card);
  T(p,380,550,520,48,34,txt,PLZ_TEXT_CENTER,title);
  T(p,330,595,620,28,17,muted,PLZ_TEXT_CENTER,"CHANNELS   •   APPLICATION LIBRARY");
  chip(p,46,626,156,"L   Settings",bg,txt,21);chip(p,242,626,156,"R   Library",bg,txt,21);chip(p,882,626,156,"Y   Options",bg,txt,21);chip(p,1078,626,156,"A   Start",accent,card,21);
 }else if(s==PLZ_DS){
  R(p,92,12,1096,304,0,muted);R(p,102,22,1076,284,0,card);
  R(p,104,320,1072,285,0,muted);R(p,114,330,1052,265,0,card);
  for(int y=28;y<303;y+=6)R(p,112,y,1056,1,0,blend(card,bg,100));
  if(sel)draw_icon(p,(PlzRect){141,49,220,220},sel,0,muted);
  T(p,394,47,736,32,18,accent,PLZ_TEXT_LEFT,"SOFTWARE INFORMATION");T(p,394,92,736,65,41,txt,PLZ_TEXT_LEFT,title);
  T(p,394,164,730,40,22,muted,PLZ_TEXT_LEFT,sel?sel->kind:"Library empty");T(p,394,225,730,32,18,txt,PLZ_TEXT_LEFT,"Touch-screen library below");
  chip(p,120,626,170,"L  SETUP",card,txt,0);chip(p,324,626,170,"R  LIBRARY",card,txt,0);T(p,500,626,280,42,18,txt,PLZ_TEXT_CENTER,page);chip(p,786,626,170,"Y  OPTIONS",card,txt,0);chip(p,990,626,170,"A  OPEN",accent,card,0);
 }else if(s==PLZ_3DS){
  R(p,30,22,1220,84,18,card);chip(p,44,41,132,"Settings",bg,txt,15);chip(p,192,41,132,"Folders",bg,txt,15);chip(p,340,41,132,"Themes",bg,txt,15);
  T(p,520,34,680,44,28,txt,PLZ_TEXT_RIGHT,title);T(p,520,77,680,23,15,muted,PLZ_TEXT_RIGHT,page);
  R(p,160,113,960,452,20,blend(bg,muted,50));R(p,169,121,942,436,17,blend(bg,card,125));
  for(int y=132;y<550;y+=18)R(p,185,y,910,1,0,blend(bg,card,180));
  R(p,208,572,864,63,18,card);T(p,220,572,840,63,25,txt,PLZ_TEXT_CENTER,title);
  chip(p,36,653,190,"B  Back",card,txt,15);chip(p,1054,653,190,"A  Open",accent,card,15);T(p,300,653,680,42,17,muted,PLZ_TEXT_CENTER,"X  Favourite     Y  Options     ZL / ZR  Page");
 }else if(s==PLZ_WII_U){
  R(p,0,0,1280,720,0,bg);for(int i=0;i<5;i++)R(p,50+255*i,100+33*(i%2),190,190,95,blend(bg,card,125));
  R(p,33,23,68,68,19,accent);T(p,33,23,68,68,33,card,PLZ_TEXT_CENTER,"P");T(p,117,25,200,60,25,txt,PLZ_TEXT_LEFT,"Plaza");
  R(p,324,24,632,68,27,card);T(p,335,24,610,68,29,txt,PLZ_TEXT_CENTER,title);T(p,1010,38,235,40,18,muted,PLZ_TEXT_RIGHT,page);
  R(p,174,573,932,114,30,blend(accent,muted,65));R(p,179,579,922,102,25,card);
  const char*names[]={"Settings","Library","Folders","Favourites","Options"};for(int i=0;i<5;i++){int x=212+i*180;R(p,x,590,164,50,16,blend(bg,card,125));T(p,x,590,164,50,19,txt,PLZ_TEXT_CENTER,names[i]);}
  T(p,190,643,900,31,16,muted,PLZ_TEXT_CENTER,"L / R navigation     •     A open     •     X favourite");
 }else if(s==PLZ_SWITCH){
  R(p,48,24,62,62,31,accent);T(p,48,24,62,62,32,card,PLZ_TEXT_CENTER,"P");T(p,126,24,380,62,26,txt,PLZ_TEXT_LEFT,"PlazaNX2");T(p,818,34,400,44,20,muted,PLZ_TEXT_RIGHT,page);
  T(p,65,112,1150,55,33,accent,PLZ_TEXT_LEFT,title);
  const char*names[]={"Library","Folders","Settings","Themes","Options"};for(int i=0;i<5;i++){int x=298+143*i;R(p,x,510,108,108,54,card);T(p,x,510,108,108,45,accent,PLZ_TEXT_CENTER,(const char*[]){"L","+","S","T","Y"}[i]);T(p,x-10,623,128,26,17,txt,PLZ_TEXT_CENTER,names[i]);}
  R(p,46,660,1188,1,0,muted);T(p,50,670,1180,37,18,txt,PLZ_TEXT_RIGHT,"B  Back       A  Open");
 }else{
  R(p,24,22,1232,104,24,card);R(p,46,42,64,64,19,accent);T(p,46,42,64,64,33,bg,PLZ_TEXT_CENTER,"P");
  T(p,128,39,570,32,25,txt,PLZ_TEXT_LEFT,"Plaza-NX2");T(p,128,80,600,24,17,muted,PLZ_TEXT_LEFT,"APPLICATIONS   /   HOME");
  chip(p,896,52,158,"Library",bg,txt,17);chip(p,1063,52,168,"Settings",accent,bg,17);
  R(p,950,151,280,448,24,card);if(sel)draw_icon(p,(PlzRect){979,179,222,210},sel,19,muted);
  T(p,968,402,245,65,27,txt,PLZ_TEXT_CENTER,title);T(p,968,473,245,32,17,muted,PLZ_TEXT_CENTER,sel?sel->kind:"Library empty");
  chip(p,976,529,228,"A  Open",accent,bg,18);
  R(p,42,616,1196,78,22,card);T(p,66,623,440,64,18,muted,PLZ_TEXT_LEFT,page);T(p,500,623,708,64,19,txt,PLZ_TEXT_RIGHT,"X  Favourite    Y  Options    B  Back");
 }
 for(unsigned i=0;i<l->capacity;i++){
  if(s==PLZ_SWITCH&&i>=l->visible)continue;
  PlzRect r=l->tiles[i];const PlzVisualEntry*en=e&&l->start+i<count?&e[l->start+i]:NULL;bool active=en&&l->start+i==l->selected;
  int radius=s==PLZ_DS?0:s==PLZ_SWITCH?3:s==PLZ_SWITCH_2?16:s==PLZ_WII?18:s==PLZ_WII_U?23:12;
  if(s==PLZ_WII||s==PLZ_WII_U||s==PLZ_3DS)R(p,r.x,r.y+4,r.w,r.h,radius,blend(bg,muted,72));
  R(p,r.x,r.y,r.w,r.h,radius,active?accent:line);
  int b=active?5:2;R(p,r.x+b,r.y+b,r.w-2*b,r.h-2*b,radius>2?radius-2:0,en?card:blend(bg,card,125));
  if(!en)continue;
  if(s==PLZ_WII){int d=r.h-30;draw_icon(p,(PlzRect){r.x+15,r.y+15,d,d},en,15,muted);T(p,r.x+d+24,r.y+8,r.w-d-36,r.h-16,20,txt,PLZ_TEXT_LEFT,en->name);}
  else if(s==PLZ_SWITCH){draw_icon(p,(PlzRect){r.x+b+5,r.y+b+5,r.w-2*b-10,r.h-2*b-10},en,0,muted);}
  else {int label=s==PLZ_SWITCH_2?35:25;int d=r.h-label-17;if(d>r.w-18)d=r.w-18;draw_icon(p,(PlzRect){r.x+(r.w-d)/2,r.y+7,d,d},en,s==PLZ_DS?0:s==PLZ_SWITCH_2?14:12,muted);T(p,r.x+6,r.y+r.h-label-2,r.w-12,label, s==PLZ_SWITCH_2?18:16,txt,PLZ_TEXT_CENTER,en->name);}
  if(en->favourite)T(p,r.x+8,r.y+6,30,27,19,accent,PLZ_TEXT_CENTER,"*");
 }
}
