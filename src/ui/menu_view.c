/* SPDX-License-Identifier: ISC */
#include "menu_view.h"
#include <stdio.h>
#include <stdlib.h>
#include <inttypes.h>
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
unsigned plz_dock_count(PlzStyle s){static const unsigned n[]={4,4,4,6,6,8};return (unsigned)s<PLZ_STYLE_COUNT?n[s]:0;}
const char*plz_dock_name(PlzDockAction a){static const char*n[]={"Library","Folders","Theme Studio","Audio","Settings","Games","Favourites","Options","Search","Kaihena","Spotify","Emulators","Time Capsule","File Manager","System Monitor","Homebrew Store","Controller Manager","Update Center","Add-on Manager","PC Gaming Center","Steam Library"};return (unsigned)a<sizeof n/sizeof n[0]?n[a]:"";}
bool plz_dock_item(PlzStyle s,unsigned i,PlzRect*r,PlzDockAction*a){
 if(!r||!a||i>=plz_dock_count(s))return false;
 if(s==PLZ_SWITCH_2){static const PlzDockAction v[]={PLZ_DOCK_LIBRARY,PLZ_DOCK_SEARCH,PLZ_DOCK_FOLDERS,PLZ_DOCK_THEMES,PLZ_DOCK_AUDIO,PLZ_DOCK_GAMES,PLZ_DOCK_FAVOURITES,PLZ_DOCK_SETTINGS};*a=v[i];*r=(PlzRect){200+(int)i*110,486,110,124};}
 else if(s==PLZ_SWITCH){static const PlzDockAction v[]={PLZ_DOCK_LIBRARY,PLZ_DOCK_SEARCH,PLZ_DOCK_FOLDERS,PLZ_DOCK_SETTINGS,PLZ_DOCK_THEMES,PLZ_DOCK_TOOLS};*a=v[i];*r=(PlzRect){216+(int)i*143,505,128,145};}
 else if(s==PLZ_WII_U){static const PlzDockAction v[]={PLZ_DOCK_SETTINGS,PLZ_DOCK_LIBRARY,PLZ_DOCK_SEARCH,PLZ_DOCK_FOLDERS,PLZ_DOCK_FAVOURITES,PLZ_DOCK_TOOLS};*a=v[i];*r=(PlzRect){184+(int)i*151,575,143,108};}
 else if(s==PLZ_WII){static const PlzDockAction v[]={PLZ_DOCK_SETTINGS,PLZ_DOCK_LIBRARY,PLZ_DOCK_SEARCH,PLZ_DOCK_FOLDERS};static const int x[]={45,220,900,1075};*a=v[i];*r=(PlzRect){x[i],613,160,42};}
 else if(s==PLZ_DS){static const PlzDockAction v[]={PLZ_DOCK_SETTINGS,PLZ_DOCK_LIBRARY,PLZ_DOCK_SEARCH,PLZ_DOCK_TOOLS};static const int x[]={82,270,458,822};*a=v[i];*r=(PlzRect){x[i],593,170,42};}
 else if(s==PLZ_3DS){static const PlzDockAction v[]={PLZ_DOCK_LIBRARY,PLZ_DOCK_SEARCH,PLZ_DOCK_FOLDERS,PLZ_DOCK_SETTINGS};*a=v[i];*r=(PlzRect){63,41+(int)i*32,245,30};}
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
static PlzRect column_cell(PlzRect grid,unsigned cols,unsigned rows,unsigned i,int gap){return cell(grid,cols,rows,(i%rows)*cols+i/rows,gap);}
static void page_geometry(PlzMenuLayout*l){
 if(l->original_grid){l->page_prev=(PlzRect){349,79,56,34};l->page_next=(PlzRect){875,79,56,34};l->page_label=(PlzRect){420,76,440,29};l->page_track=(PlzRect){462,106,356,6};l->page_hint=(PlzRect){45,79,286,34};return;}
 if(l->custom){/* Page navigation lives in the detail panel, leaving the
   entire distinct actions panel for the toolbar. Even the minimum 300x55
   legal detail region retains an independent title region. */
  PlzRect a=l->info;int group=a.w/2;if(group>330)group=330;int button=a.h<48?a.h-8:40;int x=a.x+a.w-group,y=a.y+(a.h-button)/2;
  l->page_prev=(PlzRect){x,y,button,button};l->page_next=(PlzRect){a.x+a.w-button-4,y,button,button};
  l->page_label=(PlzRect){x+button+2,y,l->page_next.x-x-button-4,button-9};l->page_track=(PlzRect){l->page_label.x,y+button-7,l->page_label.w,5};l->page_hint=(PlzRect){0};return;
 }
 switch(l->style){
 case PLZ_WII:l->page_prev=(PlzRect){20,234,64,68};l->page_next=(PlzRect){1196,234,64,68};l->page_label=(PlzRect){476,2,328,30};l->page_track=(PlzRect){824,14,230,9};l->page_hint=(PlzRect){112,2,340,30};break;
 case PLZ_DS:l->page_prev=(PlzRect){675,25,60,55};l->page_next=(PlzRect){1153,25,60,55};l->page_label=(PlzRect){744,23,400,32};l->page_track=(PlzRect){799,61,290,8};l->page_hint=(PlzRect){65,76,540,25};break;
 case PLZ_3DS:l->page_prev=(PlzRect){51,366,76,66};l->page_next=(PlzRect){1153,366,76,66};l->page_label=(PlzRect){930,94,294,34};l->page_track=(PlzRect){952,137,242,10};l->page_hint=(PlzRect){350,688,580,26};break;
 case PLZ_WII_U:l->page_prev=(PlzRect){52,272,70,70};l->page_next=(PlzRect){1158,272,70,70};l->page_label=(PlzRect){935,21,305,34};l->page_track=(PlzRect){957,64,260,8};l->page_hint=(PlzRect){35,76,315,22};break;
 case PLZ_SWITCH:l->page_prev=(PlzRect){349,450,56,44};l->page_next=(PlzRect){875,450,56,44};l->page_label=(PlzRect){420,441,440,34};l->page_track=(PlzRect){462,478,356,7};l->page_hint=(PlzRect){45,454,286,38};break;
 case PLZ_SWITCH_2:l->page_prev=(PlzRect){349,421,56,48};l->page_next=(PlzRect){875,421,56,48};l->page_label=(PlzRect){420,413,440,34};l->page_track=(PlzRect){462,454,356,8};l->page_hint=(PlzRect){45,420,286,42};break;
 default:break;
 }
}
PlzRect plz_menu_options_bounds(const PlzMenuLayout*l){
 if(!l||!l->pointer_options_visible)return(PlzRect){0};
 if(l->custom){int left=l->page_prev.x-l->info.x,w=left>=250?108:left>=170?88:72;return(PlzRect){l->page_prev.x-w-8,l->info.y+5,w,l->info.h-10};}
 switch(l->style){case PLZ_WII:return(PlzRect){900,554,170,52};case PLZ_DS:return(PlzRect){1010,581,180,65};case PLZ_3DS:return(PlzRect){775,637,205,42};case PLZ_WII_U:return(PlzRect){1116,584,144,82};case PLZ_SWITCH:case PLZ_SWITCH_2:return(PlzRect){1065,662,170,48};default:return(PlzRect){0};}
}
bool plz_menu_options_touch(const PlzMenuLayout*l,int x,int y){PlzRect r=plz_menu_options_bounds(l);return r.w>0&&r.h>0&&x>=r.x&&y>=r.y&&x<r.x+r.w&&y<r.y+r.h;}
static bool bounds(PlzRect r,int mw,int mh){
 return r.x>=0&&r.y>=0&&r.w>=mw&&r.h>=mh&&r.x<=PLZ_VIEW_W&&r.y<=PLZ_VIEW_H&&r.w<=PLZ_VIEW_W-r.x&&r.h<=PLZ_VIEW_H-r.y;
}
static bool separate(PlzRect a,PlzRect b){return a.x>=b.x+b.w||b.x>=a.x+a.w||a.y>=b.y+b.h||b.y>=a.y+a.h;}
void plz_layout_defaults(PlzLayoutSpec*s){if(s)*s=(PlzLayoutSpec){false,5,3,8,90,18,14,4,6,3,{65,168,1150,405},{65,72,1150,78},{65,15,1150,44},{65,600,1150,90},2,2};}
void plz_layout_original_grid(PlzLayoutSpec*s){if(!s)return;plz_layout_defaults(s);s->enabled=true;s->cols=6;s->rows=2;s->grid=(PlzRect){42,174,1196,292};s->info=(PlzRect){50,107,1180,55};s->status=(PlzRect){40,20,1200,56};s->actions=(PlzRect){240,486,800,124};}
bool plz_layout_is_original_grid(const PlzLayoutSpec*s){return s&&s->enabled&&s->cols==6&&s->rows==2&&s->grid.x==42&&s->grid.y==174&&s->grid.w==1196&&s->grid.h==292&&s->actions.y==486;}
bool plz_layout_valid(const PlzLayoutSpec*s){
 if(!s||s->cols<1||s->cols>8||s->rows<1||s->rows>4||s->cols*s->rows>PLZ_VIEW_TILES||s->gap>24||s->icon_scale<30||s->icon_scale>100||s->title_px<12||s->title_px>30||s->corner>35||s->border<1||s->border>8||s->ds3_cols<3||s->ds3_cols>8||s->ds3_rows<2||s->ds3_rows>4||s->ds3_cols*s->ds3_rows>PLZ_VIEW_TILES||s->ds_cols<1||s->ds_cols>4||s->ds_rows<1||s->ds_rows>4)return false;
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
 else if(spec&&s==PLZ_DS){l->cols=spec->ds_cols;l->rows=spec->ds_rows;}
 l->ds_asymmetric=s==PLZ_DS&&!l->custom&&l->cols==2&&l->rows==2;
 l->capacity=l->cols*l->rows;l->count=count;l->text_pct=l->ui_pct=l->access_icon_pct=l->touch_pct=100;l->show_hints=true;l->motion_permille=l->scene_permille=l->feedback_permille=l->toolbar_focus_permille=1000;l->feedback_slot=SIZE_MAX;
 l->selected=count?(selected<count?selected:count-1):0;
 l->scrolling=!l->custom&&(s==PLZ_3DS||s==PLZ_SWITCH);l->column_major=l->scrolling&&s==PLZ_3DS;
 if(l->scrolling){
  unsigned step=l->column_major?l->rows:1;size_t columns=(count+step-1)/step;
  size_t col=l->selected/step,half=l->cols/2,first=col>half?col-half:0,max=columns>l->cols?columns-l->cols:0;
  if(first>max)first=max;
  l->start=first*step;
 }else l->start=(l->selected/l->capacity)*l->capacity;
 l->visible=(unsigned)((count-l->start)<l->capacity?count-l->start:l->capacity);l->page=(unsigned)(l->selected/l->capacity);l->pages=count?(unsigned)((count-1)/l->capacity+1):1;
 page_geometry(l);
 if(l->ds_asymmetric){
  l->tiles[0]=(PlzRect){693,159,500,110};l->tiles[1]=(PlzRect){693,280,245,129};l->tiles[2]=(PlzRect){948,280,245,129};l->tiles[3]=(PlzRect){693,420,500,103};
 }else for(unsigned i=0;i<l->capacity;i++)l->tiles[i]=(l->column_major?column_cell:cell)(l->grid,l->cols,l->rows,i,l->custom?(int)spec->gap:s==PLZ_3DS||s==PLZ_SWITCH||s==PLZ_SWITCH_2?8:10);
 return true;
}
bool plz_menu_layout(PlzStyle s,size_t count,size_t selected,PlzMenuLayout*l){return plz_menu_layout_config(s,count,selected,NULL,l);}
size_t plz_menu_move_config(PlzStyle s,size_t count,size_t selected,int dx,int dy,int page,const PlzLayoutSpec*spec){
 PlzMenuLayout l;if(!count||!plz_menu_layout_config(s,count,selected,spec,&l))return 0;
 int64_t n=(int64_t)l.selected;
 if(page)n+=(int64_t)(page<0?-1:1)*l.capacity;
 else if(l.column_major){if(dx){size_t col=l.selected/l.rows,cols=(count+l.rows-1)/l.rows;if((dx<0&&col)||(dx>0&&col+1<cols))n+=(int64_t)(dx<0?-1:1)*l.rows;}else if(dy){unsigned row=(unsigned)(l.selected%l.rows);if((dy<0&&row)||(dy>0&&row+1<l.rows))n+=dy<0?-1:1;}}
 else if(l.ds_asymmetric){int i=(int)(l.selected-l.start);if(dx<0&&i==2)i=1;if(dx>0&&i==1)i=2;if(dy<0)i=i==3?1:(i==1||i==2)?0:i;if(dy>0)i=i==0?1:(i==1||i==2)?3:i;n=(int64_t)l.start+i;}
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
 for(unsigned i=0;i<l->visible;i++){PlzRect r=plz_menu_visual_tile_rect(l,i);if(r.w<40||r.h<40)continue;if(px>=r.x&&px<r.x+r.w&&py>=r.y&&py<r.y+r.h){*entry=l->start+i;return true;}}
 /* Larger touch targets consume only gaps between actual visible tiles. */
 if(l->touch_pct>100&&px>=l->grid.x&&px<l->grid.x+l->grid.w&&py>=l->grid.y&&py<l->grid.y+l->grid.h){
  int best=2147483647;unsigned slot=0;
  for(unsigned i=0;i<l->visible;i++){PlzRect r=plz_menu_visual_tile_rect(l,i);if(r.w<40||r.h<40)continue;int pad=(int)(l->touch_pct-100)/3;
   if(px>=r.x-pad&&px<r.x+r.w+pad&&py>=r.y-pad&&py<r.y+r.h+pad){int dx=px-r.x-r.w/2,dy=py-r.y-r.h/2,d=dx*dx+dy*dy;if(d<best){best=d;slot=i;}}}
  if(best<2147483647){*entry=l->start+slot;return true;}
 }
 return false;
}
static bool contains(PlzRect r,int x,int y){return r.w>0&&r.h>0&&x>=r.x&&y>=r.y&&x<r.x+r.w&&y<r.y+r.h;}
static bool map_point(int x,int y,int w,int h,int*px,int*py){
 if(w<=0||h<=0)return false;
 int64_t vw=w,vh=h;if(vw*PLZ_VIEW_H>vh*PLZ_VIEW_W)vw=vh*PLZ_VIEW_W/PLZ_VIEW_H;else vh=vw*PLZ_VIEW_H/PLZ_VIEW_W;
 int64_t ox=(w-vw)/2,oy=(h-vh)/2;if(!vw||!vh||x<ox||y<oy||x>=ox+vw||y>=oy+vh)return false;
 *px=(int)(((int64_t)x-ox)*PLZ_VIEW_W/vw);*py=(int)(((int64_t)y-oy)*PLZ_VIEW_H/vh);return true;
}
static bool prev_page(const PlzMenuLayout*l){return l->start>0;}
static bool next_page(const PlzMenuLayout*l){return l->start+l->visible<l->count;}
bool plz_menu_page_touch(const PlzMenuLayout*l,int x,int y,int w,int h,int*direction){
 int px,py;if(!l||!direction||!map_point(x,y,w,h,&px,&py))return false;
 int pad=l->touch_pct>100?(int)(l->touch_pct-100)/4:0;PlzRect a=l->page_prev,b=l->page_next;
 a.x-=pad;a.y-=pad;a.w+=2*pad;a.h+=2*pad;b.x-=pad;b.y-=pad;b.w+=2*pad;b.h+=2*pad;
 if(prev_page(l)&&contains(a,px,py)){*direction=-1;return true;}
 if(next_page(l)&&contains(b,px,py)){*direction=1;return true;}return false;
}
bool plz_menu_down_to_dock(const PlzMenuLayout*l){
 if(!l||!l->count)return true;
 if(l->rows==1)return true;
 unsigned local=(unsigned)(l->selected-l->start);
 if(l->column_major)return l->selected%l->rows==l->rows-1||l->selected+1>=l->count;
 if(l->ds_asymmetric)return local==3||(local==0?l->start+1>=l->count:l->start+3>=l->count);
 return local/l->cols>=l->rows-1||l->selected+l->cols>=l->count;
}
bool plz_menu_enter_dock(const PlzMenuLayout*l,int dx,int dy){
 if(!l||!(l->toolbar?l->toolbar->count:plz_dock_count(l->style)))return false;
 /* 3DS controls are a vertical column on the left. From the first visible
  * app column, Left reaches those controls; Down is also an accessible route. */
 if(!l->custom&&l->style==PLZ_3DS&&dx<0&&(!l->count||l->selected-l->start<l->rows))return true;
 return dy>0&&plz_menu_down_to_dock(l);
}
unsigned plz_menu_dock_step(PlzStyle style,unsigned selected,int dx,int dy,bool*back){
 if(back)*back=false;
 unsigned n=plz_dock_count(style);if(!n)return 0;selected%=n;
 if(style==PLZ_3DS){if(dx>0){if(back)*back=true;return selected;}if(dy)selected=(selected+(dy<0?n-1:1))%n;}
 else{if(dy<0){if(back)*back=true;return selected;}if(dx)selected=(selected+(dx<0?n-1:1))%n;}
 return selected;
}
void plz_menu_apply_accessibility(PlzMenuLayout*l,unsigned text,unsigned ui,unsigned icon,unsigned touch,bool outline,bool hints){
 if(!l)return;
 l->text_pct=text<100?100:text>140?140:text;l->ui_pct=ui<80?80:ui>125?125:ui;l->access_icon_pct=icon<70?70:icon>120?120:icon;l->touch_pct=touch<100?100:touch>150?150:touch;l->strong_outline=outline;l->show_hints=hints;
 /* Size changes are within original cells: scale down the tile, or use nearly
    all existing spacing for larger controls. Don't alter index geometry. */
 if(l->ui_pct!=100){for(unsigned i=0;i<l->capacity;i++){PlzRect*r=&l->tiles[i];int inset=l->ui_pct<100?(int)(100-l->ui_pct)/4:l->custom?0:-(int)(l->ui_pct-100)/8;if(r->w+(-2*inset)>40&&r->h+(-2*inset)>40){r->x+=inset;r->y+=inset;r->w-=2*inset;r->h-=2*inset;}}}
}
void plz_menu_apply_motion(PlzMenuLayout*l,size_t previous,uint64_t elapsed,unsigned duration,bool reduced){
 if(!l)return;
 l->motion_direction=previous<l->selected?1:previous>l->selected?-1:0;
 if(l->scrolling){unsigned step=l->column_major?l->rows:1;size_t columns=(l->count+step-1)/step,col=previous/step,half=l->cols/2,first=col>half?col-half:0,max=columns>l->cols?columns-l->cols:0;if(first>max)first=max;l->motion_window=first*step!=l->start;l->motion_shift=first*step<l->start?1:first*step>l->start?-1:0;}
 else{l->motion_window=previous/l->capacity!=l->page;l->motion_shift=0;}
 l->motion_permille=plz_motion_progress(elapsed,duration,reduced||!l->motion_direction);
}
unsigned plz_motion_progress(uint64_t elapsed,unsigned duration,bool reduced){return reduced||!duration||elapsed>=duration?1000u:(unsigned)(elapsed*1000u/duration);}
void plz_menu_apply_scene_motion(PlzMenuLayout*l,uint64_t elapsed,unsigned duration,bool reduced){if(l)l->scene_permille=plz_motion_progress(elapsed,duration,reduced);}
void plz_menu_toolbar_focus_step(PlzToolbarFocusMotion*m,PlzMenuLayout*l,uint64_t now,unsigned duration,bool reduced){
 if(!m)return;
 if(!l||!l->dock_focus||!l->toolbar||l->dock_selected>=l->toolbar->count){m->active=false;if(l)l->toolbar_focus_permille=1000;return;}
 if(!m->active||m->style!=l->style||m->slot!=l->dock_selected){m->active=true;m->style=l->style;m->slot=l->dock_selected;m->started_ms=now;m->settled=false;}
 /* Reduced motion settles immediately, even if later toggled off while
    focus stays put. No selection, geometry or hit area changes. */
 if(reduced||!duration||now<m->started_ms){m->settled=true;l->toolbar_focus_permille=1000;return;}
 l->toolbar_focus_permille=m->settled?1000:plz_motion_progress(now-m->started_ms,duration,false);if(l->toolbar_focus_permille==1000)m->settled=true;
}
void plz_menu_apply_feedback_motion(PlzMenuLayout*l,size_t slot,uint64_t elapsed,unsigned duration,bool reduced){if(l){l->feedback_slot=slot;l->feedback_permille=slot<l->count?plz_motion_progress(elapsed,duration,reduced):1000;}}
void plz_menu_background_phase(PlzMenuLayout*l,uint64_t elapsed,bool enabled){if(l){l->animate_background=enabled;l->background_phase=(unsigned)(elapsed%8000u)/20u;}}
static uint32_t blend(uint32_t a,uint32_t b,unsigned mix){unsigned v=0;for(unsigned i=0;i<3;i++){unsigned n=((a>>(8*i)&255u)*(255-mix)+(b>>(8*i)&255u)*mix)/255;v|=n<<(8*i);}return v;}
static void R(const PlzPaint*p,int x,int y,int w,int h,int radius,uint32_t c){if(w>0&&h>0)p->rect(p->ctx,(PlzRect){x,y,w,h},radius,c);}
static void T(const PlzPaint*p,int x,int y,int w,int h,int size,uint32_t c,PlzTextAlign a,const char*label){if(w>0&&h>0)p->text(p->ctx,(PlzRect){x,y,w,h},size,c,a,label?label:"");}
typedef struct {const PlzPaint*base;unsigned text_pct;} AccessiblePaint;
static void a_rect(void*ctx,PlzRect r,int radius,uint32_t color){AccessiblePaint*a=ctx;a->base->rect(a->base->ctx,r,radius,color);}
static void a_text(void*ctx,PlzRect r,int size,uint32_t color,PlzTextAlign align,const char*label){AccessiblePaint*a=ctx;int px=size*(int)a->text_pct/100;if(px>r.h)px=r.h;if(px<1)px=1;a->base->text(a->base->ctx,r,px,color,align,label);}
static void a_image(void*ctx,PlzRect r,int radius,const uint8_t*rgba,unsigned w,unsigned h){AccessiblePaint*a=ctx;a->base->image(a->base->ctx,r,radius,rgba,w,h);}
static int scaled_icon(const PlzMenuLayout*l,int d,int max){int n=d*(int)(l->access_icon_pct?l->access_icon_pct:100)/100;return n>max?max:n;}
static PlzRect animated_tile(const PlzMenuLayout*l,PlzRect r,bool active){
 if(l->motion_permille>=1000||!l->motion_direction||(!active&&!l->motion_window))return r;
 unsigned left=1000-l->motion_permille;left=left*left/1000;int inset=active?(int)(left*6/1000):0;
 if(l->scrolling&&l->motion_shift){
  /* Translate the actual visible window by a full column, including all
     overlapping entries. Crop only the edge tile frame, never stretch art.
     Fast multi-column jumps animate one column, avoiding a blank viewport. */
  int offset=(int)(left*(unsigned)(l->grid.w/(int)l->cols)/1000)*l->motion_shift;
  r.x+=offset;int right=l->grid.x+l->grid.w;
  if(r.x<l->grid.x){r.w-=l->grid.x-r.x;r.x=l->grid.x;}
  if(r.x+r.w>right)r.w=right-r.x;
  if(r.w<40)return(PlzRect){0,0,0,0};
  r.x+=inset;r.w-=2*inset;r.y+=inset;r.h-=2*inset;return r;
 }
 int offset=l->motion_window?(int)(left*4u/1000):0;
 /* Page/selection transitions stay within a fixed tile hit area. */
 r.x+=inset+(l->motion_direction>0?offset:0);r.w-=2*inset+offset;r.y+=inset;r.h-=2*inset;return r;
}
PlzRect plz_menu_visual_tile_rect(const PlzMenuLayout*l,unsigned local){
 if(!l||(unsigned)l->style>=PLZ_STYLE_COUNT||local>=l->capacity||local>=PLZ_VIEW_TILES)return(PlzRect){0,0,0,0};
 PlzRect r=animated_tile(l,l->tiles[local],!l->dock_focus&&l->start+local==l->selected);
 if(r.w<40||r.h<40)return r;
 static const unsigned amplitude[]={7,2,4,8,4,5};
 unsigned remaining=l->scene_permille<1000?1000-l->scene_permille:0;
 unsigned smooth=remaining*remaining/1000;
 int inset=(int)(smooth*amplitude[l->style]/1000);
 if(l->feedback_slot==l->start+local&&l->feedback_permille<1000){
  unsigned f=l->feedback_permille,triangle=f<350?f*1000/350:(1000-f)*1000/650;
  inset+=(int)(triangle*4/1000);
 }
 /* Always fit the existing tile cell. Never create an invisible or overlapping hit target. */
 if(r.w-2*inset>=40&&r.h-2*inset>=40){r.x+=inset;r.y+=inset;r.w-=2*inset;r.h-=2*inset;}
 return r;
}
/* Folder detail thumbnails are painted after the tile; use the same icon
 * geometry as the underlying painter so DS horizontal names stay unobscured. */
bool plz_menu_folder_decorations(const PlzMenuLayout*l,unsigned local,size_t count,PlzFolderDecorations*out){
 if(!out)return false;
 memset(out,0,sizeof *out);if(!l||local>=l->visible)return false;
 PlzRect r=plz_menu_visual_tile_rect(l,local);if(r.w<48||r.h<40)return false;
 bool active=!l->dock_focus&&l->start+local==l->selected;int b=active?(l->strong_outline?8:5):2;
 PlzRect icon={0};int d=0,max=0;
 if(l->custom){b=active?(int)l->border+(l->strong_outline?2:0):2;d=r.h-(int)l->title_px-8-2*b-8;if(d>r.w-2*b-8)d=r.w-2*b-8;max=d;d=scaled_icon(l,d*(int)l->icon_scale/100,max);icon=(PlzRect){r.x+(r.w-d)/2,r.y+b+4,d,d};}
 else if(l->style==PLZ_DS&&l->ds_asymmetric){d=scaled_icon(l,r.h-26,r.h-20);icon=(PlzRect){r.x+12,r.y+(r.h-d)/2,d,d};}
 else if(l->style==PLZ_WII){max=r.h-35;d=scaled_icon(l,max*90/100,max);icon=(PlzRect){r.x+(r.w-d)/2,r.y+7,d,d};}
 else if(l->style==PLZ_DS){d=r.h-38;if(d>r.w-16)d=r.w-16;if(d>240)d=240;max=d;d=scaled_icon(l,d*90/100,max);icon=(PlzRect){r.x+(r.w-d)/2,r.y+(r.h-26-d)/2,d,d};}
 else if(l->style==PLZ_SWITCH||l->style==PLZ_SWITCH_2){d=r.w-2*b-10;if(d>r.h-2*b-10)d=r.h-2*b-10;max=r.w-2*b-4;if(max>r.h-2*b-4)max=r.h-2*b-4;d=scaled_icon(l,d,max);icon=(PlzRect){r.x+(r.w-d)/2,r.y+(r.h-d)/2,d,d};}
 else{d=r.h-42;if(d>r.w-18)d=r.w-18;max=r.h-36;if(max>r.w-12)max=r.w-12;d=scaled_icon(l,d,max);icon=(PlzRect){r.x+(r.w-d)/2,r.y+7,d,d};}
 int w=count>=1000?42:count>=100?36:24;
 if(l->style==PLZ_DS&&l->ds_asymmetric){if(icon.w<w+4)return false;out->badge=(PlzRect){icon.x+icon.w-w-2,icon.y+2,w,20};}
 else{if(w>r.w-10)w=r.w-10;out->badge=(PlzRect){r.x+r.w-w-5,r.y+5,w,20};}
 if(icon.w>=64&&icon.h>=64){int side=icon.w/5;if(side>20)side=20;if(side<12)side=12;int ox=icon.x+(icon.w-2*side)/2,oy=icon.y+icon.h-2*side-icon.h/9;
  for(unsigned j=0;j<4;j++)out->preview[j]=(PlzRect){ox+(int)(j%2)*side,oy+(int)(j/2)*side,side-1,side-1};}
 return true;
}
static void arrow(const PlzPaint*p,PlzRect r,int dir,bool enabled,uint32_t card,uint32_t accent,uint32_t muted){
 uint32_t fill=enabled?accent:blend(card,muted,34),ink=enabled?card:muted;
 R(p,r.x,r.y,r.w,r.h,12,fill);int d=r.h<r.w?r.h:r.w;
 int cx=r.x+r.w/2,cy=r.y+r.h/2,span=d/4;
 for(int j=0;j<=span;j++){int x=cx+dir*(j-span/2);int dy=span-j;R(p,x-2,cy-dy-2,4,5,2,ink);R(p,x-2,cy+dy-2,4,5,2,ink);}
}
bool plz_menu_progress_visible(const PlzMenuProgress*p){
 return p&&(p->scan!=PLZ_PROGRESS_SCAN_NONE||p->repair||p->wallpaper||(p->art_known&&(p->ready||p->queued||p->loading||p->failed||p->not_requested))||p->gpu_dropped||p->gpu_glyph_deferred);
}
PlzRect plz_menu_progress_bounds(const PlzMenuLayout*l){
 if(!l||!plz_menu_progress_visible(l->progress))return(PlzRect){0,0,0,0};
 if(l->custom){PlzRect q=l->status;return(PlzRect){q.x+5,q.y+2,q.w/2-9,q.h-4};}
 switch(l->style){case PLZ_WII:return(PlzRect){20,682,1240,34};case PLZ_DS:return(PlzRect){20,664,1240,34};case PLZ_3DS:return(PlzRect){20,684,1240,32};case PLZ_WII_U:return(PlzRect){20,694,1240,24};case PLZ_SWITCH:return(PlzRect){40,78,1200,32};case PLZ_SWITCH_2:return l->original_grid?(PlzRect){40,629,1200,25}:(PlzRect){40,78,1200,32};default:return(PlzRect){0};}
}
static int progress_font(const PlzMenuLayout*l,PlzRect r,const char*s,int desired){
 unsigned pct=l->text_pct?l->text_pct:100,chars=(unsigned)strlen(s);
 if(!chars)return desired;
 /* Conservative width bound for ASCII counters, then the existing raster
    still clips and ellipsizes safely. Never expand outside reserved strip. */
 unsigned fit=(unsigned)r.w*10000u/(65u*chars*pct);
 return fit<(unsigned)desired?(fit>7?(int)fit:7):desired;
}
static void progress_text(const PlzMenuLayout*l,const PlzPaint*p,PlzRect r,uint32_t color,const char*s,int desired){
 if(s&&*s)T(p,r.x,r.y,r.w,r.h,progress_font(l,r,s,desired),color,PLZ_TEXT_LEFT,s);
}
static void progress_strip(const PlzMenuLayout*l,const PlzPaint*p,uint32_t card,uint32_t txt,uint32_t accent){
 const PlzMenuProgress*m=l->progress;PlzRect q=plz_menu_progress_bounds(l);if(!q.w||!q.h||!m)return;
 const char*scan=m->scan==PLZ_PROGRESS_SCAN_QUICK?"Quick scan":m->scan==PLZ_PROGRESS_SCAN_BACKGROUND?"Background scan":m->scan==PLZ_PROGRESS_SCAN_FULL?"Full scan":m->scan==PLZ_PROGRESS_SCAN_PARTIAL?"Partial scan":m->scan==PLZ_PROGRESS_SCAN_CAPPED?"Scan limit reached":"";
 char primary[144]={0},art[144]={0},gpu[96]={0};
 if(m->scan!=PLZ_PROGRESS_SCAN_NONE)snprintf(primary,sizeof primary,"%s%s: %" PRIu64 " visited / %" PRIu64 " candidates",m->repair?"Repairing art | ":"",scan,m->visited,m->candidates);
 else if(m->repair)snprintf(primary,sizeof primary,"Repairing artwork cache");
 else if(m->wallpaper)snprintf(primary,sizeof primary,"Loading theme artwork");
 if(m->art_known)snprintf(art,sizeof art,"Visible app art: %zu ready / %zu queued / %zu loading / %zu failed / %zu not requested",m->ready,m->queued,m->loading,m->failed,m->not_requested);
 if(m->gpu_dropped||m->gpu_glyph_deferred)snprintf(gpu,sizeof gpu,"GPU last frame: %u dropped / %u glyphs deferred",m->gpu_dropped,m->gpu_glyph_deferred);
 if(!*primary&&*gpu){snprintf(primary,sizeof primary,"%s",gpu);gpu[0]=0;}
 R(p,q.x,q.y,q.w,q.h,5,card);R(p,q.x,q.y,q.w,2,1,accent);
 if(l->custom){
  /* Arbitrary user geometry can legally be very narrow. Keep the existing
     clock/notice/actions, use compact exact counters in the brand half. */
  if(m->scan!=PLZ_PROGRESS_SCAN_NONE)snprintf(primary,sizeof primary,"%s V%" PRIu64 " C%" PRIu64,m->repair?"Repair + scan":scan,m->visited,m->candidates);
  if(m->art_known)snprintf(art,sizeof art,"Art R%zu Q%zu L%zu F%zu U%zu",m->ready,m->queued,m->loading,m->failed,m->not_requested);
  int h=q.h/2;progress_text(l,p,(PlzRect){q.x+3,q.y+2,q.w-6,h-2},txt,*primary?primary:"Plaza-NX2",12);progress_text(l,p,(PlzRect){q.x+3,q.y+h,q.w-6,q.h-h},txt,*art?art:gpu,12);return;
 }
 if(*gpu&&*primary){size_t used=strlen(primary);if(used+40<sizeof primary)snprintf(primary+used,sizeof primary-used," | GPU last: %u dropped / %u glyphs deferred",m->gpu_dropped,m->gpu_glyph_deferred);}
 if(*primary&&*art){
  int w=q.w*42/100;progress_text(l,p,(PlzRect){q.x+8,q.y+2,w-12,q.h-3},txt,primary,15);R(p,q.x+w,q.y+5,1,q.h-10,0,accent);
  progress_text(l,p,(PlzRect){q.x+w+8,q.y+2,q.w-w-16,q.h-3},txt,art,15);
 }else progress_text(l,p,(PlzRect){q.x+8,q.y+2,q.w-16,q.h-3},txt,*primary?primary:art,15);
}
static void page_controls(const PlzMenuLayout*l,const PlzPaint*p,uint32_t card,uint32_t txt,uint32_t accent,uint32_t muted){
 bool prev=prev_page(l),next=next_page(l);char label[100];PlzRect q=l->page_label;
 if(l->scrolling)snprintf(label,sizeof label,q.w<320?"Items %zu-%zu/%zu":"Items %zu-%zu of %zu",l->count?l->start+1:0,l->start+l->visible,l->count);
 else if(l->custom&&q.w<90)snprintf(label,sizeof label,"%u/%u",l->page+1,l->pages);
 else if(q.w<235)snprintf(label,sizeof label,"Page %u / %u",l->page+1,l->pages);
 else snprintf(label,sizeof label,"Page %u of %u%s",l->page+1,l->pages,l->pages==1?"":!prev?"  | First":!next?"  | Last":"");
 /* Page numbers must not be ellipsized at maximum text scale. Bound
  * the base size against the exact available width and digit count. */
 int page_px=q.w<200?18:22;
 int fit=(int)((unsigned)q.w*10000u/(65u*(unsigned)strlen(label)*(l->text_pct?l->text_pct:100u)));
 if(fit<page_px)page_px=fit>8?fit:8;
 T(p,q.x,q.y,q.w,q.h,page_px,txt,PLZ_TEXT_CENTER,label);
 q=l->page_track;if(q.w>0&&q.h>0){R(p,q.x,q.y,q.w,q.h,q.h/2,blend(card,muted,85));
  int width=l->scrolling&&l->count?(int)((uint64_t)q.w*l->visible/l->count):(int)(q.w/l->pages);if(width<8)width=8;if(width>q.w)width=q.w;
  size_t position=l->scrolling?l->start:l->page,max=l->scrolling?l->count-l->visible:l->pages-1;
  int x=q.x+(max?(int)((uint64_t)(q.w-width)*position/max):0);R(p,x,q.y,width,q.h,q.h/2,accent);
 }
 arrow(p,l->page_prev,-1,prev,card,accent,muted);arrow(p,l->page_next,1,next,card,accent,muted);
 q=l->page_hint;if(l->style==PLZ_3DS&&!l->custom&&plz_menu_progress_visible(l->progress))q=(PlzRect){930,149,294,30};if(l->show_hints&&q.w>=75){char hint[128];const char*page=l->page_hint_text?l->page_hint_text:"L / R Pages";const char*search=l->search_hint_text?l->search_hint_text:"- Search";
  if(q.w>=220)snprintf(hint,sizeof hint,"%s   %s",page,search);else snprintf(hint,sizeof hint,"%s",page);
  T(p,q.x,q.y,q.w,q.h,q.w<160?16:18,muted,PLZ_TEXT_CENTER,hint);
 }
}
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
/* Immutable original Plaza art, compiled as pixels. No startup decode. */
#include "polished_art/gear.inc"
_Static_assert(sizeof plz_art_gear==PLZ_POLISHED_ART_SIDE*PLZ_POLISHED_ART_SIDE*4,"art dimensions");
#include "polished_art/book.inc"
_Static_assert(sizeof plz_art_book==PLZ_POLISHED_ART_SIDE*PLZ_POLISHED_ART_SIDE*4,"art dimensions");
#include "polished_art/search.inc"
_Static_assert(sizeof plz_art_search==PLZ_POLISHED_ART_SIDE*PLZ_POLISHED_ART_SIDE*4,"art dimensions");
#include "polished_art/folder.inc"
_Static_assert(sizeof plz_art_folder==PLZ_POLISHED_ART_SIDE*PLZ_POLISHED_ART_SIDE*4,"art dimensions");
#include "polished_art/star.inc"
_Static_assert(sizeof plz_art_star==PLZ_POLISHED_ART_SIDE*PLZ_POLISHED_ART_SIDE*4,"art dimensions");
#include "polished_art/music.inc"
_Static_assert(sizeof plz_art_music==PLZ_POLISHED_ART_SIDE*PLZ_POLISHED_ART_SIDE*4,"art dimensions");
#include "polished_art/museum.inc"
_Static_assert(sizeof plz_art_museum==PLZ_POLISHED_ART_SIDE*PLZ_POLISHED_ART_SIDE*4,"art dimensions");
#include "polished_art/controller.inc"
_Static_assert(sizeof plz_art_controller==PLZ_POLISHED_ART_SIDE*PLZ_POLISHED_ART_SIDE*4,"art dimensions");
#include "polished_art/monitor.inc"
_Static_assert(sizeof plz_art_monitor==PLZ_POLISHED_ART_SIDE*PLZ_POLISHED_ART_SIDE*4,"art dimensions");
#include "polished_art/storage.inc"
_Static_assert(sizeof plz_art_storage==PLZ_POLISHED_ART_SIDE*PLZ_POLISHED_ART_SIDE*4,"art dimensions");
#include "polished_art/refresh.inc"
_Static_assert(sizeof plz_art_refresh==PLZ_POLISHED_ART_SIDE*PLZ_POLISHED_ART_SIDE*4,"art dimensions");
#include "polished_art/palette.inc"
_Static_assert(sizeof plz_art_palette==PLZ_POLISHED_ART_SIDE*PLZ_POLISHED_ART_SIDE*4,"art dimensions");
static const uint8_t*const polished_art[PLZ_POLISHED_ART_COUNT]={plz_art_gear,plz_art_book,plz_art_search,plz_art_folder,plz_art_star,plz_art_music,plz_art_museum,plz_art_controller,plz_art_monitor,plz_art_storage,plz_art_refresh,plz_art_palette};
/* Approved original console-family illustrations, not exact hardware diagrams or backend claims. */
#include "console_art/nes.inc"
_Static_assert(sizeof plz_console_nes==PLZ_POLISHED_ART_SIDE*PLZ_POLISHED_ART_SIDE*4,"console art dimensions");
#include "console_art/snes.inc"
_Static_assert(sizeof plz_console_snes==PLZ_POLISHED_ART_SIDE*PLZ_POLISHED_ART_SIDE*4,"console art dimensions");
#include "console_art/n64.inc"
_Static_assert(sizeof plz_console_n64==PLZ_POLISHED_ART_SIDE*PLZ_POLISHED_ART_SIDE*4,"console art dimensions");
#include "console_art/gamecube.inc"
_Static_assert(sizeof plz_console_gamecube==PLZ_POLISHED_ART_SIDE*PLZ_POLISHED_ART_SIDE*4,"console art dimensions");
#include "console_art/wii.inc"
_Static_assert(sizeof plz_console_wii==PLZ_POLISHED_ART_SIDE*PLZ_POLISHED_ART_SIDE*4,"console art dimensions");
#include "console_art/ds.inc"
_Static_assert(sizeof plz_console_ds==PLZ_POLISHED_ART_SIDE*PLZ_POLISHED_ART_SIDE*4,"console art dimensions");
#include "console_art/3ds.inc"
_Static_assert(sizeof plz_console_3ds==PLZ_POLISHED_ART_SIDE*PLZ_POLISHED_ART_SIDE*4,"console art dimensions");
#include "console_art/gb.inc"
_Static_assert(sizeof plz_console_gb==PLZ_POLISHED_ART_SIDE*PLZ_POLISHED_ART_SIDE*4,"console art dimensions");
#include "console_art/gbc.inc"
_Static_assert(sizeof plz_console_gbc==PLZ_POLISHED_ART_SIDE*PLZ_POLISHED_ART_SIDE*4,"console art dimensions");
#include "console_art/gba.inc"
_Static_assert(sizeof plz_console_gba==PLZ_POLISHED_ART_SIDE*PLZ_POLISHED_ART_SIDE*4,"console art dimensions");
#include "console_art/ps1.inc"
_Static_assert(sizeof plz_console_ps1==PLZ_POLISHED_ART_SIDE*PLZ_POLISHED_ART_SIDE*4,"console art dimensions");
#include "console_art/ps2.inc"
_Static_assert(sizeof plz_console_ps2==PLZ_POLISHED_ART_SIDE*PLZ_POLISHED_ART_SIDE*4,"console art dimensions");
#include "console_art/psp.inc"
_Static_assert(sizeof plz_console_psp==PLZ_POLISHED_ART_SIDE*PLZ_POLISHED_ART_SIDE*4,"console art dimensions");
#include "console_art/genesis.inc"
_Static_assert(sizeof plz_console_genesis==PLZ_POLISHED_ART_SIDE*PLZ_POLISHED_ART_SIDE*4,"console art dimensions");
#include "console_art/atari.inc"
_Static_assert(sizeof plz_console_atari==PLZ_POLISHED_ART_SIDE*PLZ_POLISHED_ART_SIDE*4,"console art dimensions");
#include "console_art/library.inc"
_Static_assert(sizeof plz_console_library==PLZ_POLISHED_ART_SIDE*PLZ_POLISHED_ART_SIDE*4,"console art dimensions");
static const uint8_t*const console_art[PLZ_CONSOLE_ART_COUNT]={plz_console_nes,plz_console_snes,plz_console_n64,plz_console_gamecube,plz_console_wii,plz_console_ds,plz_console_3ds,plz_console_gb,plz_console_gbc,plz_console_gba,plz_console_ps1,plz_console_ps2,plz_console_psp,plz_console_genesis,plz_console_atari,plz_console_library};
const uint8_t*plz_console_icon_art(unsigned id){return id<PLZ_CONSOLE_ART_COUNT?console_art[id]:NULL;}
int plz_polished_art_index(const uint8_t*p,unsigned w,unsigned h){
 if(!p||w!=PLZ_POLISHED_ART_SIDE||h!=PLZ_POLISHED_ART_SIDE)return -1;
 for(unsigned i=0;i<PLZ_POLISHED_ART_COUNT;i++)if(p==polished_art[i])return (int)i;
 for(unsigned i=0;i<PLZ_CONSOLE_ART_COUNT;i++)if(p==console_art[i])return (int)(PLZ_POLISHED_ART_COUNT+i);
 return -1;
}
static const uint8_t*system_art(PlzSystemIcon icon){
 switch(icon){
 case PLZ_SYS_SETTINGS:return plz_art_gear;
 case PLZ_SYS_LIBRARY:return plz_art_book;
 case PLZ_SYS_SEARCH:return plz_art_search;
 case PLZ_SYS_FOLDER:case PLZ_SYS_FOLDER_OPEN:return plz_art_folder;
 case PLZ_SYS_STAR:case PLZ_SYS_FAVOURITE:return plz_art_star;
 case PLZ_SYS_AUDIO:return plz_art_music;
 case PLZ_SYS_MUSEUM:return plz_art_museum;
 case PLZ_SYS_GAMES:case PLZ_SYS_CONTROL:return plz_art_controller;
 case PLZ_SYS_LAYOUT:case PLZ_SYS_MONITOR:return plz_art_monitor;
 case PLZ_SYS_STORAGE:return plz_art_storage;
 case PLZ_SYS_REFRESH:return plz_art_refresh;
 case PLZ_SYS_THEME:return plz_art_palette;
 default:return NULL;
 }
}
static bool use_color_art(uint32_t color,uint32_t surface){
 /* Keep high-contrast and alternate color-vision accessibility palettes
    and disabled-state monochrome glyphs as before. */
 return surface!=0x202020&&surface!=0x000000&&color!=0xffdd44&&color!=0x56b4e9&&color!=0xe69f00&&color!=0xcc79a7;
}
static void dock_glyph(const PlzPaint*p,PlzDockAction a,PlzRect r,uint32_t color,uint32_t card){
 if(p->image&&(unsigned)a<PLZ_SYS_ICON_COUNT){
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
 case PLZ_DOCK_PLAYER:case PLZ_DOCK_AUDIO:R(p,x+w/2,y+h/9,w/7,h*3/5,2,color);R(p,x+w/3,y+h/9,w/2,h/6,2,color);R(p,x+w/8,y+h/2,w*4/9,h*4/9,h/5,color);break;
 case PLZ_DOCK_SETTINGS:R(p,x+w/3,y,w/3,h,3,color);R(p,x,y+h/3,w,h/3,3,color);R(p,x+w/8,y+h/8,w*3/4,h*3/4,w/3,color);R(p,x+w*3/8,y+h*3/8,w/4,h/4,w/8,card);break;
 case PLZ_DOCK_GAMES:R(p,x,y+h/4,w,h/2,h/4,color);R(p,x+w/5,y+h/3,w/9,h/3,2,card);R(p,x+w/8,y+h*4/9,w/3,h/8,2,card);R(p,x+w*2/3,y+h/3,w/8,h/8,w/16,card);R(p,x+w*4/5,y+h/2,w/8,h/8,w/16,card);break;
 case PLZ_DOCK_FAVOURITES:R(p,x+w/3,y,w/3,h,3,color);R(p,x,y+h/3,w,h/3,3,color);R(p,x+w/5,y+h/5,w*3/5,h*3/5,w/5,color);break;
 case PLZ_DOCK_SEARCH:R(p,x+w/5,y+h/8,w/2,h/2,w/4,color);R(p,x+w/5+3,y+h/8+3,w/2-6,h/2-6,w/5,card);R(p,x+w/2,y+h/2,w/6,h/3,2,color);break;
 case PLZ_DOCK_STEAM_LIBRARY:case PLZ_DOCK_PC_CENTER:case PLZ_DOCK_ADDON_MANAGER:case PLZ_DOCK_UPDATE_CENTER:case PLZ_DOCK_CONTROLLER:case PLZ_DOCK_STORE:case PLZ_DOCK_FILES:case PLZ_DOCK_MONITOR:case PLZ_DOCK_HISTORY:case PLZ_DOCK_EMULATORS:case PLZ_DOCK_KAIHEN:R(p,x+w/5,y+h/5,w*3/5,h*3/5,w/5,color);R(p,x+w/3,y+h/3,w/3,h/3,w/8,card);break;
 case PLZ_DOCK_TOOLS:for(int i=0;i<3;i++){R(p,x,y+i*h/3+4,w,h/7,2,color);R(p,x+(i==1?w/4:w*2/3),y+i*h/3,w/6,h/3,2,color);}break;
 }
}
/* Original architectural museum glyph; primitive geometry, no texture decode. */
static void museum_glyph(const PlzPaint*p,PlzRect r,uint32_t color){
 int x=r.x,y=r.y,w=r.w,h=r.h;
 R(p,x+w/6,y+h/8,w*2/3,h/8,2,color);
 R(p,x+w/10,y+h/4,w*4/5,h/9,2,color);
 for(int i=0;i<3;i++)R(p,x+w*(2+3*i)/12,y+h*3/8,w/9,h*7/16,1,color);
 R(p,x+w/10,y+h*7/8,w*4/5,h/10,2,color);
}
/* Same original monitor pictogram used on the built-in tile and toolbar. */
static void monitor_glyph(const PlzPaint*p,PlzRect r,uint32_t color,uint32_t surface){
 int x=r.x,y=r.y,w=r.w,h=r.h;
 R(p,x+w/16,y+h/10,w*7/8,h*5/8,3,color);
 R(p,x+w/8,y+h/6,w*3/4,h/2,1,surface);
 R(p,x+w/4,y+h*4/9,w/8,h/6,1,color);
 R(p,x+w*7/16,y+h/3,w/8,h*5/18,1,color);
 R(p,x+w*5/8,y+h/4,w/8,h*13/36,1,color);
 R(p,x+w*5/12,y+h*3/4,w/6,h/8,1,color);
 R(p,x+w/4,y+h*7/8,w/2,h/12,1,color);
}
/* Original shopping bag mark; not a download/installation promise. */
static void store_glyph(const PlzPaint*p,PlzRect r,uint32_t color,uint32_t surface){
 int x=r.x,y=r.y,w=r.w,h=r.h;
 R(p,x+w/3,y+h/12,w/3,h/3,w/7,color);
 R(p,x+w*5/12,y+h/6,w/6,h/5,w/12,surface);
 R(p,x+w/8,y+h/3,w*3/4,h*7/12,3,color);
 R(p,x+w/5,y+h*5/12,w*3/5,h*5/12,2,surface);
 R(p,x+w/3,y+h*7/12,w/3,h/9,1,color);
}
void plz_system_icon_paint(const PlzPaint*p,PlzSystemIcon icon,PlzRect r,uint32_t color,uint32_t surface,PlzSystemIconState state){
 if(!p||!p->rect||((unsigned)icon>=PLZ_SYS_ICON_COUNT&&icon!=PLZ_SYS_MUSEUM&&icon!=PLZ_SYS_MONITOR&&icon!=PLZ_SYS_STORE)||r.w<4||r.h<4)return;
 if(state==PLZ_SYS_DISABLED)color=blend(color,surface,170);
 if(state==PLZ_SYS_FOCUSED){R(p,r.x,r.y,r.w,r.h,7,color);R(p,r.x+2,r.y+2,r.w-4,r.h-4,5,surface);r.x+=4;r.y+=4;r.w-=8;r.h-=8;}
 else if(state==PLZ_SYS_PRESSED){R(p,r.x,r.y,r.w,r.h,7,blend(color,surface,100));r.x+=3;r.y+=3;r.w-=6;r.h-=6;}
 if(r.w<4||r.h<4)return;
 if(p->image&&state!=PLZ_SYS_DISABLED&&r.w>=20&&r.h>=20&&use_color_art(color,surface)){
  const uint8_t*art=system_art(icon);
  if(art){p->image(p->ctx,r,0,art,PLZ_POLISHED_ART_SIDE,PLZ_POLISHED_ART_SIDE);return;}
 }
 if(icon==PLZ_SYS_MUSEUM){museum_glyph(p,r,color);return;}
 if(icon==PLZ_SYS_MONITOR){monitor_glyph(p,r,color,surface);return;}
 if(icon==PLZ_SYS_STORE){store_glyph(p,r,color,surface);return;}
 if(p->image){dock_glyph(p,(PlzDockAction)icon,r,color,surface);return;}
 /* No-font fallback when a recording painter cannot draw alpha masks. */
 if(icon<=PLZ_SYS_SEARCH)dock_glyph(p,(PlzDockAction)icon,r,color,surface);
 else{R(p,r.x+r.w/5,r.y+r.h/5,r.w*3/5,r.h*3/5,3,color);R(p,r.x+r.w/5+3,r.y+r.h/5+3,r.w*3/5-6,r.h*3/5-6,2,surface);}
}
static void dock_chip(const PlzPaint*p,PlzRect q,PlzDockAction a,uint32_t surf,uint32_t txt,uint32_t accent,bool focused){
 R(p,q.x,q.y,q.w,q.h,8,surf);
 int side=q.h-8;plz_system_icon_paint(p,(PlzSystemIcon)a,(PlzRect){q.x+7,q.y+4,side,side},focused?accent:txt,surf,PLZ_SYS_NORMAL);
 T(p,q.x+side+10,q.y,q.w-side-14,q.h,17,txt,PLZ_TEXT_CENTER,plz_dock_name(a));
}
/* Prepared visual toolbar has stable original fallback glyphs, independent
 * of any decoded artwork/theme. No library lookup in the paint path. */
static unsigned focus_remaining(const PlzMenuLayout*l,bool focus){
 if(!focus||l->toolbar_focus_permille>=1000)return 0;
 unsigned x=1000-l->toolbar_focus_permille;return x*x/1000;
}
static PlzRect focus_glyph(const PlzMenuLayout*l,PlzRect r,unsigned remaining){
 static const unsigned amplitude[]={5,3,2,6,4,5};
 unsigned shrink=(remaining*amplitude[l->style]+999)/1000;
 unsigned limit=(unsigned)(r.w>8?(r.w-8)/2:0);if(shrink>limit)shrink=limit;
 r.x+=(int)shrink;r.y+=(int)shrink;r.w-=2*(int)shrink;r.h-=2*(int)shrink;return r;
}
/* Switch 2-inspired stock and user-configurable dock share a single original
 * surface. No new hit areas: the frame is inscribed in the existing slots. */
static bool modern_slot(const PlzMenuLayout*l,unsigned i,PlzRect*r,PlzSystemIcon*icon,const char**label,bool*available){
 if(l->toolbar){if(i>=l->toolbar->count||i>=PLZ_TOOLBAR_MAX)return false;const PlzToolbarVisual*v=&l->toolbar->slot[i];*r=v->rect;*icon=v->icon;*label=v->label;*available=v->available;return true;}
 PlzDockAction a;if(!plz_dock_item(l->style,i,r,&a))return false;*icon=(PlzSystemIcon)a;*label=plz_dock_name(a);*available=true;return true;
}
static void modern_label(const PlzPaint*p,const PlzMenuLayout*l,PlzRect q,uint32_t fg,const char*label){
 /* Wrap ordinary multiword actions at a natural boundary; long arbitrary
  * user app titles remain safely elided by the existing UTF-8 painter. */
 const char*split=NULL;size_t len=strlen(label);
 if(len>=12){for(const char*c=label;*c;c++)if(*c==' '&&c>label&&c[1]&&(size_t)(c-label)<28){if(!split||abs((int)(2*(c-label))-(int)len)<abs((int)(2*(split-label))-(int)len))split=c;}}
 if(split){char first[32];size_t n=(size_t)(split-label);memcpy(first,label,n);first[n]=0;PlzRect line={q.x+5,q.y+70,q.w-10,21};
  T(p,line.x,line.y,line.w,line.h,progress_font(l,line,first,16),fg,PLZ_TEXT_CENTER,first);
  line.y+=21;T(p,line.x,line.y,line.w,line.h,progress_font(l,line,split+1,16),fg,PLZ_TEXT_CENTER,split+1);
 }else{PlzRect line={q.x+5,q.y+73,q.w-10,35};int font=progress_font(l,line,label,17);if(font<12)font=12;T(p,line.x,line.y,line.w,line.h,font,fg,PLZ_TEXT_CENTER,label);}
}
static void modern_dock(const PlzMenuLayout*l,const PlzPaint*p,uint32_t bg,uint32_t card,uint32_t txt,uint32_t accent,uint32_t muted){
 unsigned n=l->toolbar?l->toolbar->count:plz_dock_count(l->style);if(n>PLZ_TOOLBAR_MAX)n=PLZ_TOOLBAR_MAX;if(!n)return;
 PlzRect first,last;PlzSystemIcon ignored;const char*unused;bool exists;
 if(!modern_slot(l,0,&first,&ignored,&unused,&exists)||!modern_slot(l,n-1,&last,&ignored,&unused,&exists))return;
 uint32_t panel=blend(card,muted,22),edge=blend(card,muted,38);
 int w=last.x+last.w-first.x,h=first.h-12;if(h>118)h=118;
 if(w<32||h<110)return;
 R(p,first.x,first.y+4,w,h,-(h/2),edge);
 R(p,first.x+1,first.y+5,w-2,h-2,-(h/2-1),panel);
 /* No idle rings around every icon. A distinct focus capsule has geometry,
  * not only a color change, and remains wholly inside its own hitbox. */
 for(unsigned i=0;i<n;i++){
  PlzRect q;PlzSystemIcon icon;const char*label;bool available;if(!modern_slot(l,i,&q,&icon,&label,&available))continue;
  bool focus=l->dock_focus&&l->dock_selected==i;unsigned remaining=focus_remaining(l,focus);
  uint32_t fg=available?txt:blend(txt,panel,105),fill=panel;
  if(focus){int inset=2+(l->strong_outline?0:(int)(remaining*2/1000));int ring=l->strong_outline?4:3;
   R(p,q.x+inset,q.y+7,q.w-2*inset,h-6,-24,accent);
   fill=blend(panel,accent,20);R(p,q.x+inset+ring,q.y+7+ring,q.w-2*(inset+ring),h-6-2*ring,-21,fill);
  }
  int side=58;if(side>q.w-16)side=q.w-16;if(side<20)continue;
  plz_system_icon_paint(p,icon,focus_glyph(l,(PlzRect){q.x+(q.w-side)/2,q.y+12,side,side},remaining),available?(focus?accent:txt):fg,fill,available?PLZ_SYS_NORMAL:PLZ_SYS_DISABLED);
  modern_label(p,l,q,fg,label);
 }
 (void)bg;
}
static void custom_dock(const PlzMenuLayout*l,const PlzPaint*p,uint32_t card,uint32_t txt,uint32_t accent){
 if(!l->toolbar)return;
 for(unsigned i=0;i<l->toolbar->count&&i<PLZ_TOOLBAR_MAX;i++){
  const PlzToolbarVisual*v=&l->toolbar->slot[i];PlzRect q=v->rect;bool focus=l->dock_focus&&l->dock_selected==i;unsigned remaining=focus_remaining(l,focus);uint32_t fg=v->available?txt:blend(txt,card,170);
  if(l->custom){int border=2+(int)(remaining*2/1000);R(p,q.x,q.y,q.w,q.h,5,focus?accent:card);R(p,q.x+border,q.y+border,q.w-2*border,q.h-2*border,4,card);bool label=q.w>=86&&q.h>=42;int side=q.h-8;if(label)side=q.h>=60?q.h-26:q.h-8;if(side>q.w-8)side=q.w-8;if(side>60)side=60;int gx=q.x+(q.w-side)/2,gy=q.y+(q.h-side)/2;if(label&&q.h>=60)gy=q.y+4;else if(label){gx=q.x+4;side=side>q.w/3?q.w/3:side;}plz_system_icon_paint(p,v->icon,focus_glyph(l,(PlzRect){gx,gy,side,side},remaining),focus?accent:fg,card,v->available?PLZ_SYS_NORMAL:PLZ_SYS_DISABLED);if(label){PlzRect tr=q.h>=60?(PlzRect){q.x+2,q.y+q.h-22,q.w-4,20}:(PlzRect){gx+side+2,q.y+2,q.w-side-8,q.h-4};T(p,tr.x,tr.y,tr.w,tr.h,17,fg,PLZ_TEXT_CENTER,v->label);}}
  else if(l->style>=PLZ_WII_U){int side=l->style==PLZ_SWITCH_2?78:l->style==PLZ_SWITCH?88:72;int y=q.y+5,x=q.x+(q.w-side)/2;int round=l->style==PLZ_WII_U?15:side/2;
   if(focus){int ring=4-(l->strong_outline?0:(int)(remaining*2/1000));R(p,x-ring,y-ring,side+2*ring,side+2*ring,round,accent);}
   R(p,x,y,side,side,round,card);
   int glyph=side-22;plz_system_icon_paint(p,v->icon,focus_glyph(l,(PlzRect){x+11,y+11,glyph,glyph},remaining),v->available?accent:fg,card,v->available?PLZ_SYS_NORMAL:PLZ_SYS_DISABLED);
   int label_y=q.y+side+8,label_h=q.y+q.h-label_y-4;if(label_h>27)label_h=27;
   T(p,q.x+5,label_y,q.w-10,label_h,l->text_pct>=125&&q.w<=112?15:17,fg,PLZ_TEXT_CENTER,v->label);
  }else{int border=3+(int)(remaining*2/1000);R(p,q.x,q.y,q.w,q.h,8,focus?accent:card);R(p,q.x+border,q.y+border,q.w-2*border,q.h-2*border,6,card);int side=q.h-8;plz_system_icon_paint(p,v->icon,focus_glyph(l,(PlzRect){q.x+5,q.y+4,side,side},remaining),focus?accent:fg,card,v->available?PLZ_SYS_NORMAL:PLZ_SYS_DISABLED);T(p,q.x+side+8,q.y,q.w-side-13,q.h,17,fg,PLZ_TEXT_CENTER,v->label);}
 }
}
/* Original no-art category marks. No title-specific cover, platform logo,
 * image load or texture allocation. Exact tags originate from the library
 * kind/freshness, not a title substring or guessed launchability. */
typedef enum {FALLBACK_UNKNOWN,FALLBACK_NRO,FALLBACK_TITLE,FALLBACK_NUP,FALLBACK_DATA,FALLBACK_ROM,FALLBACK_CACHED,FALLBACK_ARCH,FALLBACK_MUSIC,FALLBACK_HISTORY,FALLBACK_FILES,FALLBACK_MONITOR,FALLBACK_STORE,FALLBACK_THEMES,FALLBACK_CONTROLLER,FALLBACK_UPDATES,FALLBACK_ADDONS,FALLBACK_PC_CENTER,FALLBACK_STEAM_LIBRARY,FALLBACK_SPOTIFY,FALLBACK_DISCORD,FALLBACK_MOONLIGHT,FALLBACK_TRANSFER,FALLBACK_COUNT} FallbackKind;
static FallbackKind fallback_kind(const PlzVisualEntry*e){
 const char*s=e?e->symbol:NULL;if(!s)return FALLBACK_UNKNOWN;
 if(!strcmp(s,"HB"))return FALLBACK_NRO;
 if(!strcmp(s,"TITLE"))return FALLBACK_TITLE;
 if(!strcmp(s,"NUP"))return FALLBACK_NUP;
 if(!strcmp(s,"NUPDATA"))return FALLBACK_DATA;
 if(!strcmp(s,"ROM"))return FALLBACK_ROM;
 if(!strcmp(s,"CACHED"))return FALLBACK_CACHED;
 if(!strcmp(s,"ARCH"))return FALLBACK_ARCH;
 if(!strcmp(s,"MUSIC"))return FALLBACK_MUSIC;
 if(!strcmp(s,"HISTORY"))return FALLBACK_HISTORY;
 if(!strcmp(s,"FILES"))return FALLBACK_FILES;
 if(!strcmp(s,"MONITOR"))return FALLBACK_MONITOR;
 if(!strcmp(s,"STORE"))return FALLBACK_STORE;
 if(!strcmp(s,"THEMES"))return FALLBACK_THEMES;
 if(!strcmp(s,"CONTROLLER"))return FALLBACK_CONTROLLER;
 if(!strcmp(s,"UPDATES"))return FALLBACK_UPDATES;
 if(!strcmp(s,"ADDONS"))return FALLBACK_ADDONS;
 if(!strcmp(s,"PC_CENTER"))return FALLBACK_PC_CENTER;
 if(!strcmp(s,"STEAM_META"))return FALLBACK_STEAM_LIBRARY;
 if(!strcmp(s,"SPOTIFY"))return FALLBACK_SPOTIFY;
 if(!strcmp(s,"DISCORD"))return FALLBACK_DISCORD;
 if(!strcmp(s,"MOONLIGHT"))return FALLBACK_MOONLIGHT;
 if(!strcmp(s,"TRANSFER"))return FALLBACK_TRANSFER;
 return FALLBACK_UNKNOWN;
}
static void fallback_rect(const PlzPaint*p,PlzRect g,int x,int y,int w,int h,int radius,uint32_t c){
 int x0=g.x+x*g.w/48,y0=g.y+y*g.h/48,x1=g.x+(x+w)*g.w/48,y1=g.y+(y+h)*g.h/48;
 R(p,x0,y0,x1-x0,y1-y0,radius*g.w/48,c);
}
static void fallback_glyph(const PlzPaint*p,PlzRect g,FallbackKind k,uint32_t ink,uint32_t base){
 #define F(x,y,w,h,r,c) fallback_rect(p,g,x,y,w,h,r,c)
 switch(k){
 case FALLBACK_NRO: /* Generic terminal window, no code or brand. */
  F(3,8,42,32,5,ink);F(6,16,36,21,2,base);F(8,11,3,3,1,base);F(13,11,3,3,1,base);
  F(11,21,5,4,0,ink);F(16,25,5,4,0,ink);F(11,29,5,4,0,ink);F(24,30,12,3,0,ink);break;
 case FALLBACK_CONTROLLER:case FALLBACK_TITLE: /* Generic controller silhouette, not tied to hardware. */
  F(3,13,42,24,10,ink);F(7,28,12,12,5,ink);F(29,28,12,12,5,ink);
  F(12,18,4,13,1,base);F(8,22,12,4,1,base);F(28,20,6,6,3,base);F(36,25,5,5,2,base);break;
 case FALLBACK_NUP:case FALLBACK_ADDONS:case FALLBACK_DATA: /* Package, data-only mark distinct. */
  F(6,7,36,34,4,ink);F(9,10,30,28,2,base);F(9,17,30,3,0,ink);F(21,10,6,11,1,ink);
  if(k==FALLBACK_DATA||k==FALLBACK_ADDONS){F(14,24,20,3,0,ink);F(14,30,20,3,0,ink);}else{F(15,26,18,5,1,ink);}
  break;
 case FALLBACK_ROM: /* Generic memory IC with contacts, no console shape. */
  for(int x=8;x<=36;x+=7){F(x,3,4,8,1,ink);F(x,37,4,8,1,ink);}
  F(5,9,38,30,4,ink);F(8,12,32,24,2,base);F(13,17,22,14,2,ink);F(16,20,16,8,1,base);break;
 case FALLBACK_CACHED: /* Stored record / clock indicates not live-verified. */
  F(5,7,29,35,3,ink);F(8,10,23,29,1,base);F(12,15,15,3,0,ink);F(12,21,10,3,0,ink);
  F(24,23,21,21,10,ink);F(27,26,15,15,7,base);F(33,28,3,8,1,ink);F(33,33,7,3,1,ink);break;
 case FALLBACK_MUSIC: /* Original musical note pictogram. */
  F(25,6,6,27,2,ink);F(26,6,16,6,2,ink);F(12,26,17,13,6,ink);break;
 case FALLBACK_SPOTIFY: /* Original audio-record mark for the native frontend. */
  F(3,3,42,42,21,ink);F(8,8,32,32,16,base);F(15,15,18,18,9,ink);F(20,20,8,8,4,base);break;
 case FALLBACK_DISCORD: /* Two speech bubbles identify communication without claiming an official client. */
  F(3,5,33,23,9,ink);F(8,23,8,9,3,ink);F(17,17,28,22,8,base);F(19,19,24,19,7,ink);F(36,35,6,9,2,ink);F(25,27,3,3,1,base);F(30,27,3,3,1,base);F(35,27,3,3,1,base);break;
 case FALLBACK_MOONLIGHT:
  F(3,8,42,29,4,ink);F(7,12,34,21,2,base);F(13,15,16,16,8,ink);F(19,12,15,15,7,base);F(17,38,14,4,2,ink);break;
 case FALLBACK_TRANSFER:
  F(6,9,36,6,3,ink);F(32,3,10,18,3,ink);F(6,31,36,6,3,ink);F(6,25,10,18,3,ink);break;
 case FALLBACK_HISTORY: /* Same recognizable museum mark as toolbar. */
  museum_glyph(p,g,ink);break;
 case FALLBACK_STEAM_LIBRARY:case FALLBACK_FILES: /* Original open folder and document. */
  F(3,10,20,10,3,ink);F(3,19,41,23,3,ink);F(8,24,31,13,2,base);F(22,4,18,22,2,ink);F(25,7,12,16,1,base);F(28,11,6,2,0,ink);F(28,16,6,2,0,ink);break;
 case FALLBACK_PC_CENTER:case FALLBACK_MONITOR: /* Original monitor and three measured bars. */
  monitor_glyph(p,g,ink,base);break;
 case FALLBACK_STORE:store_glyph(p,g,ink,base);break;
 case FALLBACK_UPDATES:F(8,10,32,8,2,ink);F(26,3,14,22,3,ink);F(8,30,32,8,2,ink);F(8,23,14,22,3,ink);break;
 case FALLBACK_THEMES:F(3,5,42,37,8,ink);F(8,10,32,27,6,base);F(12,14,7,7,3,ink);F(23,14,7,7,3,ink);F(16,26,7,7,3,ink);F(30,26,7,7,3,ink);break;
 case FALLBACK_ARCH: /* Closed archive box, not a playable game claim. */
  F(5,9,38,10,3,ink);F(8,20,32,22,3,ink);F(11,23,26,16,1,base);F(19,26,10,4,1,ink);break;
 default: /* Unclassified record with honest question mark. */
  F(9,5,30,39,4,ink);F(12,8,24,33,2,base);F(17,14,13,4,1,ink);F(27,18,4,7,0,ink);F(21,24,10,4,1,ink);F(21,28,4,4,0,ink);F(21,35,4,4,1,ink);break;
 }
 #undef F
}
static void missing_art(const PlzPaint*p,PlzRect r,const PlzVisualEntry*e,int radius){
 static const uint32_t palette[FALLBACK_COUNT]={0x455462,0x315e89,0x225d5e,0x69543b,0x665342,0x604c80,0x53545b,0x42545f,0x4666a7,0x8e6e45,0x267d77,0x61549c,0x2d687f,0x88587e,0x315e89,0x286d74,0x866044,0x3c617f,0x415b9b,0x167d51,0x475db4,0x136b78,0x365a6e};
 static const char*const labels[FALLBACK_COUNT]={"UNKNOWN","NRO","TITLE","NUP","NUP DATA","ROM","CACHED","ARCHIVE","MUSIC","TIME CAPSULE","FILES","MONITOR","STORE","THEMES","CONTROLLER","UPDATES","ADD-ONS","PC CENTER","STEAM DATA","SPOTIFY","DISCORD","MOONLIGHT","FTP / USB"};
 FallbackKind k=fallback_kind(e);uint32_t base=palette[k],ink=0xf5f8fc;int side=r.w<r.h?r.w:r.h;
 R(p,r.x,r.y,r.w,r.h,radius,base);if(side<24)return;
 const uint8_t*app_art=k==FALLBACK_MUSIC?plz_art_music:k==FALLBACK_HISTORY?plz_art_museum:k==FALLBACK_FILES?plz_art_folder:k==FALLBACK_MONITOR?plz_art_monitor:k==FALLBACK_THEMES?plz_art_palette:k==FALLBACK_CONTROLLER?plz_art_controller:k==FALLBACK_UPDATES?plz_art_refresh:k==FALLBACK_ADDONS?plz_art_storage:k==FALLBACK_PC_CENTER?plz_art_monitor:k==FALLBACK_STEAM_LIBRARY?plz_art_book:NULL;
 bool built_in=app_art!=NULL||k==FALLBACK_STORE||k>=FALLBACK_SPOTIFY;
 if(app_art&&p->image&&side>=36){
  int pad=side/14;int title_h=side/6;if(title_h<12)title_h=12;
  int icon_side=side*3/4;if(icon_side>r.h-title_h-2*pad)icon_side=r.h-title_h-2*pad;
  uint32_t surface=blend(base,0xffffff,32);
  R(p,r.x+pad,r.y+pad,r.w-2*pad,r.h-2*pad,-(side/9),surface);
  if(icon_side>12){
   int x=r.x+(r.w-icon_side)/2,y=r.y+pad;
   p->image(p->ctx,(PlzRect){x,y,icon_side,icon_side},0,app_art,PLZ_POLISHED_ART_SIDE,PLZ_POLISHED_ART_SIDE);
  }
  T(p,r.x+2,r.y+r.h-pad-title_h,r.w-4,title_h,side<84?12:16,ink,PLZ_TEXT_CENTER,k==FALLBACK_HISTORY&&side<100?"MUSEUM":labels[k]);
  return;
 }
 bool named=side>=56,large=side>=132&&!built_in;int title_h=named?side/5:0;if(named&&title_h<12)title_h=12;
 int noart_h=large?side/8:0,caption=named?title_h+noart_h+(large?4:3):0;
 int area_h=r.h-caption,d=side*(named?55:68)/100;if(d>area_h-4)d=area_h-4;
 if(d>=8)fallback_glyph(p,(PlzRect){r.x+(r.w-d)/2,r.y+(area_h-d)/2,d,d},k,ink,base);
 if(named){const char*name=k==FALLBACK_DATA&&side<90?"DATA":k==FALLBACK_HISTORY&&side<100?"MUSEUM":labels[k];T(p,r.x+3,r.y+area_h,r.w-6,title_h,side<84?12:16,ink,PLZ_TEXT_CENTER,name);}
 if(large)T(p,r.x+4,r.y+r.h-noart_h-2,r.w-8,noart_h,12,ink,PLZ_TEXT_CENTER,"NO ART");
}
/* Original high-contrast card status badge; no asset or colour-only
 * semantics. All dimensions are local, bounded and renderer-independent. */
void plz_card_badge_paint(const PlzPaint*p,PlzRect r,PlzCardBadge state){
 if(!p||!p->rect||state==PLZ_CARD_BADGE_NONE||r.w<25||r.h<25)return;
 int d=r.w<r.h?r.w:r.h;if(d>34)d=34;
 int x=r.x,y=r.y;uint32_t surface=0x293345,ink=0xf5f8fc;
 #define B(a,b,c,e,z,k) R(p,x+(a)*d/34,y+(b)*d/34,((a+c)*d/34-(a)*d/34),((b+e)*d/34-(b)*d/34),(z)*d/34,k)
 B(0,0,34,34,9,ink);B(1,1,32,32,8,surface);
 B(8,4,19,25,4,ink);B(22,4,5,5,0,surface);B(11,10,13,9,2,surface);
 for(int i=0;i<4;i++){B(11+3*i,22,2,4,0,surface);}
 /* Contrasting circular state inset with unique visible mark. */
 uint32_t status=state==PLZ_CARD_BADGE_PRESENT?0x17604a:state==PLZ_CARD_BADGE_MISSING?0x923434:0x55516f;
 B(16,16,17,17,8,ink);B(17,17,15,15,7,status);
 if(state==PLZ_CARD_BADGE_PRESENT){
  for(int i=0;i<4;i++){B(20+i,24+i,2,2,1,ink);}
  for(int i=0;i<7;i++){B(23+i,27-i,2,2,1,ink);}
 }else if(state==PLZ_CARD_BADGE_MISSING){
  for(int i=0;i<10;i++){B(20+i,20+i,2,2,1,ink);}
 }else{
  B(21,19,7,2,1,ink);B(27,21,2,4,1,ink);B(24,24,4,2,1,ink);
  B(23,26,2,2,1,ink);B(23,30,2,1,0,ink);
 }
 #undef B
}
/* Original 3x3 folder identity: nine equal rounded colored modules,
 * centered name, and a softly raised frame. No external icon assets. */
void plz_folder_grid_paint(const PlzPaint*p,PlzRect r,uint32_t color,const char*name){
 if(!p||!p->rect||!p->text)return;
 int d=r.w<r.h?r.w:r.h;if(d<24)return;
 int pad=d/14;if(pad<2)pad=2;
 int g=d/46;if(g<2)g=2;
 int side=(d-2*pad-2*g)/3;if(side<4)return;
 int span=3*side+2*g;
 int x=r.x+(r.w-span)/2,y=r.y+(r.h-span)/2;
 int rx=side/5;if(rx<2)rx=2;
 int frame=pad/2;if(frame<1)frame=1;
 uint32_t back=blend(color,0xf4f6fb,213);
 uint32_t edge=blend(color,0x293345,86);
 uint32_t top=blend(color,0xffffff,25);
 R(p,x-frame,y-frame,span+2*frame,span+2*frame,-(rx+frame),back);
 for(int i=0;i<9;i++){
  int cx=x+(i%3)*(side+g),cy=y+(i/3)*(side+g);
  R(p,cx,cy,side,side,-rx,edge);
  R(p,cx+1,cy+1,side-2,side-2,-(rx>2?rx-1:1),top);
 }
 /* Center with one clean, contrast-selected glyph run. Avoid the
  * doubled bitmap shadow, which looks jagged at small sizes. */
 int fs=d/7;if(fs<10)fs=10;if(fs>24)fs=24;
 /* Conservative width estimation prevents early clipping for everyday
  * folder names; the actual painter still uses measured glyph advances
  * and UTF-8-safe ellipses if a long name cannot fit at readable size. */
 unsigned units=0;
 if(name)for(unsigned i=0;name[i]&&i<160;i++){
  unsigned char ch=(unsigned char)name[i];
  if((ch&0xc0)==0x80)continue;
  if(ch>=0xe0)units+=100;
  else if(ch>=0xc0)units+=66;
  else if(ch==' '||strchr("ilI.,!|:;'",ch))units+=32;
  else if(strchr("MW@%#",ch))units+=90;
  else units+=64;
 }
 if(units){int fit=(span-4)*100/(int)units;if(fit<11)fit=11;if(fit<fs)fs=fit;}

 int h=fs+4;if(h>side+4)h=side+4;
 int ly=y+(span-h)/2;
 unsigned luma=54u*((top>>16)&255u)+183u*((top>>8)&255u)+19u*(top&255u);
 T(p,x+2,ly,span-4,h,fs,luma>128u*256u?0x18202d:0xffffff,PLZ_TEXT_CENTER,name);
}
static void draw_icon(const PlzPaint*p,PlzRect r,const PlzVisualEntry*e,int radius,uint32_t muted){
 uint32_t base=e?e->icon_color:muted;
 if(e&&e->icon_rgba&&e->icon_w&&e->icon_h&&p->image){R(p,r.x,r.y,r.w,r.h,radius,base);p->image(p->ctx,r,radius,e->icon_rgba,e->icon_w,e->icon_h);return;}
 if(e&&e->folder_shape==1){plz_folder_grid_paint(p,r,base,e->name);return;}
 if(e&&e->folder_shape){
  /* Original roomy console-style folder: distinct silhouette against the
   * tile, raised tab, paper lip, shaped front and short cast shadow. */
  uint32_t bright=blend(base,0xffffff,140),mid=blend(base,0xffffff,70),dark=blend(base,0x101622,125);
  int x=r.x+r.w/16,y=r.y+r.h/9,w=r.w*14/16,h=r.h*7/9,corner=(r.w<r.h?r.w:r.h)/9;
  if(w<12||h<12)return;
  int lip=h/7,front=y+h/3,depth=h/14+1;
  R(p,x+2,y+h/5+depth,w-1,h*4/5,corner,dark);
  R(p,x,y,w*43/100,h/2,corner,dark);
  R(p,x+1,y+1,w*43/100-2,h/2,corner,bright);
  R(p,x,y+h/5,w,h*4/5,corner,dark);
  R(p,x+1,y+h/5+1,w-2,h*3/4,corner,mid);
  R(p,x+w/9,y+h/5+2,w*7/9,h/3,corner/2,0xf2f6fa);
  R(p,x,front,w,h-(front-y),corner,dark);
  R(p,x+1,front+1,w-2,h-(front-y)-depth,corner,bright);
  R(p,x+3,front+3,w-6,lip,corner/2,blend(bright,0xffffff,100));
  if(e->folder_shape==2)R(p,x+w/10,y+h*3/5,w*8/10,h/8,corner/3,mid);
  PlzSystemIcon glyph=PLZ_SYS_FOLDER;
  if(e->symbol){if(!strcmp(e->symbol,"G"))glyph=PLZ_SYS_GAMES;else if(!strcmp(e->symbol,"T"))glyph=PLZ_SYS_OPTIONS;else if(!strcmp(e->symbol,"M"))glyph=PLZ_SYS_AUDIO;else if(!strcmp(e->symbol,"S"))glyph=PLZ_SYS_SETTINGS;else if(!strcmp(e->symbol,"*"))glyph=PLZ_SYS_STAR;else if(!strcmp(e->symbol,"HB"))glyph=PLZ_SYS_LIBRARY;else if(!strcmp(e->symbol,"A"))glyph=PLZ_SYS_STORAGE;}
  if(glyph!=PLZ_SYS_FOLDER){int d=(w<h?w:h)/4;plz_system_icon_paint(p,glyph,(PlzRect){x+w/8,y+h/2,d,d},dark,bright,PLZ_SYS_NORMAL);}
  return;
 }
 missing_art(p,r,e,radius);

}
void plz_menu_drag_preview_paint(const PlzPaint*p,PlzRect r,const PlzVisualEntry*e,PlzStyle st,const PlzCustomColors*c,unsigned lift){
 if(!p||!p->rect||!p->text||!e||r.w<40||r.h<60||(unsigned)st>=PLZ_STYLE_COUNT)return;
 if(lift>1000)lift=1000;
 uint32_t bg=plz_theme_color(st,c,PLZ_BG),card=plz_theme_color(st,c,PLZ_SURFACE),txt=plz_theme_color(st,c,PLZ_TEXT),accent=plz_theme_color(st,c,PLZ_ACCENT),muted=plz_theme_color(st,c,PLZ_MUTED);
 int dy=3+(int)(lift*7/1000),dx=2+(int)(lift*3/1000);
 /* Two local, opaque blended shadow layers; no framebuffer readback, alpha
    pass, texture allocation or full-screen repaint beyond ordinary frame. */
 R(p,r.x+dx,r.y+dy,r.w,r.h,15,blend(bg,muted,85));
 R(p,r.x+dx/2,r.y+dy/2,r.w,r.h,14,blend(bg,muted,120));
 R(p,r.x,r.y,r.w,r.h,14,accent);
 R(p,r.x+3,r.y+3,r.w-6,r.h-6,11,card);
 int d=r.w-14;if(d>r.h-35)d=r.h-35;
 draw_icon(p,(PlzRect){r.x+(r.w-d)/2,r.y+7,d,d},e,10,muted);
 T(p,r.x+5,r.y+r.h-25,r.w-10,20,16,txt,PLZ_TEXT_CENTER,e->name);
 if(e->favourite)favourite_badge(p,r,5);
}
static PlzRect wiiu_hover_icon(const PlzPaint*p,const PlzMenuLayout*l,PlzRect r,bool active,uint32_t card,uint32_t muted){
 if(!active||l->style!=PLZ_WII_U||r.w<48||r.h<48)return r;
 unsigned t=l->motion_permille>1000?1000:l->motion_permille;
 unsigned left=1000-t,smooth=1000-left*left/1000;
 int up=1+(int)(smooth/1000);
 /* This art-only lift lives inside the pre-existing tile frame. */
 R(p,r.x+1,r.y+2,r.w-2,r.h-2,12,blend(card,muted,60));
 r.y-=up;return r;
}
static void pointer_options_paint(const PlzMenuLayout*l,const PlzPaint*p,uint32_t card,uint32_t txt,uint32_t accent){
 PlzRect r=plz_menu_options_bounds(l);if(r.w<=0||r.h<=0)return;
 R(p,r.x,r.y,r.w,r.h,11,accent);R(p,r.x+2,r.y+2,r.w-4,r.h-4,9,l->pointer_options_active?accent:card);
 const char*name=l->pointer_options_active?"Cancel":"Options...";int font=progress_font(l,r,name,r.w<100?16:21);
 T(p,r.x+3,r.y+2,r.w-6,r.h-4,font,l->pointer_options_active?card:txt,PLZ_TEXT_CENTER,name);
}
void plz_menu_paint_status(const PlzMenuLayout*l,const PlzCustomColors*c,const PlzVisualEntry*e,size_t count,const PlzPaint*p,const char*clock,const char*date,const char*battery){
 if(!l||!p||!p->rect||!p->text||(unsigned)l->style>=PLZ_STYLE_COUNT)return;
 AccessiblePaint ap={p,l->text_pct?l->text_pct:100};PlzPaint wrapper={a_rect,a_text,&ap,p->image?a_image:NULL};p=&wrapper;
 PlzStyle s=l->style;uint32_t bg=plz_theme_color(s,c,PLZ_BG),card=plz_theme_color(s,c,PLZ_SURFACE),txt=plz_theme_color(s,c,PLZ_TEXT),accent=plz_theme_color(s,c,PLZ_ACCENT),muted=plz_theme_color(s,c,PLZ_MUTED),line=blend(card,muted,65);
 const PlzVisualEntry*sel=e&&l->selected<count&&e[l->selected].name?&e[l->selected]:NULL;const char*title=sel?sel->name:(l->category&&!strncmp(l->category,"Folders",7)?"No folders - press Y to create one":"No applications");
 if(l->pointer_options_active)title="Choose a tile";
 char status[96];
 if(!clock)clock="--:--";
 if(!date)date="DATE N/A";
 if(!battery)battery="BATTERY N/A";
 snprintf(status,sizeof status,"%s  •  %s",clock,battery);
 R(p,0,0,1280,720,0,bg);
 if(l->background_rgba&&l->background_w&&l->background_h&&p->image)p->image(p->ctx,(PlzRect){0,0,1280,720},0,l->background_rgba,l->background_w,l->background_h);
 if(l->custom){
  PlzRect q=l->status;R(p,q.x,q.y,q.w,q.h,(int)l->corner,card);if(!plz_menu_progress_visible(l->progress))T(p,q.x+10,q.y+4,q.w/2-14,q.h-8,20,txt,PLZ_TEXT_LEFT,"Plaza-NX2");T(p,q.x+q.w/2,q.y+4,q.w/2-10,q.h-8,17,muted,PLZ_TEXT_RIGHT,status);
  q=l->info;R(p,q.x,q.y,q.w,q.h,(int)l->corner,card);int title_w=l->page_prev.x-q.x-18;PlzRect opt=plz_menu_options_bounds(l);if(opt.w)title_w=opt.x-q.x-14;if(title_w<30)title_w=30;const char*detail=sel?sel->kind:"Library empty";if(!l->pointer_options_active&&l->toolbar&&l->dock_focus&&l->dock_selected<l->toolbar->count){title=l->toolbar->slot[l->dock_selected].label;detail="Toolbar / Up to applications";}T(p,q.x+10,q.y+3,title_w,q.h/2-3,24,txt,PLZ_TEXT_LEFT,title);T(p,q.x+10,q.y+q.h/2,title_w,q.h/2-3,17,muted,PLZ_TEXT_LEFT,detail);
  q=l->actions;R(p,q.x,q.y,q.w,q.h,(int)l->corner,card);if(l->toolbar)custom_dock(l,p,card,txt,accent);
  for(unsigned i=0;i<l->capacity;i++){
   PlzRect r=l->tiles[i];const PlzVisualEntry*en=e&&l->start+i<count&&e[l->start+i].name?&e[l->start+i]:NULL;bool active=en&&!l->dock_focus&&l->start+i==l->selected;r=plz_menu_visual_tile_rect(l,i);if(r.w<40||r.h<40)continue;int b=active?(int)l->border+(l->strong_outline?2:0):2;
   R(p,r.x,r.y,r.w,r.h,(int)l->corner,active?accent:line);R(p,r.x+b,r.y+b,r.w-2*b,r.h-2*b,(int)l->corner,card);
   if(!en)continue;
   int label=(int)l->title_px+8;int d=r.h-label-2*b-8;if(d>r.w-2*b-8)d=r.w-2*b-8;int max=d;d=d*(int)l->icon_scale/100;d=scaled_icon(l,d,max);
   if(d>0)draw_icon(p,(PlzRect){r.x+(r.w-d)/2,r.y+b+4,d,d},en,(int)l->corner,muted);
   T(p,r.x+b+4,r.y+r.h-b-label,r.w-2*b-8,label,(int)l->title_px,txt,PLZ_TEXT_CENTER,en->name);
   if(en->favourite)favourite_badge(p,r,b+5);
  }
  page_controls(l,p,card,txt,accent,muted);progress_strip(l,p,card,txt,accent);pointer_options_paint(l,p,card,txt,accent);return;
 }
 if(s==PLZ_WII){
  for(int y=0;y<535;y+=5)R(p,0,y,1280,1,0,blend(bg,muted,13+(l->animate_background?(l->background_phase<200?l->background_phase:400-l->background_phase)/35:0)));
  R(p,0,534,1280,186,42,accent);R(p,0,543,1280,177,38,card);
  T(p,412,551,456,51,43,txt,PLZ_TEXT_CENTER,clock);
  T(p,430,606,420,25,19,muted,PLZ_TEXT_CENTER,date);
  T(p,410,639,460,35,22,txt,PLZ_TEXT_CENTER,title);
  T(p,42,560,170,48,20,accent,PLZ_TEXT_CENTER,"Plaza-NX2");
  if(l->show_hints)T(p,1098,575,152,50,17,muted,PLZ_TEXT_CENTER,"Down: Menu");
  if(l->toolbar)custom_dock(l,p,bg,txt,accent);else for(unsigned i=0;i<plz_dock_count(s);i++){PlzRect q;PlzDockAction a;if(plz_dock_item(s,i,&q,&a))dock_chip(p,q,a,bg,txt,accent,l->dock_focus&&l->dock_selected==i);}
 }else if(s==PLZ_DS){
  T(p,65,21,540,45,24,txt,PLZ_TEXT_LEFT,"Plaza-NX2 / Library");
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
  R(p,292,326,270,62,3,bg);T(p,302,326,250,62,20,txt,PLZ_TEXT_CENTER,l->category?l->category:"All applications");
  T(p,91,421,488,39,24,txt,PLZ_TEXT_CENTER,title);T(p,91,465,488,32,18,muted,PLZ_TEXT_CENTER,sel?sel->kind:"Library empty");
  if(l->toolbar)custom_dock(l,p,card,txt,accent);else for(unsigned i=0;i<plz_dock_count(s);i++){PlzRect q;PlzDockAction a;if(plz_dock_item(s,i,&q,&a))dock_chip(p,q,a,card,txt,accent,l->dock_focus&&l->dock_selected==i);}if(!l->pointer_options_visible)chip(p,1010,593,170,"A  OPEN",accent,card,0);else if(l->show_hints)T(p,91,502,488,28,17,muted,PLZ_TEXT_CENTER,"A Open");
 }else if(s==PLZ_3DS){
  R(p,30,18,1220,170,22,card);R(p,47,37,278,132,15,bg);
  if(l->toolbar)custom_dock(l,p,card,txt,accent);else for(unsigned i=0;i<plz_dock_count(s);i++){PlzRect q;PlzDockAction a;if(plz_dock_item(s,i,&q,&a))dock_chip(p,q,a,card,txt,accent,l->dock_focus&&l->dock_selected==i);}
  R(p,354,31,568,142,17,blend(bg,card,110));
  if(sel)draw_icon(p,(PlzRect){369,43,118,118},sel,14,muted);
  T(p,506,46,398,62,28,txt,PLZ_TEXT_LEFT,title);T(p,506,110,398,32,17,muted,PLZ_TEXT_LEFT,sel?sel->kind:"Library empty");
  T(p,940,40,280,51,33,accent,PLZ_TEXT_RIGHT,clock);
  R(p,146,185,988,430,20,blend(bg,muted,50));R(p,155,194,970,412,17,blend(bg,card,125));
  for(int y=203;y<598;y+=18)R(p,170,y,939,1,0,blend(bg,card,180));
  chip(p,36,637,190,"B  Back",card,txt,15);chip(p,1054,637,190,"A  Open",accent,card,15);if(l->show_hints)T(p,300,637,l->pointer_options_visible?460:680,42,17,muted,PLZ_TEXT_CENTER,l->dock_focus?"Up/Down Menu  •  Right Apps":"Left/Down Menu  •  X Favourite  •  Y Options");
 }else if(s==PLZ_WII_U){
  for(int i=0;i<5;i++)R(p,50+255*i,100+33*(i%2)+(l->animate_background?(int)(l->background_phase<200?l->background_phase:400-l->background_phase)/20:0),190,190,95,blend(bg,card,110));
  R(p,33,9,65,65,19,accent);T(p,33,9,65,65,31,card,PLZ_TEXT_CENTER,"P");T(p,110,15,225,52,25,txt,PLZ_TEXT_LEFT,"Plaza-NX2");
  R(p,365,20,550,64,26,card);T(p,378,20,524,64,29,txt,PLZ_TEXT_CENTER,title);
  R(p,174,566,932,125,30,blend(accent,muted,65));R(p,179,572,922,113,25,card);
  if(l->toolbar)custom_dock(l,p,card,txt,accent);else for(unsigned i=0;i<plz_dock_count(s);i++){PlzRect q;PlzDockAction a;if(!plz_dock_item(s,i,&q,&a))continue;int x=q.x+(q.w-86)/2;if(l->dock_focus&&l->dock_selected==i)R(p,x-4,576,94,82,18,accent);R(p,x,580,86,70,16,blend(bg,card,125));plz_system_icon_paint(p,(PlzSystemIcon)a,(PlzRect){x+20,591,46,46},accent,card,PLZ_SYS_NORMAL);T(p,q.x+5,653,q.w-10,26,17,txt,PLZ_TEXT_CENTER,plz_dock_name(a));}
 }else if(s==PLZ_SWITCH||s==PLZ_SWITCH_2){
  bool modern=s==PLZ_SWITCH_2;
  R(p,44,28,47,47,23,accent);T(p,44,28,47,47,25,card,PLZ_TEXT_CENTER,"P");
  T(p,103,30,260,42,21,txt,PLZ_TEXT_LEFT,"Plaza-NX2");
  T(p,390,30,490,42,20,muted,PLZ_TEXT_CENTER,l->category?l->category:"All");
  T(p,900,30,335,42,22,txt,PLZ_TEXT_RIGHT,status);
  T(p,50,115,1180,54,32,txt,PLZ_TEXT_LEFT,!l->pointer_options_active&&l->dock_focus&&l->toolbar&&l->dock_selected<l->toolbar->count?l->toolbar->slot[l->dock_selected].label:title);
  unsigned n=plz_dock_count(s);
  if(modern)modern_dock(l,p,bg,card,txt,accent,muted);else if(l->toolbar)custom_dock(l,p,card,txt,accent);else for(unsigned i=0;i<n;i++){
   PlzRect q;PlzDockAction a;if(!plz_dock_item(s,i,&q,&a))continue;
   bool focus=l->dock_focus&&l->dock_selected==i;
   int size=modern?66:76,x=q.x+(q.w-size)/2,y=q.y+12;
   if(focus)R(p,x-5,y-5,size+10,size+10,(size+10)/2,accent);
   R(p,x,y,size,size,size/2,card);
   static const uint32_t glyph_colors[]={0x4275cf,0xb18435,0x8971c7,0x389997,0x777e8d,0x337ce5,0xd8607b,0x777e8d,0x4275cf};plz_system_icon_paint(p,(PlzSystemIcon)a,(PlzRect){x+15,y+15,size-30,size-30},glyph_colors[a],card,PLZ_SYS_NORMAL);
   T(p,q.x,q.y+size+20,q.w,27,17,txt,PLZ_TEXT_CENTER,l->text_pct>=125&&a==PLZ_DOCK_FAVOURITES?"Faves":plz_dock_name(a));
  }
  R(p,40,657,1200,1,0,line);
  T(p,45,668,545,38,17,muted,PLZ_TEXT_LEFT,l->notice&&*l->notice?l->notice:(l->show_hints?(l->dock_focus?"Up: Applications":"Down: Menu"):""));
  if(l->show_hints)T(p,600,668,l->pointer_options_visible?450:635,38,18,txt,PLZ_TEXT_RIGHT,l->footer_hint_text?l->footer_hint_text:"Y Options    X Favourite    A Open");

 }
 if(!l->toolbar&&l->dock_focus&&s!=PLZ_SWITCH&&s!=PLZ_SWITCH_2){PlzRect q;PlzDockAction a;if(plz_dock_item(s,l->dock_selected,&q,&a)){R(p,q.x,q.y,q.w,3,0,accent);R(p,q.x,q.y+q.h-3,q.w,3,0,accent);}}
 for(unsigned i=0;i<l->capacity;i++){
  if((s==PLZ_SWITCH||s==PLZ_SWITCH_2)&&i>=l->visible)continue;
  PlzRect r=l->tiles[i];const PlzVisualEntry*en=e&&l->start+i<count&&e[l->start+i].name?&e[l->start+i]:NULL;bool active=en&&!l->dock_focus&&l->start+i==l->selected;
  r=plz_menu_visual_tile_rect(l,i);if(r.w<40||r.h<40)continue;int radius=s==PLZ_DS?0:s==PLZ_SWITCH?3:s==PLZ_SWITCH_2?16:s==PLZ_WII?18:s==PLZ_WII_U?23:12;
  /* Flagship application art is the tile: omit idle frame-on-frame chrome.
   * Keep folder art/decorations, empty manual positions, custom grid and all
   * other styles on their original geometry. A genuine picture still uses
   * the existing aspect-preserving sampler (never stretch or crop). */
  if(s==PLZ_SWITCH_2&&en&&!en->folder_shape){
   int small=r.w<r.h?r.w:r.h,ring=l->strong_outline?6:4,available=small-2*(ring+2);
   int d=scaled_icon(l,available-2,available);if(d<24)d=available;
   PlzRect art={r.x+(r.w-d)/2,r.y+(r.h-d)/2,d,d};
   if(active){
    R(p,art.x-ring-2,art.y-ring-2,art.w+2*(ring+2),art.h+2*(ring+2),-19,accent);
    R(p,art.x-2,art.y-2,art.w+4,art.h+4,-15,card);
   }
   draw_icon(p,art,en,14,muted);
   if(en->favourite)favourite_badge(p,r,5);
   continue;
  }
  if(s==PLZ_WII||s==PLZ_WII_U||s==PLZ_3DS)R(p,r.x,r.y+4,r.w,r.h,radius,blend(bg,muted,72));
  R(p,r.x,r.y,r.w,r.h,radius,active?accent:line);
  int b=active?(l->strong_outline?8:5):2;R(p,r.x+b,r.y+b,r.w-2*b,r.h-2*b,radius>2?radius-2:0,en?card:blend(bg,card,125));
  if(!en)continue;
  if(s==PLZ_WII){int max=r.h-35;int d=scaled_icon(l,max*90/100,max);draw_icon(p,(PlzRect){r.x+(r.w-d)/2,r.y+7,d,d},en,12,muted);T(p,r.x+10,r.y+r.h-27,r.w-20,21,17,txt,PLZ_TEXT_CENTER,en->name);}
  else if(s==PLZ_DS&&l->ds_asymmetric){int max=r.h-20;int d=scaled_icon(l,(r.h-26),max);draw_icon(p,(PlzRect){r.x+12,r.y+(r.h-d)/2,d,d},en,0,muted);T(p,r.x+d+24,r.y+10,r.w-d-36,r.h-20,20,txt,PLZ_TEXT_LEFT,en->name);}
  else if(s==PLZ_DS){int label=26,d=r.h-label-12;if(d>r.w-16)d=r.w-16;if(d>240)d=240;int max=d;d=scaled_icon(l,d*90/100,max);draw_icon(p,(PlzRect){r.x+(r.w-d)/2,r.y+(r.h-label-d)/2,d,d},en,0,muted);T(p,r.x+5,r.y+r.h-label,r.w-10,label,r.w<130?15:19,txt,PLZ_TEXT_CENTER,en->name);}
  else if(s==PLZ_SWITCH||s==PLZ_SWITCH_2){int d=r.w-2*b-10;if(d>r.h-2*b-10)d=r.h-2*b-10;int max=r.w-2*b-4;if(max>r.h-2*b-4)max=r.h-2*b-4;d=scaled_icon(l,d,max);draw_icon(p,(PlzRect){r.x+(r.w-d)/2,r.y+(r.h-d)/2,d,d},en,s==PLZ_SWITCH_2?15:0,muted);}
  else if(s==PLZ_WII_U&&en->folder_shape==1){int max=r.h-16;if(max>r.w-16)max=r.w-16;int d=scaled_icon(l,max,max);draw_icon(p,wiiu_hover_icon(p,l,(PlzRect){r.x+(r.w-d)/2,r.y+(r.h-d)/2,d,d},active,card,muted),en,12,muted);}
  else {int label=s==PLZ_SWITCH_2?35:25;int d=r.h-label-17;if(d>r.w-18)d=r.w-18;int max=r.h-label-11;if(max>r.w-12)max=r.w-12;d=scaled_icon(l,d,max);draw_icon(p,wiiu_hover_icon(p,l,(PlzRect){r.x+(r.w-d)/2,r.y+7,d,d},active,card,muted),en,s==PLZ_DS?0:s==PLZ_SWITCH_2?14:12,muted);T(p,r.x+6,r.y+r.h-label-2,r.w-12,label, s==PLZ_SWITCH_2?18:16,txt,PLZ_TEXT_CENTER,en->name);}
  if(en->favourite)favourite_badge(p,r,b+5);
 }
 page_controls(l,p,card,txt,accent,muted);progress_strip(l,p,card,txt,accent);pointer_options_paint(l,p,card,txt,accent);
}

void plz_menu_paint(const PlzMenuLayout*l,const PlzCustomColors*c,const PlzVisualEntry*e,size_t count,const PlzPaint*p){plz_menu_paint_status(l,c,e,count,p,NULL,NULL,NULL);}
