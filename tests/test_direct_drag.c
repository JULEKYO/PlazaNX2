/* SPDX-License-Identifier: ISC */
#include "direct_drag.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static void rebuild(PlzHomePlacement*p,PlzLibraryView*v,PlzLibrary*l,size_t*rows,size_t*n){bool changed=false;assert(plz_library_view_rebuild(v,l));assert(plz_home_placement_build(p,PLZ_DS,v,l,rows,n,&changed));}
static size_t app_slot(PlzLibraryView*v,PlzLibrary*l,size_t*rows,size_t n,const char*path){for(size_t i=0;i<n;i++){const PlzEntry*e=rows[i]==SIZE_MAX?NULL:plz_library_view_entry(v,l,rows[i]);if(e&&!strcmp(e->path,path))return i;}return SIZE_MAX;}
static size_t folder_slot(PlzLibraryView*v,PlzLibrary*l,size_t*rows,size_t n,uint32_t id){for(size_t i=0;i<n;i++){const PlzFolder*f=rows[i]==SIZE_MAX?NULL:plz_library_view_folder(v,l,rows[i]);if(f&&f->id==id)return i;}return SIZE_MAX;}
static size_t virtual_slot(PlzLibraryView*v,size_t*rows,size_t n,PlzVirtualAppId id){for(size_t i=0;i<n;i++){const PlzVirtualApp*a=rows[i]==SIZE_MAX?NULL:plz_library_view_virtual(v,rows[i]);if(a&&a->id==id)return i;}return SIZE_MAX;}
static PlzDirectDragAction step(PlzDirectDrag*d,PlzLibraryView*v,PlzLibrary*l,size_t*rows,size_t n,PlzDirectDragSource source,size_t slot,uint64_t ms,bool press,bool down,bool release,int x,int y,int edge,bool page){
 PlzDirectDragInput in={source,press,down,release,false,slot,x,y,edge,page,ms,source!=PLZ_DRAG_CONTROLLER};return plz_direct_drag_step(d,PLZ_DS,v,l,rows,n,&in);
}
static void pickup(PlzDirectDrag*d,PlzLibraryView*v,PlzLibrary*l,size_t*rows,size_t n,size_t from,PlzDirectDragSource src,uint64_t t){
 assert(step(d,v,l,rows,n,src,from,t,true,true,false,120,100,0,false).kind==PLZ_DRAG_SELECT);
 assert(step(d,v,l,rows,n,src,from,t+450,false,true,false,120,100,0,false).kind==PLZ_DRAG_PICKUP);
}
static void drop(PlzDirectDrag*d,PlzLibraryView*v,PlzLibrary*l,size_t*rows,size_t n,size_t target,PlzDirectDragSource src,uint64_t t){
 assert(step(d,v,l,rows,n,src,target,t,false,false,true,400,300,0,false).kind==PLZ_DRAG_DROP);
}
int main(void){
 const char*a="sdmc:/switch/a.nro",*b="sdmc:/switch/b.nro";PlzLibrary*l=plz_library_new(32);assert(l);
 assert(plz_entry_discover(l,a,"Alpha",PLZ_HOME_BREW)==PLZ_OK);assert(plz_entry_discover(l,b,"Beta",PLZ_HOME_BREW)==PLZ_OK);
 uint32_t folder;assert(plz_folder_create(l,"Test folder",0x112233,&folder)==PLZ_OK);
 assert(plz_entry_discover_installed(l,0x33,"Game",PLZ_PLATFORM_SWITCH1)==PLZ_OK);
 const char*g="title:0000000000000033";assert(plz_entry_on_home(l,g,true)==PLZ_OK);
 PlzLibraryView v;plz_library_view_init(&v);assert(plz_library_view_select(&v,l,PLZ_VIEW_HOME,0));
 PlzHomePlacement*p=plz_home_placement_new();assert(p);size_t rows[PLZ_HOME_SLOT_MAX],n;rebuild(p,&v,l,rows,&n);
 PlzDirectDrag d;plz_direct_drag_init(&d);size_t from=app_slot(&v,l,rows,n,a),target=app_slot(&v,l,rows,n,b);
 assert(from!=SIZE_MAX&&target!=SIZE_MAX);
 assert(step(&d,&v,l,rows,n,PLZ_DRAG_CONTROLLER,from,100,true,true,false,0,0,0,false).kind==PLZ_DRAG_SELECT);
 assert(step(&d,&v,l,rows,n,PLZ_DRAG_CONTROLLER,from,200,false,false,true,0,0,0,false).kind==PLZ_DRAG_TAP);
 assert(plz_home_placement_mode(p,PLZ_DS)==PLZ_HOME_AUTOMATIC);
 pickup(&d,&v,l,rows,n,from,PLZ_DRAG_CONTROLLER,205);
 assert(step(&d,&v,l,rows,n,PLZ_DRAG_CONTROLLER,from,660,false,false,true,0,0,0,false).kind==PLZ_DRAG_CANCEL);
 pickup(&d,&v,l,rows,n,from,PLZ_DRAG_USB,700);
 assert(step(&d,&v,l,rows,n,PLZ_DRAG_TOUCH,target,1151,false,true,false,120,100,0,false).kind==PLZ_DRAG_CANCEL);
 assert(step(&d,&v,l,rows,n,PLZ_DRAG_TOUCH,from,300,true,true,false,100,100,0,false).kind==PLZ_DRAG_SELECT);
 assert(step(&d,&v,l,rows,n,PLZ_DRAG_TOUCH,target,380,false,true,false,200,100,0,false).kind==PLZ_DRAG_CONSUME);
 assert(step(&d,&v,l,rows,n,PLZ_DRAG_TOUCH,target,420,false,false,true,200,100,0,false).kind==PLZ_DRAG_SWIPE);
 pickup(&d,&v,l,rows,n,from,PLZ_DRAG_CONTROLLER,500);
 assert(step(&d,&v,l,rows,n,PLZ_DRAG_CONTROLLER,from,960,false,true,false,0,0,1,true).kind==PLZ_DRAG_PAGE);
 drop(&d,&v,l,rows,n,12,PLZ_DRAG_CONTROLLER,1000);
 assert(plz_home_placement_mode(p,PLZ_DS)==PLZ_HOME_AUTOMATIC);plz_direct_drag_cancel(&d);
 assert(plz_home_placement_mode(p,PLZ_DS)==PLZ_HOME_AUTOMATIC&&!d.undo_valid);
 pickup(&d,&v,l,rows,n,from,PLZ_DRAG_TOUCH,2000);
 assert(step(&d,&v,l,rows,n,PLZ_DRAG_TOUCH,from,2500,false,true,false,100,100,1,false).kind==PLZ_DRAG_CONSUME);
 assert(step(&d,&v,l,rows,n,PLZ_DRAG_TOUCH,from,2950,false,true,false,100,100,1,false).kind==PLZ_DRAG_PAGE);
 drop(&d,&v,l,rows,n,12,PLZ_DRAG_TOUCH,3000);
 assert(plz_direct_drag_confirm(&d,PLZ_DROP_SWAP_OR_MOVE,p,PLZ_DS,&v,l,rows,n)==PLZ_OK);
 rebuild(p,&v,l,rows,&n);assert(plz_home_placement_mode(p,PLZ_DS)==PLZ_HOME_MANUAL&&app_slot(&v,l,rows,n,a)==12&&rows[from]==SIZE_MAX);
 assert(plz_direct_drag_undo(&d,p,PLZ_DS,&v,l,rows,n)==PLZ_OK);rebuild(p,&v,l,rows,&n);
 assert(plz_home_placement_mode(p,PLZ_DS)==PLZ_HOME_AUTOMATIC&&app_slot(&v,l,rows,n,a)==from);
 size_t fs=folder_slot(&v,l,rows,n,folder);assert(fs!=SIZE_MAX);
 pickup(&d,&v,l,rows,n,fs,PLZ_DRAG_CONTROLLER,4000);drop(&d,&v,l,rows,n,target,PLZ_DRAG_CONTROLLER,4501);
 assert(!d.can_folder_drop&&plz_direct_drag_confirm(&d,PLZ_DROP_SWAP_OR_MOVE,p,PLZ_DS,&v,l,rows,n)==PLZ_OK);
 rebuild(p,&v,l,rows,&n);assert(folder_slot(&v,l,rows,n,folder)==target&&app_slot(&v,l,rows,n,b)==fs);
 assert(plz_direct_drag_undo(&d,p,PLZ_DS,&v,l,rows,n)==PLZ_OK);rebuild(p,&v,l,rows,&n);
 size_t game=app_slot(&v,l,rows,n,g);assert(game!=SIZE_MAX);fs=folder_slot(&v,l,rows,n,folder);
 pickup(&d,&v,l,rows,n,game,PLZ_DRAG_TOUCH,5000);drop(&d,&v,l,rows,n,fs,PLZ_DRAG_TOUCH,5501);
 assert(d.can_folder_drop&&plz_direct_drag_confirm(&d,PLZ_DROP_IN_FOLDER,p,PLZ_DS,&v,l,rows,n)==PLZ_OK);
 assert(plz_entry_find(l,g)->folder==folder&&!plz_entry_find(l,g)->on_home);
 rebuild(p,&v,l,rows,&n);assert(plz_direct_drag_undo(&d,p,PLZ_DS,&v,l,rows,n)==PLZ_OK);
 assert(plz_entry_find(l,g)->folder==0&&plz_entry_find(l,g)->on_home);
 rebuild(p,&v,l,rows,&n);from=app_slot(&v,l,rows,n,a);target=app_slot(&v,l,rows,n,b);
 pickup(&d,&v,l,rows,n,from,PLZ_DRAG_TOUCH,6000);drop(&d,&v,l,rows,n,target,PLZ_DRAG_TOUCH,6501);
 size_t temp=rows[target];rows[target]=rows[from];rows[from]=temp;
 assert(plz_direct_drag_confirm(&d,PLZ_DROP_SWAP_OR_MOVE,p,PLZ_DS,&v,l,rows,n)==PLZ_INVALID);assert(plz_home_placement_mode(p,PLZ_DS)==PLZ_HOME_AUTOMATIC);
 /* Direct move out: custom folder scope, no generated or hidden folder.
    Pick/drop itself never changes library metadata. */
 assert(plz_entry_folder(l,a,folder)==PLZ_OK);
 assert(plz_library_view_open_folder(&v,l,folder)&&plz_direct_drag_scope(&v,l));
 n=v.count;for(size_t i=0;i<n;i++)rows[i]=i;from=app_slot(&v,l,rows,n,a);assert(from!=SIZE_MAX);
 pickup(&d,&v,l,rows,n,from,PLZ_DRAG_TOUCH,7000);
 assert(plz_direct_drag_home_hit(&d,900,680)&&!plz_direct_drag_home_hit(&d,100,100));
 assert(step(&d,&v,l,rows,n,PLZ_DRAG_TOUCH,PLZ_DRAG_HOME_ZONE,7455,false,true,false,900,680,0,false).kind==PLZ_DRAG_CONSUME);
 drop(&d,&v,l,rows,n,PLZ_DRAG_HOME_ZONE,PLZ_DRAG_TOUCH,7500);
 assert(plz_entry_find(l,a)->folder==folder);plz_direct_drag_cancel(&d);assert(plz_entry_find(l,a)->folder==folder);
 pickup(&d,&v,l,rows,n,from,PLZ_DRAG_CONTROLLER,8000);
 assert(step(&d,&v,l,rows,n,PLZ_DRAG_CONTROLLER,PLZ_DRAG_HOME_ZONE,8455,false,true,false,0,0,0,false).kind==PLZ_DRAG_CONSUME);
 drop(&d,&v,l,rows,n,PLZ_DRAG_HOME_ZONE,PLZ_DRAG_CONTROLLER,8500);
 assert(plz_direct_drag_confirm(&d,PLZ_DROP_TO_HOME,p,PLZ_DS,&v,l,rows,n)==PLZ_OK);
 assert(plz_entry_find(l,a)->folder==0&&!plz_entry_find(l,a)->on_home);
 assert(plz_library_view_select(&v,l,PLZ_VIEW_HOME,0));rebuild(p,&v,l,rows,&n);assert(app_slot(&v,l,rows,n,a)!=SIZE_MAX);
 assert(plz_direct_drag_undo(&d,p,PLZ_DS,&v,l,rows,n)==PLZ_OK&&plz_entry_find(l,a)->folder==folder);
 assert(plz_entry_folder(l,g,folder)==PLZ_OK&&!plz_entry_find(l,g)->on_home);
 assert(plz_library_view_open_folder(&v,l,folder));n=v.count;for(size_t i=0;i<n;i++)rows[i]=i;game=app_slot(&v,l,rows,n,g);
 pickup(&d,&v,l,rows,n,game,PLZ_DRAG_TOUCH,9000);drop(&d,&v,l,rows,n,PLZ_DRAG_HOME_ZONE,PLZ_DRAG_TOUCH,9500);
 assert(plz_direct_drag_confirm(&d,PLZ_DROP_TO_HOME,p,PLZ_DS,&v,l,rows,n)==PLZ_OK&&plz_entry_find(l,g)->folder==0&&plz_entry_find(l,g)->on_home);
 assert(plz_library_view_select(&v,l,PLZ_VIEW_HOME,0));rebuild(p,&v,l,rows,&n);assert(app_slot(&v,l,rows,n,g)!=SIZE_MAX);
 assert(plz_direct_drag_undo(&d,p,PLZ_DS,&v,l,rows,n)==PLZ_OK&&plz_entry_find(l,g)->folder==folder&&!plz_entry_find(l,g)->on_home);
 assert(plz_entry_on_home(l,g,true)==PLZ_OK); /* Exact previous pinned custom-folder state. */
 assert(plz_library_view_open_folder(&v,l,folder));n=v.count;for(size_t i=0;i<n;i++)rows[i]=i;game=app_slot(&v,l,rows,n,g);
 pickup(&d,&v,l,rows,n,game,PLZ_DRAG_CONTROLLER,10000);drop(&d,&v,l,rows,n,PLZ_DRAG_HOME_ZONE,PLZ_DRAG_CONTROLLER,10500);
 assert(plz_direct_drag_confirm(&d,PLZ_DROP_TO_HOME,p,PLZ_DS,&v,l,rows,n)==PLZ_OK);
 assert(plz_library_view_select(&v,l,PLZ_VIEW_HOME,0));rebuild(p,&v,l,rows,&n);
 assert(plz_direct_drag_undo(&d,p,PLZ_DS,&v,l,rows,n)==PLZ_OK&&plz_entry_find(l,g)->folder==folder&&plz_entry_find(l,g)->on_home);
 assert(plz_library_view_open_folder(&v,l,folder));n=v.count;for(size_t i=0;i<n;i++)rows[i]=i;from=app_slot(&v,l,rows,n,a);
 pickup(&d,&v,l,rows,n,from,PLZ_DRAG_TOUCH,11000);drop(&d,&v,l,rows,n,PLZ_DRAG_HOME_ZONE,PLZ_DRAG_TOUCH,11500);
 assert(plz_entry_folder(l,a,0)==PLZ_OK);assert(plz_direct_drag_confirm(&d,PLZ_DROP_TO_HOME,p,PLZ_DS,&v,l,rows,n)==PLZ_INVALID);
 assert(plz_library_view_open_folder(&v,l,folder));assert(plz_folder_hidden(l,folder,true)==PLZ_OK&&!plz_direct_drag_scope(&v,l));assert(plz_folder_hidden(l,folder,false)==PLZ_OK);
 assert(plz_library_view_open_folder(&v,l,PLZ_FOLDER_AUTO_SWITCH1)&&!plz_direct_drag_scope(&v,l));
 /* Typed built-in Home drag, cancel, same ordinary folder, preserved star,
    exact manual dormant slot, direct folder-to-Home, stale undo rejection. */
 assert(plz_library_view_select(&v,l,PLZ_VIEW_HOME,0));v.virtual_enabled=true;
 assert(plz_library_view_virtual_action(&v,l,PLZ_VAPP_MUSIC,PLZ_VIRTUAL_PIN,0)==PLZ_OK);
 assert(plz_library_view_virtual_action(&v,l,PLZ_VAPP_MUSIC,PLZ_VIRTUAL_FAVOURITE,0)==PLZ_OK);
 assert(plz_home_placement_set_mode(p,PLZ_DS,PLZ_HOME_MANUAL,&v,l)==PLZ_OK);rebuild(p,&v,l,rows,&n);
 size_t music=virtual_slot(&v,rows,n,PLZ_VAPP_MUSIC);fs=folder_slot(&v,l,rows,n,folder);assert(music!=SIZE_MAX&&fs!=SIZE_MAX);
 pickup(&d,&v,l,rows,n,music,PLZ_DRAG_TOUCH,12000);drop(&d,&v,l,rows,n,fs,PLZ_DRAG_TOUCH,12500);
 assert(d.can_folder_drop);plz_direct_drag_cancel(&d);assert(v.virtual_home&plz_virtual_app_home_bit(PLZ_VAPP_MUSIC));assert(plz_library_view_virtual_favourite(&v,PLZ_VAPP_MUSIC)&&!plz_library_view_virtual_folder_id(&v,PLZ_VAPP_MUSIC));
 pickup(&d,&v,l,rows,n,music,PLZ_DRAG_CONTROLLER,13000);drop(&d,&v,l,rows,n,fs,PLZ_DRAG_CONTROLLER,13500);
 assert(d.can_folder_drop&&plz_direct_drag_confirm(&d,PLZ_DROP_IN_FOLDER,p,PLZ_DS,&v,l,rows,n)==PLZ_OK);
 assert(!(v.virtual_home&plz_virtual_app_home_bit(PLZ_VAPP_MUSIC))&&plz_library_view_virtual_folder_id(&v,PLZ_VAPP_MUSIC)==folder&&plz_library_view_virtual_favourite(&v,PLZ_VAPP_MUSIC));
 rebuild(p,&v,l,rows,&n);assert(virtual_slot(&v,rows,n,PLZ_VAPP_MUSIC)==SIZE_MAX);
 assert(plz_direct_drag_undo(&d,p,PLZ_DS,&v,l,rows,n)==PLZ_OK);rebuild(p,&v,l,rows,&n);assert(virtual_slot(&v,rows,n,PLZ_VAPP_MUSIC)==music);
 pickup(&d,&v,l,rows,n,music,PLZ_DRAG_TOUCH,14000);drop(&d,&v,l,rows,n,fs,PLZ_DRAG_TOUCH,14500);
 assert(plz_direct_drag_confirm(&d,PLZ_DROP_IN_FOLDER,p,PLZ_DS,&v,l,rows,n)==PLZ_OK);
 assert(plz_library_view_open_folder(&v,l,folder));n=v.count;for(size_t i=0;i<n;i++)rows[i]=i;music=virtual_slot(&v,rows,n,PLZ_VAPP_MUSIC);assert(music!=SIZE_MAX);
 pickup(&d,&v,l,rows,n,music,PLZ_DRAG_TOUCH,15000);drop(&d,&v,l,rows,n,PLZ_DRAG_HOME_ZONE,PLZ_DRAG_TOUCH,15500);plz_direct_drag_cancel(&d);
 assert(plz_library_view_virtual_folder_id(&v,PLZ_VAPP_MUSIC)==folder);
 pickup(&d,&v,l,rows,n,music,PLZ_DRAG_CONTROLLER,16000);drop(&d,&v,l,rows,n,PLZ_DRAG_HOME_ZONE,PLZ_DRAG_CONTROLLER,16500);
 assert(plz_direct_drag_confirm(&d,PLZ_DROP_TO_HOME,p,PLZ_DS,&v,l,rows,n)==PLZ_OK);
 assert(plz_library_view_virtual_favourite(&v,PLZ_VAPP_MUSIC)&&!plz_library_view_virtual_folder_id(&v,PLZ_VAPP_MUSIC));
 assert(plz_library_view_select(&v,l,PLZ_VIEW_HOME,0));rebuild(p,&v,l,rows,&n);assert(virtual_slot(&v,rows,n,PLZ_VAPP_MUSIC)!=SIZE_MAX);
 assert(plz_direct_drag_undo(&d,p,PLZ_DS,&v,l,rows,n)==PLZ_OK&&plz_library_view_virtual_folder_id(&v,PLZ_VAPP_MUSIC)==folder);
 assert(plz_library_view_virtual_action(&v,l,PLZ_VAPP_MUSIC,PLZ_VIRTUAL_MOVE,0)==PLZ_OK);rebuild(p,&v,l,rows,&n);music=virtual_slot(&v,rows,n,PLZ_VAPP_MUSIC);fs=folder_slot(&v,l,rows,n,folder);
 pickup(&d,&v,l,rows,n,music,PLZ_DRAG_CONTROLLER,17000);drop(&d,&v,l,rows,n,fs,PLZ_DRAG_CONTROLLER,17500);assert(plz_direct_drag_confirm(&d,PLZ_DROP_IN_FOLDER,p,PLZ_DS,&v,l,rows,n)==PLZ_OK);
 assert(plz_library_view_virtual_action(&v,l,PLZ_VAPP_MUSIC,PLZ_VIRTUAL_UNPIN,0)==PLZ_OK);assert(plz_direct_drag_undo(&d,p,PLZ_DS,&v,l,rows,n)==PLZ_INVALID);
 assert(plz_entry_find(l,a)->folder==0&&plz_entry_find(l,g)->folder==folder&&plz_entry_find(l,g)->on_home);
 plz_home_placement_free(p);plz_library_free(l);
 puts("PASS direct tap-release, early swipe, hold-controller/page, pointer edge dwell, cancel no changes, empty cross-page move, folder swap, game folder drop and Undo, stale identity rejection, custom folder direct Home drop/cancel/Undo for HB and pinned game, generated/hidden rejected; typed built-in controller/touch, favourite, exact manual slot, cancel/undo and stale rejection");
}
