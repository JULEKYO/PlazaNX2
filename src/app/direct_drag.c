/* SPDX-License-Identifier: ISC */
#include "direct_drag.h"
#include <string.h>
#include <stdio.h>
#define HOLD_MS 450u
#define SLOP 18
#define EDGE_FIRST 450u
#define EDGE_REPEAT 600u
static PlzDirectDragAction action(PlzDirectDragActionKind kind,size_t slot,int page){return(PlzDirectDragAction){kind,slot,page};}
static uint64_t after(uint64_t t,uint64_t d){return UINT64_MAX-t<d?UINT64_MAX:t+d;}
static bool empty(PlzDirectIdentity a){return !a.folder&&!a.virtual_id&&!a.path[0];}
static bool eq(PlzDirectIdentity a,PlzDirectIdentity b){return a.folder==b.folder&&a.virtual_id==b.virtual_id&&!strcmp(a.path,b.path);}
static const PlzFolder*custom_folder(const PlzLibrary*,uint32_t);
bool plz_direct_drag_scope(const PlzLibraryView*v,const PlzLibrary*l){return v&&l&&(v->kind==PLZ_VIEW_HOME||(v->kind==PLZ_VIEW_FOLDER&&!v->generated_folder&&custom_folder(l,v->folder)));}
bool plz_direct_drag_home_hit(const PlzDirectDrag*d,int x,int y){return d&&d->stage==PLZ_DRAG_HELD&&d->scope_folder&&x>=850&&x<1260&&y>=642&&y<715;}
static bool get(const PlzLibraryView*v,const PlzLibrary*l,const size_t*rows,size_t count,size_t slot,PlzDirectIdentity*out){
 *out=(PlzDirectIdentity){0};
 if(!plz_direct_drag_scope(v,l)||!rows||count>PLZ_HOME_SLOT_MAX||slot>=PLZ_HOME_SLOT_MAX)return false;
 if(slot>=count||rows[slot]==PLZ_HOME_EMPTY)return true;
 if(rows[slot]>=v->count)return false;
 const PlzFolder*f=plz_library_view_folder(v,l,rows[slot]);const PlzEntry*e=plz_library_view_entry(v,l,rows[slot]);
 const PlzVirtualApp*app=plz_library_view_virtual(v,rows[slot]);if(app){if(v->kind!=PLZ_VIEW_HOME&&plz_library_view_virtual_folder_id(v,app->id)!=v->folder)return false;out->virtual_id=app->id;return true;}if(f){if(v->kind!=PLZ_VIEW_HOME)return false;out->folder=f->id;return out->folder!=0;}
 if(!e||!e->path[0]||e->hidden||e->content_only||(v->kind==PLZ_VIEW_FOLDER&&e->folder!=v->folder))return false;
 memcpy(out->path,e->path,strlen(e->path)+1);return true;
}
static bool matches(const PlzLibraryView*v,const PlzLibrary*l,const size_t*rows,size_t n,size_t slot,PlzDirectIdentity expected){PlzDirectIdentity got;return get(v,l,rows,n,slot,&got)&&eq(got,expected);}
static const PlzFolder*custom_folder(const PlzLibrary*l,uint32_t id){
 if(!id||plz_library_view_is_auto_folder(id))return NULL;
 for(size_t i=0;i<plz_folder_count(l);i++){const PlzFolder*f=plz_folder_at(l,i);if(f&&f->id==id&&!f->hidden)return f;}
 return NULL;
}
static void reset_gesture(PlzDirectDrag*d){d->stage=PLZ_DRAG_IDLE;d->source=PLZ_DRAG_NO_SOURCE;d->from=d->to=SIZE_MAX;d->picked=d->target=(PlzDirectIdentity){0};d->edge=0;d->edge_at=0;d->scope_folder=0;d->moved=d->can_folder_drop=false;d->pointer_known=false;d->lift_ms=0;d->motion=(PlzDragMotion){0};}
void plz_direct_drag_init(PlzDirectDrag*d){if(d){memset(d,0,sizeof*d);reset_gesture(d);}}
void plz_direct_drag_cancel(PlzDirectDrag*d){if(d)reset_gesture(d);}
void plz_direct_drag_clear_undo(PlzDirectDrag*d){if(d)d->undo_valid=false;}
PlzDirectDragAction plz_direct_drag_step(PlzDirectDrag*d,PlzStyle st,const PlzLibraryView*v,const PlzLibrary*l,const size_t*rows,size_t n,const PlzDirectDragInput*in){
 const PlzDirectDragAction none=action(PLZ_DRAG_IGNORE,SIZE_MAX,0);
 if(!d||!in)return none;
 if(d->stage==PLZ_DRAG_CONFIRM)return action(PLZ_DRAG_CONSUME,SIZE_MAX,0);
 if(d->stage==PLZ_DRAG_IDLE){
  if(!in->pressed||in->source==PLZ_DRAG_NO_SOURCE||!get(v,l,rows,n,in->slot,&d->picked)||empty(d->picked))return none;
  d->stage=PLZ_DRAG_PRESSED;d->scope_folder=v->kind==PLZ_VIEW_FOLDER?v->folder:0;d->source=in->source;d->style=st;d->from=d->to=in->slot;d->start_ms=d->last_ms=in->time_ms;d->x=in->x;d->y=in->y;
  return action(PLZ_DRAG_SELECT,d->from,0);
 }
 if(in->cancelled||in->source!=d->source||st!=d->style||in->time_ms<d->last_ms||!plz_direct_drag_scope(v,l)||(d->scope_folder?(v->kind!=PLZ_VIEW_FOLDER||v->folder!=d->scope_folder):v->kind!=PLZ_VIEW_HOME)||!matches(v,l,rows,n,d->from,d->picked)){
  reset_gesture(d);return action(PLZ_DRAG_CANCEL,SIZE_MAX,0);
 }
 d->last_ms=in->time_ms;
 if(d->source!=PLZ_DRAG_CONTROLLER){
  int64_t dx=(int64_t)in->x-d->x,dy=(int64_t)in->y-d->y;
  if(dx>SLOP||dx< -SLOP||dy>SLOP||dy< -SLOP)d->moved=true;
 }
 if(d->stage==PLZ_DRAG_PRESSED){
  if(in->released){
   size_t from=d->from;bool same=in->slot==from;bool tap=!d->moved&&same&&in->time_ms-d->start_ms<HOLD_MS;
   bool swipe=d->source==PLZ_DRAG_TOUCH&&d->moved;
   reset_gesture(d);return action(tap?PLZ_DRAG_TAP:swipe?PLZ_DRAG_SWIPE:PLZ_DRAG_CANCEL,from,0);
  }
  if(!in->down){reset_gesture(d);return action(PLZ_DRAG_CANCEL,SIZE_MAX,0);}
  if(in->time_ms-d->start_ms>=HOLD_MS&&!d->moved){
   d->stage=PLZ_DRAG_HELD;d->lift_ms=in->time_ms;d->pointer_known=in->position_known;d->pointer_x=in->x;d->pointer_y=in->y;return action(PLZ_DRAG_PICKUP,d->from,0);
  }
  return action(PLZ_DRAG_CONSUME,SIZE_MAX,0);
 }
 if(d->source!=PLZ_DRAG_CONTROLLER&&in->position_known){d->pointer_known=true;d->pointer_x=in->x;d->pointer_y=in->y;}
 if(d->scope_folder){
  /* A custom folder does not gain arbitrary nested placement. The only
     direct held destination is the explicit Home drop zone. */
  if(in->released){
   if(in->slot==PLZ_DRAG_HOME_ZONE||(d->source==PLZ_DRAG_CONTROLLER&&d->to==PLZ_DRAG_HOME_ZONE)){
    d->to=PLZ_DRAG_HOME_ZONE;d->stage=PLZ_DRAG_CONFIRM;return action(PLZ_DRAG_DROP,d->to,0);
   }
   reset_gesture(d);return action(PLZ_DRAG_CANCEL,SIZE_MAX,0);
  }
  if(!in->down){reset_gesture(d);return action(PLZ_DRAG_CANCEL,SIZE_MAX,0);}
  if(in->slot==PLZ_DRAG_HOME_ZONE)d->to=PLZ_DRAG_HOME_ZONE;
  else d->to=d->from;
  return action(PLZ_DRAG_CONSUME,SIZE_MAX,0);
 }
 if(in->released){
  if(in->slot==SIZE_MAX||in->slot==d->from||!get(v,l,rows,n,in->slot,&d->target)){
   reset_gesture(d);return action(PLZ_DRAG_CANCEL,SIZE_MAX,0);
  }
  d->to=in->slot;d->can_folder_drop=(d->picked.path[0]||(d->picked.virtual_id&&(v->virtual_home&plz_virtual_app_home_bit(d->picked.virtual_id))))&&custom_folder(l,d->target.folder);
  d->stage=PLZ_DRAG_CONFIRM;return action(PLZ_DRAG_DROP,d->to,0);
 }
 if(!in->down){reset_gesture(d);return action(PLZ_DRAG_CANCEL,SIZE_MAX,0);}
 int edge=in->edge<0?-1:in->edge>0?1:0;
 if(in->page_pressed&&edge){d->edge=0;d->edge_at=0;return action(PLZ_DRAG_PAGE,SIZE_MAX,edge);}
 if(edge){if(edge!=d->edge){d->edge=edge;d->edge_at=after(in->time_ms,EDGE_FIRST);}else if(in->time_ms>=d->edge_at){d->edge_at=after(in->time_ms,EDGE_REPEAT);return action(PLZ_DRAG_PAGE,SIZE_MAX,edge);}}
 else{d->edge=0;d->edge_at=0;}
 if(in->slot!=SIZE_MAX&&in->slot<PLZ_HOME_SLOT_MAX&&in->slot!=d->to){d->to=in->slot;return action(PLZ_DRAG_SELECT,d->to,0);}
 return action(PLZ_DRAG_CONSUME,SIZE_MAX,0);
}
PlzResult plz_direct_drag_confirm(PlzDirectDrag*d,PlzDirectDropKind kind,PlzHomePlacement*p,PlzStyle st,PlzLibraryView*v,PlzLibrary*l,const size_t*rows,size_t n){
 if(!d||d->stage!=PLZ_DRAG_CONFIRM||st!=d->style||(unsigned)kind>PLZ_DROP_TO_HOME||
    !plz_direct_drag_scope(v,l)||!matches(v,l,rows,n,d->from,d->picked)){plz_direct_drag_cancel(d);return PLZ_INVALID;}
 bool out=d->scope_folder!=0;
 if(out?(kind!=PLZ_DROP_TO_HOME||v->kind!=PLZ_VIEW_FOLDER||v->folder!=d->scope_folder||d->to!=PLZ_DRAG_HOME_ZONE):
   (kind==PLZ_DROP_TO_HOME||v->kind!=PLZ_VIEW_HOME||!matches(v,l,rows,n,d->to,d->target))){plz_direct_drag_cancel(d);return PLZ_INVALID;}
 PlzResult r=PLZ_INVALID;
 if(kind==PLZ_DROP_IN_FOLDER||kind==PLZ_DROP_TO_HOME){
  const PlzEntry*e=plz_entry_find(l,d->picked.path);uint32_t destination=out?0:d->target.folder;
  if(d->picked.virtual_id){
   PlzVirtualAppId id=d->picked.virtual_id;uint32_t old=plz_library_view_virtual_folder_id(v,id);
   bool home=!!(v->virtual_home&plz_virtual_app_home_bit(id));
   if((out&&old==d->scope_folder&&!home&&custom_folder(l,old))||(!out&&!old&&home&&d->can_folder_drop&&custom_folder(l,destination))){
    r=plz_library_view_virtual_action(v,l,id,PLZ_VIRTUAL_MOVE,destination);
    if(r==PLZ_OK){d->undo_folder=true;d->undo_old_folder=old;d->undo_new_folder=destination;d->undo_home=home;d->undo_after_home=!destination;}
   }
  }else if(e&&((out&&e->folder==d->scope_folder&&custom_folder(l,d->scope_folder))||(!out&&d->can_folder_drop&&custom_folder(l,d->target.folder)))){
   uint32_t old=e->folder;bool home=e->on_home;const char*paths[]={d->picked.path};r=plz_entries_move_to_folder(l,paths,1,destination);
   if(r==PLZ_OK){d->undo_folder=true;d->undo_old_folder=old;d->undo_new_folder=destination;d->undo_home=home;d->undo_after_home=e->on_home;}
  }
 }else{
  r=plz_home_placement_move_direct(p,st,v,l,d->from,d->to);
  if(r==PLZ_OK)d->undo_folder=false;
 }
 if(r==PLZ_OK){d->undo_valid=true;d->undo_style=st;d->undo_from=d->from;d->undo_to=d->to;d->undo_picked=d->picked;d->undo_target=d->target;}
 reset_gesture(d);return r;
}
PlzResult plz_direct_drag_undo(PlzDirectDrag*d,PlzHomePlacement*p,PlzStyle st,PlzLibraryView*v,PlzLibrary*l,const size_t*rows,size_t n){
 if(!d||!d->undo_valid||d->stage!=PLZ_DRAG_IDLE||d->undo_style!=st)return PLZ_INVALID;
 PlzResult r=PLZ_INVALID;
 if(d->undo_folder){
  const PlzEntry*e=plz_entry_find(l,d->undo_picked.path);
  if(d->undo_picked.virtual_id){
   PlzVirtualAppId id=d->undo_picked.virtual_id;uint32_t folder=plz_library_view_virtual_folder_id(v,id);
   bool home=!!(v->virtual_home&plz_virtual_app_home_bit(id));
   if(folder==d->undo_new_folder&&home==d->undo_after_home&&(!d->undo_old_folder||custom_folder(l,d->undo_old_folder)))
    r=plz_library_view_virtual_action(v,l,id,PLZ_VIRTUAL_MOVE,d->undo_old_folder);
  }else if(e&&!e->hidden&&!e->content_only&&e->folder==d->undo_new_folder&&e->on_home==d->undo_after_home&&(!d->undo_old_folder||custom_folder(l,d->undo_old_folder))&&
     (!d->undo_home||e->kind==PLZ_INSTALLED_TITLE||e->kind==PLZ_ROM_SHORTCUT||plz_inventory_path_allowed(e->path))){
   bool is_game=e->kind!=PLZ_HOME_BREW;
   r=plz_entry_folder(l,e->path,d->undo_old_folder);
   if(r==PLZ_OK&&is_game)r=plz_entry_on_home(l,e->path,d->undo_home);
  }
 }else if(matches(v,l,rows,n,d->undo_to,d->undo_picked)&&matches(v,l,rows,n,d->undo_from,d->undo_target)&&plz_home_placement_undo(p,st))r=PLZ_OK;
 if(r==PLZ_OK)d->undo_valid=false;
 return r;
}
/* A fixed 0..1000 cubic ease-out cannot overshoot. Time jumps or a
 * reduced-motion toggle settle immediately rather than restarting. */
