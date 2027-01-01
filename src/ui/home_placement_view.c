/* SPDX-License-Identifier: ISC */
#include "home_placement_view.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#define MENU_COUNT 6u
#define EDGE_DELAY 450u
#define EDGE_REPEAT 600u
#define NO_BUTTON ((unsigned)-1)
static const char*names[]={"Automatic","Manual","Hybrid","Edit placement","Undo last change","Reset this style"};
static const char*details[]={"Favourites, folders, then alphabetical apps","Keep each slot and deliberate empty spaces","Keep moved tiles; automatically fill unused slots","Pick up, move, swap and place tiles across pages","Restore the previous placement or mode for this style","Restore automatic placement without moving files"};
static const PlzHomeMode modes[]={PLZ_HOME_AUTOMATIC,PLZ_HOME_MANUAL,PLZ_HOME_HYBRID};
static PlzPlacementAction none(void){return(PlzPlacementAction){0};}
static bool slot_ok(size_t slot,size_t count){return slot<count&&slot<PLZ_HOME_SLOT_MAX;}
static bool occupied(const size_t*rows,size_t count,size_t slot){return rows&&slot_ok(slot,count)&&rows[slot]!=SIZE_MAX;}
static void pointer_clear(PlzHomePlacementView*v){v->pointer_active=false;v->pointer_moved=false;v->pointer_existing=false;v->pointer_source=PLZ_POINTER_NONE;v->edge_direction=0;v->edge_deadline=0;v->edge_seen_ms=0;v->pointer_button=NO_BUTTON;}
static void pickup_clear(PlzHomePlacementView*v){v->source=v->target=v->source_row=v->target_row=SIZE_MAX;v->swap=false;pointer_clear(v);}
void plz_home_placement_view_open(PlzHomePlacementView*v,PlzHomeMode mode,bool undo,size_t selected){if(!v)return;memset(v,0,sizeof*v);v->stage=PLZ_PLACE_MENU;v->mode=mode;v->can_undo=undo;v->cursor=selected;v->menu_selected=mode==PLZ_HOME_MANUAL?1:mode==PLZ_HOME_HYBRID?2:0;pickup_clear(v);}
void plz_home_placement_view_begin_edit(PlzHomePlacementView*v,size_t selected){if(v){v->stage=PLZ_PLACE_EDIT;v->cursor=selected;pickup_clear(v);}}
void plz_home_placement_view_sync(PlzHomePlacementView*v,PlzHomeMode mode,bool undo){if(v){v->mode=mode;v->can_undo=undo;}}
void plz_home_placement_view_choose(PlzHomePlacementView*v,size_t slot){if(v&&v->stage==PLZ_PLACE_EDIT&&slot<PLZ_HOME_SLOT_MAX)v->cursor=slot;}
void plz_home_placement_view_hints(PlzHomePlacementView*v,const char*open,const char*back,const char*pages){if(v){v->open_hint=open;v->back_hint=back;v->page_hint=pages;}}
static bool confirm_target(PlzHomePlacementView*v,const size_t*rows,size_t count,size_t target){
 if(!occupied(rows,count,v->source)||rows[v->source]!=v->source_row||!slot_ok(target,count)||target==v->source){pickup_clear(v);return false;}
 v->target=target;v->target_row=rows[target];v->swap=occupied(rows,count,target);v->stage=PLZ_PLACE_CONFIRM;pointer_clear(v);return true;
}
PlzPlacementAction plz_home_placement_view_command(PlzHomePlacementView*v,PlzPlacementCommand c,const size_t*rows,size_t count){
 if(!v||v->stage==PLZ_PLACE_CLOSED)return none();
 if(v->stage==PLZ_PLACE_MENU){
  if(c==PLZ_PLACE_BACK){v->stage=PLZ_PLACE_CLOSED;return(PlzPlacementAction){.kind=PLZ_PLACE_CLOSE};}
  if(c==PLZ_PLACE_PREVIOUS||c==PLZ_PLACE_NEXT){v->menu_selected=(v->menu_selected+(c==PLZ_PLACE_NEXT?1:MENU_COUNT-1))%MENU_COUNT;return none();}
  if(c!=PLZ_PLACE_ACCEPT)return none();
  if(v->menu_selected<3)return(PlzPlacementAction){.kind=PLZ_PLACE_MODE,.mode=modes[v->menu_selected]};
  if(v->menu_selected==3)return(PlzPlacementAction){.kind=PLZ_PLACE_BEGIN_EDIT,.mode=v->mode==PLZ_HOME_AUTOMATIC?PLZ_HOME_MANUAL:v->mode,.slot=v->cursor};
  if(v->menu_selected==4)return v->can_undo?(PlzPlacementAction){.kind=PLZ_PLACE_UNDO}:none();
  v->stage=PLZ_PLACE_RESET_CONFIRM;pointer_clear(v);return none();
 }
 if(v->stage==PLZ_PLACE_RESET_CONFIRM){if(c==PLZ_PLACE_BACK){v->stage=PLZ_PLACE_MENU;pointer_clear(v);}else if(c==PLZ_PLACE_ACCEPT){v->stage=PLZ_PLACE_MENU;pointer_clear(v);return(PlzPlacementAction){.kind=PLZ_PLACE_RESET};}return none();}
 if(v->stage==PLZ_PLACE_CONFIRM){
  if(c==PLZ_PLACE_BACK){v->stage=PLZ_PLACE_EDIT;pickup_clear(v);return none();}
  if(c==PLZ_PLACE_ACCEPT){size_t from=v->source,to=v->target,source_row=v->source_row,target_row=v->target_row;v->stage=PLZ_PLACE_EDIT;pickup_clear(v);if(!occupied(rows,count,from)||rows[from]!=source_row||!slot_ok(to,count)||rows[to]!=target_row||from==to)return none();v->cursor=to;return(PlzPlacementAction){.kind=PLZ_PLACE_MOVE,.from=from,.to=to,.slot=to};}return none();
 }
 if(c==PLZ_PLACE_BACK){if(v->source!=SIZE_MAX){pickup_clear(v);return none();}v->stage=PLZ_PLACE_MENU;pointer_clear(v);return none();}
 if(c==PLZ_PLACE_ACCEPT){if(v->source==SIZE_MAX){if(occupied(rows,count,v->cursor)){v->source=v->cursor;v->source_row=rows[v->cursor];v->target=SIZE_MAX;}return none();}(void)confirm_target(v,rows,count,v->cursor);}
 return none();
}
static bool inside(PlzRect r,int x,int y){return r.w>0&&r.h>0&&x>=r.x&&y>=r.y&&x<r.x+r.w&&y<r.y+r.h;}
static PlzRect menu_row(unsigned i){return(PlzRect){65,98+(int)i*78,1150,70};}
static PlzRect confirm_button(unsigned i){return(PlzRect){i?670:180,460,430,72};}
static unsigned modal_button(const PlzHomePlacementView*v,int x,int y){
 if(v->stage==PLZ_PLACE_MENU){for(unsigned i=0;i<MENU_COUNT;i++)if(inside(menu_row(i),x,y))return i;}
 else if(v->stage==PLZ_PLACE_CONFIRM||v->stage==PLZ_PLACE_RESET_CONFIRM){for(unsigned i=0;i<2;i++)if(inside(confirm_button(i),x,y))return i;}
 return NO_BUTTON;
}
static int edge(const PlzMenuLayout*l,int x,int y){if(!l)return 0;int pad=l->grid.w/18;if(pad<30)pad=30;if(pad>72)pad=72;
 bool prev=l->start>0,next=l->start+l->visible<l->count;
 if(prev&&(inside(l->page_prev,x,y)||(y>=l->grid.y&&y<l->grid.y+l->grid.h&&x>=l->grid.x-pad&&x<l->grid.x+pad)))return -1;
 if(next&&(inside(l->page_next,x,y)||(y>=l->grid.y&&y<l->grid.y+l->grid.h&&x>=l->grid.x+l->grid.w-pad&&x<l->grid.x+l->grid.w+pad)))return 1;
 return 0;
}
static uint64_t after(uint64_t now,uint64_t ms){return UINT64_MAX-now<ms?UINT64_MAX:now+ms;}
PlzPlacementAction plz_home_placement_view_pointer(PlzHomePlacementView*v,const PlzMenuLayout*l,const size_t*rows,size_t count,const PlzPointerDragEvent*e,int w,int h,uint64_t now){
 if(!v||!e||v->stage==PLZ_PLACE_CLOSED)return none();
 if(e->cancelled){if(v->pointer_active&&e->source==v->pointer_source){if(v->stage==PLZ_PLACE_EDIT)pickup_clear(v);else pointer_clear(v);}return none();}
 int x=0,y=0;bool mapped=plz_pointer_map(e->x,e->y,w,h,&x,&y);size_t hit=SIZE_MAX;
 if(mapped&&l)plz_menu_touch(l,e->x,e->y,w,h,&hit);
 if(v->stage!=PLZ_PLACE_EDIT){
  if(e->pressed&&mapped){v->pointer_button=modal_button(v,x,y);v->pointer_active=v->pointer_button!=NO_BUTTON;v->pointer_source=e->source;v->start_x=x;v->start_y=y;if(v->pointer_active&&v->stage==PLZ_PLACE_MENU)v->menu_selected=v->pointer_button;}
  if(v->pointer_active&&e->source==v->pointer_source&&mapped&&(abs(x-v->start_x)+abs(y-v->start_y)>12))v->pointer_moved=true;
  if(e->released&&v->pointer_active&&e->source==v->pointer_source){unsigned target=mapped?modal_button(v,x,y):NO_BUTTON,original=v->pointer_button;bool moved=v->pointer_moved;pointer_clear(v);if(target==original&&!moved){if(v->stage==PLZ_PLACE_MENU)v->menu_selected=target;return plz_home_placement_view_command(v,target==1&&v->stage!=PLZ_PLACE_MENU?PLZ_PLACE_BACK:PLZ_PLACE_ACCEPT,rows,count);}}
  return none();
 }
 if(e->pressed&&mapped&&slot_ok(hit,count)){
  if(v->source==SIZE_MAX&&!occupied(rows,count,hit))return none();
  v->pointer_existing=v->source!=SIZE_MAX;if(!v->pointer_existing){v->source=hit;v->source_row=rows[hit];}
  v->pointer_active=true;v->pointer_source=e->source;v->start_x=x;v->start_y=y;v->cursor=hit;v->pointer_moved=false;v->edge_direction=0;v->edge_deadline=0;
  return(PlzPlacementAction){.kind=PLZ_PLACE_SELECT,.slot=hit};
 }
 if(!v->pointer_active||e->source!=v->pointer_source)return none();
 if(mapped&&(abs(x-v->start_x)+abs(y-v->start_y)>8))v->pointer_moved=true;
 if(e->released){bool valid=mapped&&slot_ok(hit,count)&&(v->pointer_existing||v->pointer_moved);pointer_clear(v);
  if(valid&&hit!=v->source){v->cursor=hit;(void)confirm_target(v,rows,count,hit);return(PlzPlacementAction){.kind=PLZ_PLACE_SELECT,.slot=hit};}
  pickup_clear(v);return none();}
 if(!e->down)return none();
 int dir=mapped?edge(l,x,y):0;
 if(dir){if(dir!=v->edge_direction||!v->edge_deadline||now<v->edge_seen_ms){v->edge_direction=dir;v->edge_deadline=after(now,EDGE_DELAY);}else if(now>=v->edge_deadline){v->edge_deadline=after(now,EDGE_REPEAT);v->edge_seen_ms=now;v->pointer_moved=true;return(PlzPlacementAction){.kind=PLZ_PLACE_PAGE,.page=dir};}}
 else{v->edge_direction=0;v->edge_deadline=0;}
 v->edge_seen_ms=now;
 if(mapped&&slot_ok(hit,count)&&hit!=v->cursor){v->cursor=hit;return(PlzPlacementAction){.kind=PLZ_PLACE_SELECT,.slot=hit};}
 return none();
}
static void rect(const PlzPaint*p,PlzRect r,int rad,uint32_t c){if(r.w>0&&r.h>0)p->rect(p->ctx,r,rad,c);}
static void text(const PlzPaint*p,PlzRect r,int size,uint32_t c,PlzTextAlign align,const char*s){if(r.w>0&&r.h>0)p->text(p->ctx,r,size,c,align,s?s:"");}
static void outline(const PlzPaint*p,PlzRect r,uint32_t c,int b){rect(p,(PlzRect){r.x,r.y,r.w,b},2,c);rect(p,(PlzRect){r.x,r.y+r.h-b,r.w,b},2,c);rect(p,(PlzRect){r.x,r.y,b,r.h},2,c);rect(p,(PlzRect){r.x+r.w-b,r.y,b,r.h},2,c);}
static const char*entry_name(const PlzVisualEntry*e,size_t n,size_t i){return e&&i<n&&e[i].name&&*e[i].name?e[i].name:"Selected tile";}
void plz_home_placement_view_paint(const PlzHomePlacementView*v,const PlzMenuLayout*l,const PlzVisualEntry*e,size_t count,const PlzPaint*p,PlzStyle style,const PlzCustomColors*pal){
 if(!v||!p||!p->rect||!p->text||v->stage==PLZ_PLACE_CLOSED)return;
 uint32_t bg=plz_theme_color(style,pal,PLZ_BG),card=plz_theme_color(style,pal,PLZ_SURFACE),txt=plz_theme_color(style,pal,PLZ_TEXT),accent=plz_theme_color(style,pal,PLZ_ACCENT),muted=plz_theme_color(style,pal,PLZ_MUTED);
 const char*open=v->open_hint?v->open_hint:"A",*back=v->back_hint?v->back_hint:"B",*pages=v->page_hint?v->page_hint:"L / R";char line[180];
 if(v->stage==PLZ_PLACE_MENU){
  rect(p,(PlzRect){0,0,1280,720},0,bg);text(p,(PlzRect){65,23,1150,54},32,txt,PLZ_TEXT_LEFT,"Plaza-NX2 / Home placement");
  for(unsigned i=0;i<MENU_COUNT;i++){PlzRect r=menu_row(i);bool selected=i==v->menu_selected,enabled=i!=4||v->can_undo;rect(p,r,12,card);if(selected)outline(p,r,accent,4);text(p,(PlzRect){r.x+18,r.y+4,380,34},24,enabled?txt:muted,PLZ_TEXT_LEFT,names[i]);text(p,(PlzRect){r.x+18,r.y+36,r.w-36,28},17,muted,PLZ_TEXT_LEFT,details[i]);if(i<3&&v->mode==modes[i])text(p,(PlzRect){r.x+r.w-180,r.y+5,162,28},18,accent,PLZ_TEXT_RIGHT,"ACTIVE");}
  snprintf(line,sizeof line,"%s Select   %s Back   |   Layout is saved separately for this style",open,back);text(p,(PlzRect){65,652,1150,48},19,muted,PLZ_TEXT_CENTER,line);return;
 }
 if(v->stage==PLZ_PLACE_EDIT){
  if(l){for(unsigned i=0;i<l->visible;i++){size_t slot=l->start+i;PlzRect r=l->tiles[i];if(slot==v->source)outline(p,r,accent,6);else if(slot==v->cursor)outline(p,r,accent,3);}}
  rect(p,(PlzRect){0,657,1280,63},0,card);if(v->source!=SIZE_MAX){
   /* Keep a visible carried-tile preview even after paging away from source. */
   PlzRect ghost={28,663,50,50};const PlzVisualEntry*en=e&&v->source<count?&e[v->source]:NULL;
   rect(p,ghost,8,en?en->icon_color:muted);if(en&&en->icon_rgba&&en->icon_w&&en->icon_h&&p->image)p->image(p->ctx,ghost,8,en->icon_rgba,en->icon_w,en->icon_h);else text(p,ghost,23,card,PLZ_TEXT_CENTER,en&&en->symbol&&*en->symbol?en->symbol:"+");outline(p,ghost,accent,3);
   snprintf(line,sizeof line,"Picked up: %s    |    Slot %zu → %zu",entry_name(e,count,v->source),v->source+1,v->cursor+1);text(p,(PlzRect){90,659,1160,28},19,txt,PLZ_TEXT_LEFT,line);snprintf(line,sizeof line,"%s Place   %s Cancel   %s Pages",open,back,pages);text(p,(PlzRect){90,687,1160,29},18,muted,PLZ_TEXT_LEFT,line);}
  else{snprintf(line,sizeof line,"Edit home placement    |    %s Pick up   %s Back   %s Pages   |   Touch drag",open,back,pages);text(p,(PlzRect){28,662,1224,53},20,txt,PLZ_TEXT_CENTER,line);}return;
 }
 /* Confirmation is deliberately separate so a drag release never commits. */
 rect(p,(PlzRect){122,176,1036,404},22,accent);rect(p,(PlzRect){128,182,1024,392},18,card);
 if(v->stage==PLZ_PLACE_RESET_CONFIRM){text(p,(PlzRect){180,218,920,52},31,txt,PLZ_TEXT_CENTER,"Reset this style's placement?");text(p,(PlzRect){180,288,920,52},21,muted,PLZ_TEXT_CENTER,"Your apps and virtual folders remain in the library.");text(p,(PlzRect){180,348,920,48},20,muted,PLZ_TEXT_CENTER,"The automatic arrangement returns. No files are moved.");}
 else{snprintf(line,sizeof line,"%s placement?",v->swap?"Swap":"Move");text(p,(PlzRect){180,213,920,52},31,txt,PLZ_TEXT_CENTER,line);text(p,(PlzRect){180,277,920,42},24,txt,PLZ_TEXT_CENTER,entry_name(e,count,v->source));snprintf(line,sizeof line,"Slot %zu → Slot %zu%s",v->source+1,v->target+1,v->swap?" (swap)":" (empty)");text(p,(PlzRect){180,327,920,42},22,muted,PLZ_TEXT_CENTER,line);if(v->swap)text(p,(PlzRect){180,370,920,40},21,muted,PLZ_TEXT_CENTER,entry_name(e,count,v->target));}
 PlzRect yes=confirm_button(0),no=confirm_button(1);rect(p,yes,12,accent);rect(p,no,12,bg);snprintf(line,sizeof line,"%s  Confirm",open);text(p,yes,24,card,PLZ_TEXT_CENTER,line);snprintf(line,sizeof line,"%s  Cancel",back);text(p,no,24,txt,PLZ_TEXT_CENTER,line);
}
