/* SPDX-License-Identifier: ISC */
#include "menu_view.h"
#include <stdio.h>
#include <string.h>
#define C(r,g,b) ((uint32_t)(((r)<<16)|((g)<<8)|(b)))
typedef struct {unsigned cols,rows;PlzRect grid,info,actions;} Geometry;
static const Geometry geometry[PLZ_STYLE_COUNT]={
 {4,3,{92,40,1096,487},{420,542,440,120},{32,565,1216,114}},
 {2,2,{673,138,540,405},{65,138,540,405},{65,568,1148,100}},
 {6,3,{168,197,944,405},{355,24,570,157},{40,619,1200,85}},
 {5,3,{144,100,992,448},{370,20,540,64},{170,565,940,126}},
 {5,1,{56,175,1168,260},{72,108,1136,54},{286,505,708,140}},
 {6,1,{46,188,1188,198},{70,107,1140,52},{152,505,976,143}}
};
static const uint32_t defaults[PLZ_STYLE_COUNT][PLZ_COLOR_COUNT]={
 {0xf6f7fa,0xffffff,0x263e50,0x25a8db,0x6d8294},
 {0xd5d9de,0xf7f8fb,0x293d53,0x437cae,0x688198},
 {0xe8ecf1,0xffffff,0x273b4a,0x38b4af,0x6a8192},
 {0xe9f7fc,0xffffff,0x214158,0x19a6cf,0x58758b},
 {0x242528,0x34363b,0xf5f6f7,0x19d0c3,0xa8aab1},
 {0xf4f5f7,0xffffff,0x252c39,0x337ce5,0x647287}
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
static bool bounds(PlzRect r,int mw,int mh){
 return r.x>=0&&r.y>=0&&r.w>=mw&&r.h>=mh&&r.x<=PLZ_VIEW_W&&r.y<=PLZ_VIEW_H&&r.w<=PLZ_VIEW_W-r.x&&r.h<=PLZ_VIEW_H-r.y;
}
static bool separate(PlzRect a,PlzRect b){return a.x>=b.x+b.w||b.x>=a.x+a.w||a.y>=b.y+b.h||b.y>=a.y+a.h;}
void plz_layout_defaults(PlzLayoutSpec*s){if(s)*s=(PlzLayoutSpec){false,5,3,8,90,18,14,4,6,3,{65,168,1150,405},{65,72,1150,78},{65,15,1150,44},{65,600,1150,90}};}
bool plz_layout_valid(const PlzLayoutSpec*s){
 if(!s||s->cols<1||s->cols>8||s->rows<1||s->rows>4||s->cols*s->rows>PLZ_VIEW_TILES||s->gap>24||s->icon_scale<30||s->icon_scale>100||s->title_px<12||s->title_px>30||s->corner>35||s->border<1||s->border>8||s->ds3_cols<3||s->ds3_cols>8||s->ds3_rows<2||s->ds3_rows>4||s->ds3_cols*s->ds3_rows>PLZ_VIEW_TILES)return false;
 if(!bounds(s->grid,200,120)||!bounds(s->info,300,55)||!bounds(s->status,300,36)||!bounds(s->actions,300,44))return false;
 PlzRect all[]={s->grid,s->info,s->status,s->actions};for(unsigned i=0;i<4;i++)for(unsigned j=0;j<i;j++)if(!separate(all[i],all[j]))return false;
 int cw=s->grid.w/(int)s->cols-2*(int)s->gap,ch=s->grid.h/(int)s->rows-2*(int)s->gap;
 return cw>=55&&ch>=(int)s->title_px+2*(int)s->border+28;
}
bool plz_menu_layout_config(PlzStyle s,size_t count,size_t selected,const PlzLayoutSpec*spec,PlzMenuLayout*l){
 if((unsigned)s>=PLZ_STYLE_COUNT||!l||count>4096||(spec&&!plz_layout_valid(spec)))return false;
 const Geometry*g=&geometry[s];memset(l,0,sizeof*l);l->style=s;l->cols=g->cols;l->rows=g->rows;l->grid=g->grid;l->info=g->info;l->actions=g->actions;
 if(spec&&spec->enabled){l->custom=true;l->cols=spec->cols;l->rows=spec->rows;l->grid=spec->grid;l->info=spec->info;l->actions=spec->actions;l->status=spec->status;l->icon_scale=spec->icon_scale;l->title_px=spec->title_px;l->corner=spec->corner;l->border=spec->border;}
 else if(spec&&s==PLZ_3DS){l->cols=spec->ds3_cols;l->rows=spec->ds3_rows;}
 l->capacity=l->cols*l->rows;
 l->selected=count?(selected<count?selected:count-1):0;l->start=(l->selected/l->capacity)*l->capacity;
 l->visible=(unsigned)((count-l->start)<l->capacity?count-l->start:l->capacity);l->page=(unsigned)(l->start/l->capacity);l->pages=count?(unsigned)((count-1)/l->capacity+1):1;
 if(s==PLZ_DS&&!l->custom){
  l->tiles[0]=(PlzRect){693,159,500,110};l->tiles[1]=(PlzRect){693,280,245,129};l->tiles[2]=(PlzRect){948,280,245,129};l->tiles[3]=(PlzRect){693,420,500,103};
 }else for(unsigned i=0;i<l->capacity;i++)l->tiles[i]=cell(l->grid,l->cols,l->rows,i,l->custom?(int)spec->gap:s==PLZ_3DS||s==PLZ_SWITCH||s==PLZ_SWITCH_2?8:10);
 return true;
}
bool plz_menu_layout(PlzStyle s,size_t count,size_t selected,PlzMenuLayout*l){return plz_menu_layout_config(s,count,selected,NULL,l);}
size_t plz_menu_move_config(PlzStyle s,size_t count,size_t selected,int dx,int dy,int page,const PlzLayoutSpec*spec){
 PlzMenuLayout l;if(!count||!plz_menu_layout_config(s,count,selected,spec,&l))return 0;
 int64_t n=(int64_t)l.selected;
 if(page)n+=(int64_t)(page<0?-1:1)*l.capacity;
 else if(s==PLZ_DS&&!l.custom){int i=(int)(l.selected-l.start);if(dx<0&&i==2)i=1;if(dx>0&&i==1)i=2;if(dy<0)i=i==3?1:(i==1||i==2)?0:i;if(dy>0)i=i==0?1:(i==1||i==2)?3:i;n=(int64_t)l.start+i;}
 else if((s==PLZ_SWITCH||s==PLZ_SWITCH_2)&&!l.custom)n+=dx<0?-1:dx>0?1:0;
 else{n+=dx<0?-1:dx>0?1:0;n+=(dy<0?-1:dy>0?1:0)*(int64_t)l.cols;}
 if(n<0)return 0;
 if((uint64_t)n>=count)return count-1;
 return(size_t)n;
}
size_t plz_menu_move(PlzStyle s,size_t count,size_t selected,int dx,int dy,int page){return plz_menu_move_config(s,count,selected,dx,dy,page,NULL);}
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
 if(e&&e->icon_rgba&&e->icon_w&&e->icon_h&&p->image){p->image(p->ctx,r,radius,e->icon_rgba,e->icon_w,e->icon_h);return;}
 if(e&&e->folder_shape){
  uint32_t bright=blend(base,0xffffff,75),dark=blend(base,0x101622,70);
  if(e->folder_shape==1){
   R(p,r.x+r.w/9,r.y+r.h/5,r.w*4/9,r.h/4,radius/2,bright);
   R(p,r.x+r.w/9,r.y+r.h/3,r.w*7/9,r.h*5/9,radius/2,dark);
   R(p,r.x+r.w/8,r.y+r.h*2/5,r.w*3/4,r.h*9/20,radius/2,bright);
   T(p,r.x+r.w/8,r.y+r.h*2/5,r.w*3/4,r.h*9/20,r.h>=4?r.h*26/100:1,dark,PLZ_TEXT_CENTER,e->symbol);
  }else{
   R(p,r.x+r.w/9,r.y+r.h/9,r.w*7/9,r.h*7/9,radius,bright);
   for(unsigned k=0;k<4;k++)R(p,r.x+r.w/5+(int)(k%2)*r.w*3/10,r.y+r.h/5+(int)(k/2)*r.h*3/10,r.w/4,r.h/4,radius/2,dark);
   R(p,r.x+r.w/4,r.y+r.h/3,r.w/2,r.h/3,radius/2,base);
   T(p,r.x+r.w/4,r.y+r.h/3,r.w/2,r.h/3,r.h>=5?r.h*22/100:1,0xffffff,PLZ_TEXT_CENTER,e->symbol);
  }
  return;
 }
 /* Original abstract application monogram, no console or protected artwork. */
 R(p,r.x+r.w/9,r.y+r.h/9,r.w*7/9,r.h*7/9,radius/2,blend(base,0xffffff,26));
 T(p,r.x,r.y,r.w,r.h,r.h*48/100,0xffffff,PLZ_TEXT_CENTER,e?e->symbol:"");
}
void plz_menu_paint_status(const PlzMenuLayout*l,const PlzCustomColors*c,const PlzVisualEntry*e,size_t count,const PlzPaint*p,const char*clock,const char*date,const char*battery){
 if(!l||!p||!p->rect||!p->text||(unsigned)l->style>=PLZ_STYLE_COUNT)return;
 PlzStyle s=l->style;uint32_t bg=plz_theme_color(s,c,PLZ_BG),card=plz_theme_color(s,c,PLZ_SURFACE),txt=plz_theme_color(s,c,PLZ_TEXT),accent=plz_theme_color(s,c,PLZ_ACCENT),muted=plz_theme_color(s,c,PLZ_MUTED),line=blend(card,muted,65);
 const PlzVisualEntry*sel=e&&l->selected<count?&e[l->selected]:NULL;const char*title=sel?sel->name:"No applications";
 char page[64],status[96];snprintf(page,sizeof page,"PAGE %u / %u",l->page+1,l->pages);
 if(!clock)clock="--:--";
 if(!date)date="DATE N/A";
 if(!battery)battery="BATTERY N/A";
 snprintf(status,sizeof status,"%s  •  %s",clock,battery);
 R(p,0,0,1280,720,0,bg);
 if(l->background_rgba&&l->background_w&&l->background_h&&p->image)p->image(p->ctx,(PlzRect){0,0,1280,720},0,l->background_rgba,l->background_w,l->background_h);
 if(l->custom){
  PlzRect q=l->status;R(p,q.x,q.y,q.w,q.h,(int)l->corner,card);T(p,q.x+10,q.y+4,q.w/2-14,q.h-8,20,txt,PLZ_TEXT_LEFT,"Plaza-NX2");T(p,q.x+q.w/2,q.y+4,q.w/2-10,q.h-8,17,muted,PLZ_TEXT_RIGHT,status);
  q=l->info;R(p,q.x,q.y,q.w,q.h,(int)l->corner,card);T(p,q.x+10,q.y+3,q.w-20,q.h/2-3,24,txt,PLZ_TEXT_LEFT,title);T(p,q.x+10,q.y+q.h/2,q.w-20,q.h/2-3,17,muted,PLZ_TEXT_LEFT,sel?sel->kind:"Library empty");
  q=l->actions;R(p,q.x,q.y,q.w,q.h,(int)l->corner,card);T(p,q.x+9,q.y+4,q.w/3-12,q.h-8,17,txt,PLZ_TEXT_LEFT,page);T(p,q.x+q.w/3,q.y+4,q.w-q.w/3-9,q.h-8,17,txt,PLZ_TEXT_RIGHT,"A Open  X Fav  Y Tools  + Settings");
  for(unsigned i=0;i<l->capacity;i++){
   PlzRect r=l->tiles[i];const PlzVisualEntry*en=e&&l->start+i<count?&e[l->start+i]:NULL;bool active=en&&l->start+i==l->selected;int b=active?(int)l->border:2;
   R(p,r.x,r.y,r.w,r.h,(int)l->corner,active?accent:line);R(p,r.x+b,r.y+b,r.w-2*b,r.h-2*b,(int)l->corner,card);
   if(!en)continue;
   int label=(int)l->title_px+8;int d=r.h-label-2*b-8;if(d>r.w-2*b-8)d=r.w-2*b-8;d=d*(int)l->icon_scale/100;
   if(d>0)draw_icon(p,(PlzRect){r.x+(r.w-d)/2,r.y+b+4,d,d},en,(int)l->corner,muted);
   T(p,r.x+b+4,r.y+r.h-b-label,r.w-2*b-8,label,(int)l->title_px,txt,PLZ_TEXT_CENTER,en->name);
   if(en->favourite&&r.w>60&&r.h>60){R(p,r.x+b+2,r.y+b+2,18,18,9,accent);T(p,r.x+b+2,r.y+b+2,18,18,12,card,PLZ_TEXT_CENTER,"*");}
  }
  return;
 }
 if(s==PLZ_WII){
  for(int y=0;y<535;y+=5)R(p,0,y,1280,1,0,blend(bg,muted,13));
  T(p,94,5,1092,28,18,muted,PLZ_TEXT_CENTER,page);
  R(p,0,534,1280,186,42,accent);R(p,0,543,1280,177,38,card);
  T(p,412,551,456,51,43,txt,PLZ_TEXT_CENTER,clock);
  T(p,430,606,420,25,19,muted,PLZ_TEXT_CENTER,date);
  T(p,410,639,460,35,22,txt,PLZ_TEXT_CENTER,title);
  R(p,54,575,116,116,58,line);R(p,59,580,106,106,53,card);T(p,59,580,106,106,24,accent,PLZ_TEXT_CENTER,"Plaza");
  R(p,1110,575,116,116,58,line);R(p,1115,580,106,106,53,card);T(p,1115,580,106,106,20,accent,PLZ_TEXT_CENTER,"Menu");
  chip(p,200,613,176,"L   Settings",bg,txt,21);chip(p,904,613,176,"R   Library",bg,txt,21);
 }else if(s==PLZ_DS){
  R(p,32,104,1216,466,27,blend(bg,muted,55));R(p,43,114,1194,446,19,bg);
  R(p,65,138,540,405,3,muted);R(p,71,144,528,393,0,card);
  R(p,673,138,540,405,3,muted);R(p,679,144,528,393,0,card);
  for(int y=149;y<531;y+=5)R(p,75,y,520,1,0,blend(card,bg,80));
  R(p,88,157,494,51,2,accent);T(p,103,158,455,49,22,card,PLZ_TEXT_LEFT,"Plaza-NX2");
  R(p,101,224,172,172,86,line);R(p,105,228,164,164,82,card);
  /* Clock face remains un-set; actual system time is never invented in previews. */
  T(p,105,228,164,164,24,muted,PLZ_TEXT_CENTER,clock);
  T(p,290,226,279,55,34,txt,PLZ_TEXT_CENTER,clock);
  T(p,290,286,279,32,19,muted,PLZ_TEXT_CENTER,date);
  R(p,292,326,270,62,3,bg);T(p,302,326,250,62,17,txt,PLZ_TEXT_CENTER,page);
  T(p,91,421,488,39,24,txt,PLZ_TEXT_CENTER,title);T(p,91,465,488,32,18,muted,PLZ_TEXT_CENTER,sel?sel->kind:"Library empty");
  chip(p,82,593,170,"L  SETUP",card,txt,0);chip(p,270,593,170,"R  LIBRARY",card,txt,0);T(p,480,593,320,42,18,txt,PLZ_TEXT_CENTER,"Plaza-NX2");chip(p,822,593,170,"Y  OPTIONS",card,txt,0);chip(p,1010,593,170,"A  OPEN",accent,card,0);
 }else if(s==PLZ_3DS){
  R(p,30,18,1220,170,22,card);R(p,47,37,278,132,15,bg);
  chip(p,63,45,245,"Theme settings",card,txt,11);chip(p,63,99,245,"Virtual folders",card,txt,11);
  R(p,354,31,568,142,17,blend(bg,card,110));
  if(sel)draw_icon(p,(PlzRect){369,43,118,118},sel,14,muted);
  T(p,506,46,398,62,28,txt,PLZ_TEXT_LEFT,title);T(p,506,110,398,32,17,muted,PLZ_TEXT_LEFT,sel?sel->kind:"Library empty");
  T(p,940,40,280,51,33,accent,PLZ_TEXT_RIGHT,clock);T(p,940,101,280,32,18,muted,PLZ_TEXT_RIGHT,page);
  R(p,146,185,988,430,20,blend(bg,muted,50));R(p,155,194,970,412,17,blend(bg,card,125));
  for(int y=203;y<598;y+=18)R(p,170,y,939,1,0,blend(bg,card,180));
  chip(p,36,637,190,"B  Back",card,txt,15);chip(p,1054,637,190,"A  Open",accent,card,15);T(p,300,637,680,42,17,muted,PLZ_TEXT_CENTER,"X  Favourite     Y  Options     ZL / ZR  Page");
 }else if(s==PLZ_WII_U){
  for(int i=0;i<5;i++)R(p,50+255*i,100+33*(i%2),190,190,95,blend(bg,card,110));
  R(p,33,17,68,68,19,accent);T(p,33,17,68,68,31,card,PLZ_TEXT_CENTER,"P");T(p,117,24,200,52,25,txt,PLZ_TEXT_LEFT,"Plaza");
  R(p,365,20,550,64,26,card);T(p,378,20,524,64,29,txt,PLZ_TEXT_CENTER,title);T(p,1010,31,235,40,18,muted,PLZ_TEXT_RIGHT,page);
  R(p,174,566,932,125,30,blend(accent,muted,65));R(p,179,572,922,113,25,card);
  const char*names[]={"Settings","Library","Folders","Favourites","Options"};const char*marks[]={"S","L","+","*","Y"};for(int i=0;i<5;i++){int x=249+i*180;R(p,x,580,86,74,16,blend(bg,card,125));T(p,x,580,86,74,36,accent,PLZ_TEXT_CENTER,marks[i]);T(p,x-32,657,150,22,15,txt,PLZ_TEXT_CENTER,names[i]);}
 }else if(s==PLZ_SWITCH){
  R(p,48,24,62,62,31,accent);T(p,48,24,62,62,32,card,PLZ_TEXT_CENTER,"P");T(p,126,24,380,62,26,txt,PLZ_TEXT_LEFT,"PlazaNX2");T(p,818,34,400,44,20,muted,PLZ_TEXT_RIGHT,page);
  T(p,65,112,1150,55,33,accent,PLZ_TEXT_LEFT,title);
  const char*names[]={"Library","Folders","Settings","Themes","Options"};for(int i=0;i<5;i++){int x=298+143*i;R(p,x,510,108,108,54,card);T(p,x,510,108,108,45,accent,PLZ_TEXT_CENTER,(const char*[]){"L","+","S","T","Y"}[i]);T(p,x-10,623,128,26,17,txt,PLZ_TEXT_CENTER,names[i]);}
  R(p,46,660,1188,1,0,muted);T(p,50,670,1180,37,18,txt,PLZ_TEXT_RIGHT,"B  Back       A  Open");
 }else{
  R(p,46,25,66,66,33,accent);T(p,46,25,66,66,32,card,PLZ_TEXT_CENTER,"P");T(p,128,26,430,64,25,txt,PLZ_TEXT_LEFT,"Plaza-NX2");
  T(p,900,31,320,48,20,muted,PLZ_TEXT_RIGHT,status);
  T(p,70,105,1140,53,33,accent,PLZ_TEXT_LEFT,title);
  R(p,43,438,1194,2,1,line);
  const char*names[]={"Library","Folders","Themes","Audio","Settings","Games","Favourites","Options"};const char*marks[]={"L","+","T","A","S","G","*","Y"};
  for(int i=0;i<8;i++){int x=169+119*i;R(p,x,510,91,91,45,card);T(p,x,510,91,91,39,accent,PLZ_TEXT_CENTER,marks[i]);T(p,x-10,609,111,24,15,txt,PLZ_TEXT_CENTER,names[i]);}
  R(p,46,660,1188,1,0,muted);T(p,53,670,360,37,17,muted,PLZ_TEXT_LEFT,page);T(p,430,670,795,37,17,txt,PLZ_TEXT_RIGHT,"X  Favourite    Y  Options    B  Back    A  Open");

 }
 for(unsigned i=0;i<l->capacity;i++){
  if((s==PLZ_SWITCH||s==PLZ_SWITCH_2)&&i>=l->visible)continue;
  PlzRect r=l->tiles[i];const PlzVisualEntry*en=e&&l->start+i<count?&e[l->start+i]:NULL;bool active=en&&l->start+i==l->selected;
  int radius=s==PLZ_DS?0:s==PLZ_SWITCH?3:s==PLZ_SWITCH_2?16:s==PLZ_WII?18:s==PLZ_WII_U?23:12;
  if(s==PLZ_WII||s==PLZ_WII_U||s==PLZ_3DS)R(p,r.x,r.y+4,r.w,r.h,radius,blend(bg,muted,72));
  R(p,r.x,r.y,r.w,r.h,radius,active?accent:line);
  int b=active?5:2;R(p,r.x+b,r.y+b,r.w-2*b,r.h-2*b,radius>2?radius-2:0,en?card:blend(bg,card,125));
  if(!en)continue;
  if(s==PLZ_WII){int d=r.h-37;draw_icon(p,(PlzRect){r.x+(r.w-d)/2,r.y+7,d,d},en,12,muted);T(p,r.x+10,r.y+r.h-27,r.w-20,21,17,txt,PLZ_TEXT_CENTER,en->name);}
  else if(s==PLZ_DS){int d=r.h-26;draw_icon(p,(PlzRect){r.x+12,r.y+13,d,d},en,0,muted);T(p,r.x+d+24,r.y+10,r.w-d-36,r.h-20,20,txt,PLZ_TEXT_LEFT,en->name);}
  else if(s==PLZ_SWITCH||s==PLZ_SWITCH_2){int d=r.w-2*b-10;if(d>r.h-2*b-10)d=r.h-2*b-10;draw_icon(p,(PlzRect){r.x+(r.w-d)/2,r.y+(r.h-d)/2,d,d},en,s==PLZ_SWITCH_2?15:0,muted);}
  else {int label=s==PLZ_SWITCH_2?35:25;int d=r.h-label-17;if(d>r.w-18)d=r.w-18;draw_icon(p,(PlzRect){r.x+(r.w-d)/2,r.y+7,d,d},en,s==PLZ_DS?0:s==PLZ_SWITCH_2?14:12,muted);T(p,r.x+6,r.y+r.h-label-2,r.w-12,label, s==PLZ_SWITCH_2?18:16,txt,PLZ_TEXT_CENTER,en->name);}
  if(en->favourite){R(p,r.x+6,r.y+6,20,20,10,accent);T(p,r.x+6,r.y+6,20,20,13,card,PLZ_TEXT_CENTER,"*");}
 }
}

void plz_menu_paint(const PlzMenuLayout*l,const PlzCustomColors*c,const PlzVisualEntry*e,size_t count,const PlzPaint*p){plz_menu_paint_status(l,c,e,count,p,NULL,NULL,NULL);}