static unsigned ease(uint64_t elapsed,unsigned duration,bool reduced){
 unsigned t=plz_motion_progress(elapsed,duration,reduced),u=1000u-t;
 return 1000u-(unsigned)((uint64_t)u*u*u/1000000u);
}
static int lerp(int a,int b,unsigned n){return a+(int)(((int64_t)b-a)*n/1000);}
static int clamp(int x,int a,int b){return x<a?a:x>b?b:x;}
static bool slot_rect(const PlzMenuLayout*l,size_t slot,PlzRect*out){
 if(!l||slot<l->start||slot-l->start>=l->capacity||slot-l->start>=PLZ_VIEW_TILES)return false;
 *out=l->tiles[slot-l->start];return out->w>=40&&out->h>=40;
}
bool plz_direct_drag_preview_rect(PlzDirectDrag*d,const PlzMenuLayout*l,uint64_t now,unsigned duration,bool reduced,PlzRect*out,unsigned*lift){
 if(!d||!l||!out||!lift||d->stage!=PLZ_DRAG_HELD)return false;
 PlzRect source={0},target={0};bool has_source=slot_rect(l,d->from,&source),has_target=slot_rect(l,l->selected,&target);
 if(!has_source&&!has_target)return false;
 if(!has_source)source=target;
 if(!has_target)target=source;
 int side=source.w<source.h?source.w:source.h;
 side=clamp(side*3/4,76,148);
 PlzDragMotion*m=&d->motion;
 if(reduced||!duration||now<d->lift_ms||(m->ready&&now<m->last_ms))m->lift_settled=true;
 *lift=m->lift_settled?1000:ease(now-d->lift_ms,duration,false);
 if(*lift==1000)m->lift_settled=true;
 int x=target.x+target.w/2,y=target.y+target.h/2;
 if(d->source!=PLZ_DRAG_CONTROLLER&&d->pointer_known){x=clamp(d->pointer_x,0,1279);y=clamp(d->pointer_y,0,719);}
 else if(d->scope_folder&&d->to==PLZ_DRAG_HOME_ZONE){x=1055;y=660;}
 if(!m->ready||reduced||now<m->last_ms){
  bool settled=m->lift_settled;*m=(PlzDragMotion){.ready=true,.lift_settled=settled,.x=x,.y=y,.from_x=x,.from_y=y,.target_x=x,.target_y=y,.moved_ms=now,.last_ms=now};
 }else if(d->source!=PLZ_DRAG_CONTROLLER){
  /* Pointer tracks its real position without lag; only vertical lift eases. */
  m->x=m->from_x=m->target_x=x;m->y=m->from_y=m->target_y=y;m->moved_ms=now;
 }else{
  unsigned p=ease(now>=m->moved_ms?now-m->moved_ms:0,duration,false);
  m->x=lerp(m->from_x,m->target_x,p);m->y=lerp(m->from_y,m->target_y,p);
  if(x!=m->target_x||y!=m->target_y){m->from_x=m->x;m->from_y=m->y;m->target_x=x;m->target_y=y;m->moved_ms=now;}
 }
 m->last_ms=now;
 side+=side*(int)*lift/10000;int h=side+26;
 int elevation=(int)(18u*(*lift)/1000u);int shadow=10;
 out->w=side;out->h=h;
 out->x=clamp(m->x-side/2,12,1280-side-12-shadow);
 out->y=clamp(m->y-h/2-elevation,12,642-h-shadow);
 return true;
}
static const char*name(const PlzVisualEntry*e,size_t n,size_t i){return e&&i<n&&e[i].name&&*e[i].name?e[i].name:"Empty slot";}
void plz_direct_drag_paint(PlzDirectDrag*d,const PlzMenuLayout*l,const PlzVisualEntry*e,size_t n,const PlzPaint*p,PlzStyle st,const PlzCustomColors*pal,uint64_t now,unsigned duration,bool reduced){
 if(!d||!p||!p->rect||!p->text||(d->stage!=PLZ_DRAG_HELD&&d->stage!=PLZ_DRAG_CONFIRM))return;
 uint32_t bg=plz_theme_color(st,pal,PLZ_BG),card=plz_theme_color(st,pal,PLZ_SURFACE),txt=plz_theme_color(st,pal,PLZ_TEXT),accent=plz_theme_color(st,pal,PLZ_ACCENT);
 if(d->stage==PLZ_DRAG_HELD){
  if(l)for(unsigned i=0;i<l->visible;i++){size_t slot=l->start+i;if(slot!=d->from&&slot!=d->to)continue;PlzRect r=plz_menu_visual_tile_rect(l,i);if(r.w<4||r.h<4)continue;
   p->rect(p->ctx,(PlzRect){r.x,r.y,r.w,4},1,accent);p->rect(p->ctx,(PlzRect){r.x,r.y+r.h-4,r.w,4},1,accent);p->rect(p->ctx,(PlzRect){r.x,r.y,4,r.h},1,accent);p->rect(p->ctx,(PlzRect){r.x+r.w-4,r.y,4,r.h},1,accent);}
  /* Read the current frame's art only (never retain a cache pointer). The
     underlying source is a visible virtual placeholder; hitboxes are unchanged. */
  PlzRect src,preview;unsigned lift;
  if(slot_rect(l,d->from,&src)){
   p->rect(p->ctx,src,12,card);
   p->rect(p->ctx,(PlzRect){src.x+4,src.y+4,src.w-8,src.h-8},10,bg);
   p->text(p->ctx,src,18,txt,PLZ_TEXT_CENTER,"Moving");
  }
  if(e&&d->from<n&&e[d->from].name&&plz_direct_drag_preview_rect(d,l,now,duration,reduced,&preview,&lift))
   plz_menu_drag_preview_paint(p,preview,&e[d->from],st,pal,lift);
  if(d->scope_folder){
   p->rect(p->ctx,(PlzRect){20,642,810,73},12,card);p->text(p->ctx,(PlzRect){30,644,790,30},20,txt,PLZ_TEXT_CENTER,name(e,n,d->from));
   p->text(p->ctx,(PlzRect){30,675,790,32},18,txt,PLZ_TEXT_CENTER,"Hold Open + Options, or drag to Home | Back cancels");
   p->rect(p->ctx,(PlzRect){850,642,410,73},12,d->to==PLZ_DRAG_HOME_ZONE?accent:card);
   p->text(p->ctx,(PlzRect){850,642,410,73},24,d->to==PLZ_DRAG_HOME_ZONE?card:txt,PLZ_TEXT_CENTER,"Drop here: Home");
   return;
  }
  p->rect(p->ctx,(PlzRect){20,650,1240,66},12,card);p->text(p->ctx,(PlzRect){40,652,1200,30},20,txt,PLZ_TEXT_CENTER,name(e,n,d->from));p->text(p->ctx,(PlzRect){40,682,1200,28},18,txt,PLZ_TEXT_CENTER,"Release to place | L/R or hold edge for pages | B Cancel");return;
 }
 p->rect(p->ctx,(PlzRect){130,176,1020,376},20,card);
 p->text(p->ctx,(PlzRect){160,196,960,56},31,txt,PLZ_TEXT_CENTER,"Confirm Home arrangement");
 char line[180];if(d->scope_folder)snprintf(line,sizeof line,"Move out of virtual folder to Home");else snprintf(line,sizeof line,"Slot %zu to slot %zu",d->from+1,d->to+1);p->text(p->ctx,(PlzRect){160,260,960,46},23,txt,PLZ_TEXT_CENTER,line);
 p->text(p->ctx,(PlzRect){160,310,960,42},21,txt,PLZ_TEXT_CENTER,name(e,n,d->from));p->text(p->ctx,(PlzRect){160,354,960,42},20,txt,PLZ_TEXT_CENTER,d->scope_folder?"Home (no files moved)":name(e,n,d->to));
 p->rect(p->ctx,(PlzRect){170,440,300,72},12,accent);p->text(p->ctx,(PlzRect){170,440,300,72},22,card,PLZ_TEXT_CENTER,d->scope_folder?"A Move to Home":empty(d->target)?"A Move":"A Swap");
 if(d->can_folder_drop){p->rect(p->ctx,(PlzRect){490,440,300,72},12,accent);p->text(p->ctx,(PlzRect){490,440,300,72},22,card,PLZ_TEXT_CENTER,"X Into folder");}
 p->rect(p->ctx,(PlzRect){810,440,300,72},12,bg);p->text(p->ctx,(PlzRect){810,440,300,72},22,txt,PLZ_TEXT_CENTER,"B Cancel");
}
