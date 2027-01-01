/* SPDX-License-Identifier: ISC */
#include "menu_view.h"
#include <stdio.h>
#include <string.h>
#include "dock_icons.inc"
#define C(r,g,b) ((uint32_t)(((r)<<16)|((g)<<8)|(b)))
typedef struct {unsigned cols,rows;PlzRect grid,info,actions;} Geometry;
static const Geometry geometry[PLZ_STYLE_COUNT]={
 {4,3,{92,40,1096,487},{420,542,440,120},{32,565,1216,114}},
 {2,2,{673,138,540,405},{65,138,540,405},{65,568,1148,100}},
 {6,3,{168,197,944,405},{355,24,570,157},{40,619,1200,85}},
 {5,3,{144,100,992,448},{370,20,540,64},{170,565,940,126}},
 {5,1,{56,175,1168,260},{72,108,1136,54},{286,505,708,140}},
 {6,1,{42,190,1196,205},{70,115,1140,52},{240,484,800,125}}
};
unsigned plz_dock_count(PlzStyle s){static const unsigned n[]={2,3,2,5,5,7};return (unsigned)s<PLZ_STYLE_COUNT?n[s]:0;}
const char*plz_dock_name(PlzDockAction a){static const char*n[]={"Library","Folders","Themes","Audio","Settings","Games","Favourites","Options"};return (unsigned)a<sizeof n/sizeof n[0]?n[a]:"";}
bool plz_dock_item(PlzStyle s,unsigned i,PlzRect*r,PlzDockAction*a){
 if(!r||!a||i>=plz_dock_count(s))return false;
 if(s==PLZ_SWITCH_2){static const PlzDockAction v[]={PLZ_DOCK_LIBRARY,PLZ_DOCK_FOLDERS,PLZ_DOCK_THEMES,PLZ_DOCK_AUDIO,PLZ_DOCK_GAMES,PLZ_DOCK_FAVOURITES,PLZ_DOCK_SETTINGS};*a=v[i];*r=(PlzRect){255+(int)i*110,486,110,124};}
 else if(s==PLZ_SWITCH){static const PlzDockAction v[]={PLZ_DOCK_LIBRARY,PLZ_DOCK_FOLDERS,PLZ_DOCK_SETTINGS,PLZ_DOCK_THEMES,PLZ_DOCK_TOOLS};*a=v[i];*r=(PlzRect){288+(int)i*143,505,128,145};}
 else if(s==PLZ_WII_U){static const PlzDockAction v[]={PLZ_DOCK_SETTINGS,PLZ_DOCK_LIBRARY,PLZ_DOCK_FOLDERS,PLZ_DOCK_FAVOURITES,PLZ_DOCK_TOOLS};*a=v[i];*r=(PlzRect){217+(int)i*180,575,150,108};}
 else if(s==PLZ_WII){*a=i?PLZ_DOCK_LIBRARY:PLZ_DOCK_SETTINGS;*r=(PlzRect){i?904:200,613,176,42};}
 else if(s==PLZ_DS){static const PlzDockAction v[]={PLZ_DOCK_SETTINGS,PLZ_DOCK_LIBRARY,PLZ_DOCK_TOOLS};static const int x[]={82,270,822};*a=v[i];*r=(PlzRect){x[i],593,170,42};}
 else if(s==PLZ_3DS){*a=i?PLZ_DOCK_FOLDERS:PLZ_DOCK_THEMES;*r=(PlzRect){63,45+(int)i*54,245,42};}
 else return false;
 return true;
}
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
void plz_layout_original_grid(PlzLayoutSpec*s){if(!s)return;plz_layout_defaults(s);s->enabled=true;s->cols=6;s->rows=2;s->grid=(PlzRect){42,174,1196,292};s->info=(PlzRect){50,107,1180,55};s->status=(PlzRect){40,20,1200,56};s->actions=(PlzRect){240,486,800,124};}
bool plz_layout_is_original_grid(const PlzLayoutSpec*s){return s&&s->enabled&&s->cols==6&&s->rows==2&&s->grid.x==42&&s->grid.y==174&&s->grid.w==1196&&s->grid.h==292&&s->actions.y==486;}
bool plz_layout_valid(const PlzLayoutSpec*s){
 if(!s||s->cols<1||s->cols>8||s->rows<1||s->rows>4||s->cols*s->rows>PLZ_VIEW_TILES||s->gap>24||s->icon_scale<30||s->icon_scale>100||s->title_px<12||s->title_px>30||s->corner>35||s->border<1||s->border>8||s->ds3_cols<3||s->ds3_cols>8||s->ds3_rows<2||s->ds3_rows>4||s->ds3_cols*s->ds3_rows>PLZ_VIEW_TILES)return false;
 if(!bounds(s->grid,200,120)||!bounds(s->info,300,55)||!bounds(s->status,300,36)||!bounds(s->actions,300,44))return false;
 PlzRect all[]={s->grid,s->info,s->status,s->actions};for(unsigned i=0;i<4;i++)for(unsigned j=0;j<i;j++)if(!separate(all[i],all[j]))return false;
 int cw=s->grid.w/(int)s->cols-2*(int)s->gap,ch=s->grid.h/(int)s->rows-2*(int)s->gap;
 return cw>=55&&ch>=(int)s->title_px+2*(int)s->border+28;
}
bool plz_menu_layout_config(PlzStyle s,size_t count,size_t selected,const PlzLayoutSpec*spec,PlzMenuLayout*l){
 if((unsigned)s>=PLZ_STYLE_COUNT||!l||count>4352||(spec&&!plz_layout_valid(spec)))return false;
 const Geometry*g=&geometry[s];memset(l,0,sizeof*l);l->style=s;l->cols=g->cols;l->rows=g->rows;l->grid=g->grid;l->info=g->info;l->actions=g->actions;
 if(spec&&spec->enabled){l->original_grid=s==PLZ_SWITCH_2&&plz_layout_is_original_grid(spec);l->custom=!l->original_grid;l->cols=spec->cols;l->rows=spec->rows;l->grid=spec->grid;l->info=spec->info;l->actions=spec->actions;l->status=spec->status;l->icon_scale=spec->icon_scale;l->title_px=spec->title_px;l->corner=spec->corner;l->border=spec->border;}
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
 else if((s==PLZ_SWITCH||s==PLZ_SWITCH_2)&&!l.custom&&l.rows==1)n+=dx<0?-1:dx>0?1:0;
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
/* A high-contrast, five-point favourite mark drawn as geometry rather
 * than an asterisk glyph. It remains legible on dark/light artwork. */
static void favourite_badge(const PlzPaint*p,PlzRect r,int inset){
 if(r.w<44||r.h<40)return;
 int d=24;if(r.w<72||r.h<72)d=20;
 int x=r.x+r.w-d-inset,y=r.y+inset;
 R(p,x,y,d,d,d/2,0xffffff);R(p,x+1,y+1,d-2,d-2,(d-2)/2,0x293345);
 static const uint16_t star[15]={0x0080,0x0080,0x01c0,0x01c0,0x03e0,0x7fff,0x3ffe,0x1ffc,0x0ff8,0x07f0,0x07f0,0x0ef8,0x0c18,0x180c,0x1004};
 int size=d-8,ox=x+(d-size)/2,oy=y+(d-size)/2;
 if(p->image){
  /* Antialiased regular star polygon, run-length encoded alpha. */
  static const uint8_t mask[]={
  47,0,2,48,30,0,2,159,29,0,1,16,2,239,1,16,28,0,1,112,2,255,1,112,
  28,0,1,223,2,255,1,223,27,0,1,64,4,255,1,64,26,0,1,159,4,255,1,159,
  25,0,1,32,6,255,1,32,24,0,1,128,6,255,1,128,20,0,1,48,2,64,1,96,
  1,223,6,255,1,223,1,96,2,64,1,48,9,0,1,16,1,175,2,191,22,255,2,191,
  1,175,1,16,3,0,1,16,1,207,24,255,1,207,1,16,5,0,1,16,1,175,22,255,
  1,175,1,16,8,0,1,159,20,255,1,159,11,0,1,96,18,255,1,96,13,0,1,64,
  1,239,14,255,1,239,1,64,15,0,1,48,1,223,12,255,1,223,1,48,17,0,1,128,
  12,255,1,128,18,0,1,191,12,255,1,191,18,0,1,239,12,255,1,239,17,0,1,48,
  14,255,1,48,16,0,1,112,6,255,2,239,6,255,1,112,16,0,1,175,5,255,1,159,
  2,16,1,159,5,255,1,175,16,0,1,239,3,255,1,223,1,64,4,0,1,64,1,223,
  3,255,1,239,15,0,1,48,2,255,1,239,1,128,8,0,1,128,1,239,2,255,1,48,
  14,0,1,112,1,255,1,191,1,32,10,0,1,32,1,191,1,255,1,112,14,0,1,143,
  1,80,14,0,1,80,1,143,135,0,
  };
  uint8_t rgba[32*32*4];size_t pos=0;
  for(size_t i=0;i<sizeof mask;i+=2)for(unsigned j=0;j<mask[i];j++,pos++){
   rgba[4*pos]=255;rgba[4*pos+1]=211;rgba[4*pos+2]=107;rgba[4*pos+3]=mask[i+1];
  }
  if(pos==1024){p->image(p->ctx,(PlzRect){ox,oy,size,size},0,rgba,32,32);return;}
 }
 for(int row=0;row<15;row++){
  int yy=oy+row*size/15,h=oy+(row+1)*size/15-yy;if(!h)continue;
  for(int col=0;col<15;){if(!(star[row]&(1u<<(14-col)))){col++;continue;}
   int first=col;while(col<15&&(star[row]&(1u<<(14-col))))col++;
   int xx=ox+first*size/15,w=ox+col*size/15-xx;if(w)R(p,xx,yy,w,h,0,0xffd36b);
  }
 }
}
static void dock_glyph(const PlzPaint*p,PlzDockAction a,PlzRect r,uint32_t color,uint32_t card){
 if(p->image&&(unsigned)a<8){
  uint8_t rgba[64*64*4];size_t at=0;
  for(unsigned i=plz_dock_offsets[a];i<plz_dock_offsets[a+1];i++){
   unsigned b=plz_dock_alpha[i],n=(b&15)+1;if(at+n>4096)break;
   for(unsigned j=0;j<n;j++,at++){rgba[at*4]=(uint8_t)(color>>16);rgba[at*4+1]=(uint8_t)(color>>8);rgba[at*4+2]=(uint8_t)color;rgba[at*4+3]=(uint8_t)((b>>4)*17);}
  }
  if(at==4096){p->image(p->ctx,r,0,rgba,64,64);return;}
 }
 int x=r.x,y=r.y,w=r.w,h=r.h;
 switch(a){
 case PLZ_DOCK_LIBRARY:for(int j=0;j<3;j++)for(int k=0;k<3;k++)R(p,x+k*w/3+2,y+j*h/3+2,w/3-4,h/3-4,2,color);break;
 case PLZ_DOCK_FOLDERS:R(p,x,y+h/5,w*2/5,h/3,3,color);R(p,x,y+h/3,w,h*3/5,4,color);R(p,x+3,y+h/2,w-6,h/3,2,card);break;
 case PLZ_DOCK_THEMES:R(p,x,y,w,h,4,color);R(p,x+3,y+3,w-6,h-6,3,card);R(p,x+w/5,y+h/5,w*3/5,h*3/5,4,color);R(p,x+w/3,y+h/3,w/3,h/3,2,card);break;
 case PLZ_DOCK_AUDIO:R(p,x+w/2,y+h/9,w/7,h*3/5,2,color);R(p,x+w/3,y+h/9,w/2,h/6,2,color);R(p,x+w/8,y+h/2,w*4/9,h*4/9,h/5,color);break;
 case PLZ_DOCK_SETTINGS:R(p,x+w/3,y,w/3,h,3,color);R(p,x,y+h/3,w,h/3,3,color);R(p,x+w/8,y+h/8,w*3/4,h*3/4,w/3,color);R(p,x+w*3/8,y+h*3/8,w/4,h/4,w/8,card);break;
 case PLZ_DOCK_GAMES:R(p,x,y+h/4,w,h/2,h/4,color);R(p,x+w/5,y+h/3,w/9,h/3,2,card);R(p,x+w/8,y+h*4/9,w/3,h/8,2,card);R(p,x+w*2/3,y+h/3,w/8,h/8,w/16,card);R(p,x+w*4/5,y+h/2,w/8,h/8,w/16,card);break;
 case PLZ_DOCK_FAVOURITES:R(p,x+w/3,y,w/3,h,3,color);R(p,x,y+h/3,w,h/3,3,color);R(p,x+w/5,y+h/5,w*3/5,h*3/5,w/5,color);break;
 case PLZ_DOCK_TOOLS:for(int i=0;i<3;i++){R(p,x,y+i*h/3+4,w,h/7,2,color);R(p,x+(i==1?w/4:w*2/3),y+i*h/3,w/6,h/3,2,color);}break;
 }
}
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
 /* Honest icon fallback: neutral app/game symbol rather than a pretend cover. */
 R(p,r.x,r.y,r.w,r.h,radius,base);
 bool game=e&&e->kind&&(strstr(e->kind,"title")||strstr(e->kind,"inventory")||strstr(e->kind,"Game"));
 if(r.w>=28&&r.h>=28){int d=(r.w<r.h?r.w:r.h)*55/100;dock_glyph(p,game?PLZ_DOCK_GAMES:PLZ_DOCK_LIBRARY,(PlzRect){r.x+(r.w-d)/2,r.y+(r.h-d)/2,d,d},0xffffff,base);}

}
void plz_menu_paint_status(const PlzMenuLayout*l,const PlzCustomColors*c,const PlzVisualEntry*e,size_t count,const PlzPaint*p,const char*clock,const char*date,const char*battery){
 if(!l||!p||!p->rect||!p->text||(unsigned)l->style>=PLZ_STYLE_COUNT)return;
 PlzStyle s=l->style;uint32_t bg=plz_theme_color(s,c,PLZ_BG),card=plz_theme_color(s,c,PLZ_SURFACE),txt=plz_theme_color(s,c,PLZ_TEXT),accent=plz_theme_color(s,c,PLZ_ACCENT),muted=plz_theme_color(s,c,PLZ_MUTED),line=blend(card,muted,65);
 const PlzVisualEntry*sel=e&&l->selected<count?&e[l->selected]:NULL;const char*title=sel?sel->name:(l->category&&!strncmp(l->category,"Folders",7)?"No folders - press Y to create one":"No applications");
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
   PlzRect r=l->tiles[i];const PlzVisualEntry*en=e&&l->start+i<count?&e[l->start+i]:NULL;bool active=en&&!l->dock_focus&&l->start+i==l->selected;int b=active?(int)l->border:2;
   R(p,r.x,r.y,r.w,r.h,(int)l->corner,active?accent:line);R(p,r.x+b,r.y+b,r.w-2*b,r.h-2*b,(int)l->corner,card);
   if(!en)continue;
   int label=(int)l->title_px+8;int d=r.h-label-2*b-8;if(d>r.w-2*b-8)d=r.w-2*b-8;d=d*(int)l->icon_scale/100;
   if(d>0)draw_icon(p,(PlzRect){r.x+(r.w-d)/2,r.y+b+4,d,d},en,(int)l->corner,muted);
   T(p,r.x+b+4,r.y+r.h-b-label,r.w-2*b-8,label,(int)l->title_px,txt,PLZ_TEXT_CENTER,en->name);
   if(en->favourite)favourite_badge(p,r,b+5);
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
 }else if(s==PLZ_SWITCH||s==PLZ_SWITCH_2){
  bool modern=s==PLZ_SWITCH_2;
  R(p,44,28,47,47,23,accent);T(p,44,28,47,47,25,card,PLZ_TEXT_CENTER,"P");
  T(p,103,30,260,42,21,txt,PLZ_TEXT_LEFT,"Plaza-NX2");
  T(p,390,30,490,42,20,muted,PLZ_TEXT_CENTER,l->category?l->category:"All");
  T(p,900,30,335,42,22,txt,PLZ_TEXT_RIGHT,status);
  T(p,50,115,1180,54,32,txt,PLZ_TEXT_LEFT,title);
  unsigned n=plz_dock_count(s);
  for(unsigned i=0;i<n;i++){
   PlzRect q;PlzDockAction a;if(!plz_dock_item(s,i,&q,&a))continue;
   bool focus=l->dock_focus&&l->dock_selected==i;
   int size=modern?66:76,x=q.x+(q.w-size)/2,y=q.y+12;
   if(focus)R(p,x-5,y-5,size+10,size+10,(size+10)/2,accent);
   R(p,x,y,size,size,size/2,card);
   static const uint32_t glyph_colors[]={0x4275cf,0xb18435,0x8971c7,0x389997,0x777e8d,0x337ce5,0xd8607b,0x777e8d};dock_glyph(p,a,(PlzRect){x+15,y+15,size-30,size-30},glyph_colors[a],card);
   T(p,q.x,q.y+size+20,q.w,27,17,txt,PLZ_TEXT_CENTER,plz_dock_name(a));
  }
  R(p,40,657,1200,1,0,line);
  T(p,45,668,545,38,17,muted,PLZ_TEXT_LEFT,l->notice&&*l->notice?l->notice:(l->dock_focus?"Up: Applications":"Down: Menu"));
  T(p,600,668,635,38,18,txt,PLZ_TEXT_RIGHT,"Y Library tools    X Favourite    A Open");

 }
 if(l->dock_focus&&s!=PLZ_SWITCH&&s!=PLZ_SWITCH_2){PlzRect q;PlzDockAction a;if(plz_dock_item(s,l->dock_selected,&q,&a)){R(p,q.x,q.y,q.w,3,0,accent);R(p,q.x,q.y+q.h-3,q.w,3,0,accent);}}
 for(unsigned i=0;i<l->capacity;i++){
  if((s==PLZ_SWITCH||s==PLZ_SWITCH_2)&&i>=l->visible)continue;
  PlzRect r=l->tiles[i];const PlzVisualEntry*en=e&&l->start+i<count?&e[l->start+i]:NULL;bool active=en&&!l->dock_focus&&l->start+i==l->selected;
  int radius=s==PLZ_DS?0:s==PLZ_SWITCH?3:s==PLZ_SWITCH_2?16:s==PLZ_WII?18:s==PLZ_WII_U?23:12;
  if(s==PLZ_WII||s==PLZ_WII_U||s==PLZ_3DS)R(p,r.x,r.y+4,r.w,r.h,radius,blend(bg,muted,72));
  R(p,r.x,r.y,r.w,r.h,radius,active?accent:line);
  int b=active?5:2;R(p,r.x+b,r.y+b,r.w-2*b,r.h-2*b,radius>2?radius-2:0,en?card:blend(bg,card,125));
  if(!en)continue;
  if(s==PLZ_WII){int d=r.h-37;draw_icon(p,(PlzRect){r.x+(r.w-d)/2,r.y+7,d,d},en,12,muted);T(p,r.x+10,r.y+r.h-27,r.w-20,21,17,txt,PLZ_TEXT_CENTER,en->name);}
  else if(s==PLZ_DS){int d=r.h-26;draw_icon(p,(PlzRect){r.x+12,r.y+13,d,d},en,0,muted);T(p,r.x+d+24,r.y+10,r.w-d-36,r.h-20,20,txt,PLZ_TEXT_LEFT,en->name);}
  else if(s==PLZ_SWITCH||s==PLZ_SWITCH_2){int d=r.w-2*b-10;if(d>r.h-2*b-10)d=r.h-2*b-10;draw_icon(p,(PlzRect){r.x+(r.w-d)/2,r.y+(r.h-d)/2,d,d},en,s==PLZ_SWITCH_2?15:0,muted);}
  else {int label=s==PLZ_SWITCH_2?35:25;int d=r.h-label-17;if(d>r.w-18)d=r.w-18;draw_icon(p,(PlzRect){r.x+(r.w-d)/2,r.y+7,d,d},en,s==PLZ_DS?0:s==PLZ_SWITCH_2?14:12,muted);T(p,r.x+6,r.y+r.h-label-2,r.w-12,label, s==PLZ_SWITCH_2?18:16,txt,PLZ_TEXT_CENTER,en->name);}
  if(en->favourite)favourite_badge(p,r,b+5);
 }
}

void plz_menu_paint(const PlzMenuLayout*l,const PlzCustomColors*c,const PlzVisualEntry*e,size_t count,const PlzPaint*p){plz_menu_paint_status(l,c,e,count,p,NULL,NULL,NULL);}
