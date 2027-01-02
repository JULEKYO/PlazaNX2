/* Host-only recording callbacks; real application/session/raster executes. */
#define _POSIX_C_SOURCE 200809L
#include "switch.h"
#include "kaihen.h"
#include "session.h"
#include "file_browser.h"
#include "organization_view.h"
#include <pthread.h>
#include "pc_runtime.h"
#include "pc_runtime_view.h"
#include "steam_library_view.h"
#include "time_capsule_view.h"
#include "store_view.h"
#include "controller_status_view.h"
#include "local_update_view.h"
#include <stdatomic.h>
#include "plugins_switch2.h"
#include <time.h>
#include <errno.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
static NWindow win;
static struct timespec startup_window_tick;
static atomic_bool startup_presented;
static pthread_t artwork_render_thread;
static atomic_uint artwork_audits;
static unsigned artwork_decoded_frames,artwork_corrupt_frames;
static unsigned v2_step,v2_spotify_frames,v2_discord_frames;static bool v2_spotify_selected,v2_discord_selected,v2_catalog;static u64 v2_spotify_direction,v2_discord_direction;
bool __real_plz_icon_override_read_report(const char*,const PlzEntry*,unsigned char*,size_t,size_t*,PlzArtworkReport*);
bool __wrap_plz_icon_override_read_report(const char*r,const PlzEntry*e,unsigned char*d,size_t c,size_t*n,PlzArtworkReport*out){if(out){assert(!pthread_equal(pthread_self(),artwork_render_thread));atomic_fetch_add(&artwork_audits,1);}return __real_plz_icon_override_read_report(r,e,d,c,n,out);}

static int mode(const char*);
static bool group_route_mode(void){return mode("music_group_route");}
static unsigned group_step,group_pointer_step,group_pointer_last;static bool group_ready,group_picker_seen,group_playing,group_done;static unsigned group_current;static size_t group_count;static uint64_t group_pos0,group_pos1,group_generation;
static bool account_route_mode(void){return mode("account_steam_route")||mode("account_music_route");}
static unsigned account_ctrl_step,account_cycles,account_open_frames,account_pointer_phase,account_pointer_last;
static bool account_visible,account_ready,account_playing,account_done;static size_t account_selection;static unsigned account_focus;static uint64_t account_pcm_start,account_pcm_end;
static void account_observe(bool show,size_t selected,unsigned focus){
 if(show){if(!account_visible){account_selection=selected;account_focus=focus;}else assert(selected==account_selection&&focus==account_focus);account_open_frames++;}
 else if(account_visible){assert(selected==account_selection&&focus==account_focus);account_cycles++;}
 account_visible=show;
}
static bool home_options_mode(void){return mode("home_options_touch")||mode("home_options_mouse");}
static bool org_pointer_touch(void){return mode("org_pointer_touch")||mode("home_options_touch");}
static bool org_pointer_mouse(void){return mode("org_pointer_mouse")||mode("home_options_mouse");}
static bool org_pointer_mode(void){return org_pointer_touch()||org_pointer_mouse();}
static bool home_options_active,home_options_picked,home_options_canceled,home_options_armed;static int home_options_x,home_options_y;
static bool org_pointer_ready,org_pointer_page2,org_pointer_back_page,org_pointer_ab,org_pointer_bs,org_pointer_cancel,org_pointer_created,org_pointer_cancel_sent;static unsigned org_pointer_actions,org_pointer_names;static int org_pointer_x,org_pointer_y;
void __real_plz_org_paint_artwork(const PlzOrganization*,const PlzLibrary*,const PlzPaint*,PlzStyle,const PlzCustomColors*,const PlzArtworkReport*,const char*,bool);
void __wrap_plz_org_paint_artwork(const PlzOrganization*o,const PlzLibrary*l,const PlzPaint*p,PlzStyle s,const PlzCustomColors*c,const PlzArtworkReport*r,const char*cache,bool reload){
 if(org_pointer_mode()){
  if(o->stage==PLZ_ORG_ACTIONS){org_pointer_actions++;if(o->selected>=8)org_pointer_page2=true;if(org_pointer_page2&&o->selected==0)org_pointer_back_page=true;}
  if(o->stage==PLZ_ORG_NAME){org_pointer_names++;if(!strcmp(o->name,"AB"))org_pointer_ab=true;if(org_pointer_ab&&!strcmp(o->name,"A"))org_pointer_bs=true;}
 }
 if(o->stage==PLZ_ORG_INFO&&reload&&r&&r->filename[0]){if(r->state==PLZ_ARTWORK_DECODED)artwork_decoded_frames++;if(r->state==PLZ_ARTWORK_CORRUPT)artwork_corrupt_frames++;}
 __real_plz_org_paint_artwork(o,l,p,s,c,r,cache,reload);
}

#ifdef PLZ_PROGRESS_TRACE
#include "menu_view.h"
#include "rom_view.h"
#include "local_player_view.h"
#include "file_browser_view.h"
#include "diagnostics_view.h"
#include "search_view.h"
#include "update_view.h"
#include "plaza_catalog.h"
static unsigned store_compat_phase,store_compat_seen,store_touch_sent,store_mouse_sent;
static unsigned store_app_frames,store_hpak_frames,store_search_frames,store_category_frames,store_detail_frames,store_independent_detail_frames,store_page_frames,studio_frames,studio_grid_frames;static unsigned studio_palette_frames,studio_dark_preview,studio_touch_stage,studio_touch_frame,studio_touch_w,studio_touch_h;static bool store_ready;
static bool steam_selected,steam_seen;static u64 steam_direction;static unsigned steam_virtual_return_frames;
static bool pc_selected,pc_seen;static u64 pc_direction;static unsigned pc_return_frames;
static unsigned addon_app_frames,addon_inbox_frames,addon_return_frames;static bool addon_selected,addon_ready;static u64 addon_direction;
static bool store_selected,studio_selected,studio_toolbar_selected,studio_toolbar_active;static u64 store_direction,studio_direction;
typedef struct {const PlzPaint*next;bool count_zero,count_one,empty,verified,title;} StorePaintTrace;
static void store_trace_rect(void*ctx,PlzRect r,int radius,uint32_t color){StorePaintTrace*t=ctx;t->next->rect(t->next->ctx,r,radius,color);}
static void store_trace_text(void*ctx,PlzRect r,int size,uint32_t color,PlzTextAlign align,const char*label){
 StorePaintTrace*t=ctx;
 if(strstr(label,"0 results"))t->count_zero=true;
 if(strstr(label,"1 result"))t->count_one=true;
 if(!strcmp(label,"No matching projects"))t->empty=true;
 if(!strcmp(label,"No hardware-verified entries"))t->verified=true;
 if(!strcmp(label,"Synthetic metadata"))t->title=true;
 t->next->text(t->next->ctx,r,size,color,align,label);
}
static void store_trace_image(void*ctx,PlzRect r,int radius,const uint8_t*rgba,unsigned w,unsigned h){StorePaintTrace*t=ctx;if(t->next->image)t->next->image(t->next->ctx,r,radius,rgba,w,h);}
void __real_plz_store_view_paint(const PlzStoreView*,const PlzPaint*,PlzStyle,const PlzCustomColors*);
void __wrap_plz_store_view_paint(const PlzStoreView*v,const PlzPaint*p,PlzStyle st,const PlzCustomColors*c){if(v->catalog_only){assert(!v->confirm&&!v->preview&&!v->handoff[0]);assert(v->tab==PLZ_STORE_INDEPENDENT||v->tab==PLZ_STORE_CATALOG);store_app_frames++;if(store_compat_phase&&v->tab==PLZ_STORE_CATALOG){
 if(v->compat==PLZ_COMPAT_SWITCH1_LISTED){assert(v->count==0);store_compat_seen|=1u;}
 if(v->compat==PLZ_COMPAT_SWITCH2_LISTED){assert(v->count==0);store_compat_seen|=2u;}
 if(v->compat==PLZ_COMPAT_SWITCH2_VERIFIED){assert(v->count==0);store_compat_seen|=4u;}
 if(v->compat==PLZ_COMPAT_SWITCH2_UNKNOWN){assert(v->count==1);store_compat_seen|=8u;}
 if(v->compat==PLZ_COMPAT_ALL&&store_compat_phase>=4){assert(v->count==1);store_compat_seen|=16u;}
 }store_ready=!v->busy&&v->snapshot;if(v->tab==PLZ_STORE_CATALOG&&v->count==1)store_hpak_frames++;if(v->keyboard)store_search_frames++;if(v->catalog_detail){store_detail_frames++;if(v->tab==PLZ_STORE_INDEPENDENT)store_independent_detail_frames++;}if(v->tab==PLZ_STORE_INDEPENDENT&&v->selected>=6)store_page_frames++;if(v->category)store_category_frames++;}if(v->addons_only){assert(!v->handoff[0]&&v->tab!=PLZ_STORE_CATALOG&&v->tab!=PLZ_STORE_INDEPENDENT);addon_app_frames++;addon_ready=!v->busy&&v->snapshot;if(v->tab==PLZ_STORE_INBOX)addon_inbox_frames++;}
 if(store_compat_phase&&v->catalog_only&&v->tab==PLZ_STORE_CATALOG&&!v->catalog_detail&&!v->keyboard&&!v->busy){
  StorePaintTrace trace={.next=p};PlzPaint paint={store_trace_rect,store_trace_text,&trace,store_trace_image};
  __real_plz_store_view_paint(v,&paint,st,c);
  if(v->count==0){assert(trace.count_zero&&!trace.title);if(v->compat==PLZ_COMPAT_SWITCH2_VERIFIED)assert(trace.verified);else assert(trace.empty);}
  else assert(v->count==1&&trace.count_one&&trace.title&&!trace.empty&&!trace.verified);
 }else __real_plz_store_view_paint(v,p,st,c);
}
static int mode(const char*);
#include "background_worker.h"
static bool wallpaper_mode(void){return mode("wall_apply")||mode("wall_cancel")||mode("wall_touch")||mode("wall_mouse")||mode("wall_resume");}
static PlzBackgroundWorker *wall_preview_worker,*wall_applied_worker;
static unsigned wall_preview_frames,wall_applied_frames,wall_invalid_frames,wall_step,wall_frame;
bool __real_plz_background_worker_inbox(PlzBackgroundWorker*,PlzStyle,bool,unsigned,bool,unsigned,unsigned,bool);
bool __wrap_plz_background_worker_inbox(PlzBackgroundWorker*w,PlzStyle st,bool custom,unsigned slot,bool strict,unsigned x,unsigned y,bool force){
 if(wallpaper_mode()){assert(slot==1||slot==2);if(strict)wall_preview_worker=w;else {assert(slot==1);wall_applied_worker=w;}}
 return __real_plz_background_worker_inbox(w,st,custom,slot,strict,x,y,force);
}
PlzBackground __real_plz_background_worker_get(PlzBackgroundWorker*);
PlzBackground __wrap_plz_background_worker_get(PlzBackgroundWorker*w){
 PlzBackground b=__real_plz_background_worker_get(w);
 if(wallpaper_mode()&&w){PlzBackgroundWorkerStatus s=plz_background_worker_status(w);
  if(w==wall_preview_worker){if(s.state==PLZ_BG_WORKER_READY&&s.source==PLZ_BG_SOURCE_EXPLICIT&&b.rgba){assert(b.rgba[0]==12&&b.rgba[1]==99);wall_preview_frames++;}if(s.state==PLZ_BG_WORKER_INVALID&&!b.rgba)wall_invalid_frames++;}
  if(w==wall_applied_worker&&s.state==PLZ_BG_WORKER_READY&&s.source==PLZ_BG_SOURCE_EXPLICIT&&b.rgba){assert(b.rgba[0]==12&&b.rgba[1]==99);wall_applied_frames++;}
 }
 return b;
}
static void wall_assert(void){
 if(mode("wall_resume"))assert(wall_applied_frames&&!wall_preview_frames);
 else{assert(studio_frames&&studio_palette_frames&&wall_preview_frames);if(mode("wall_cancel"))assert(!wall_applied_frames);else assert(wall_applied_frames);if(mode("wall_apply"))assert(wall_invalid_frames);}
 puts("WALLPAPER_INBOX verified");
}
static bool preset_mode(void){return mode("studio_preset_controller")||mode("studio_preset_touch")||mode("studio_preset_mouse")||mode("studio_preset_cancel");}
static unsigned preset_preview_frames,preset_step,preset_frame;
void __real_plz_settings_style_preview(const PlzPaint*,PlzRect,PlzStyle,const PlzCustomColors*,const PlzLayoutSpec*,const PlzVisualEntry*,size_t);
void __wrap_plz_settings_style_preview(const PlzPaint*p,PlzRect r,PlzStyle st,const PlzCustomColors*c,const PlzLayoutSpec*l,const PlzVisualEntry*e,size_t n){if(r.x==642&&r.w==550){studio_frames++;if(l&&plz_layout_is_original_grid(l))studio_grid_frames++;}if(r.x==180&&r.w==300){studio_palette_frames++;if(preset_step>=4&&plz_theme_color(st,c,PLZ_BG)==0x123456)preset_preview_frames++;if(plz_theme_color(st,c,PLZ_BG)==0x242528)studio_dark_preview++;}__real_plz_settings_style_preview(p,r,st,c,l,e,n);}

static int mode(const char*);
#include "appearance.h"
static bool rgb_touch_mode(void){return mode("rgb_touch_save")||mode("rgb_touch_cancel");}
static bool rgb_mouse_mode(void){return mode("rgb_mouse_save")||mode("rgb_mouse_cancel");}
static bool rgb_mode(void){return rgb_touch_mode()||rgb_mouse_mode();}
static bool rgb_save_mode(void){return mode("rgb_touch_save")||mode("rgb_mouse_save");}
static unsigned rgb_frames,rgb_exact_frames,rgb_reset_frames,rgb_home_frames;static bool rgb_exit_requested,rgb_toolbar_ready;static int rgb_toolbar_x,rgb_toolbar_y;
void __real_plz_color_editor_paint(const PlzAppearance*,const PlzColorEditor*,const PlzPaint*);
void __wrap_plz_color_editor_paint(const PlzAppearance*a,const PlzColorEditor*e,const PlzPaint*p){if(rgb_mode()){rgb_frames++;const PlzCustomColors*c=&a->palettes[a->style];if(plz_theme_color(a->style,c,PLZ_BG)==0x80ff00)rgb_exact_frames++;if(rgb_exact_frames&&!(c->mask&(1u<<PLZ_BG)))rgb_reset_frames++;}__real_plz_color_editor_paint(a,e,p);}
#include "direct_drag.h"
static unsigned touch_pressed_frames,touch_released_frames,mouse_page_frames;
static bool workspace_rename_test(void){return mode("vapp_rename_controller")||mode("vapp_rename_touch")||mode("vapp_rename_mouse");}
static bool workspace_touch(void){return mode("vapp_workspace_touch")||mode("vapp_rename_touch");}
static bool workspace_mouse(void){return mode("vapp_workspace_mouse")||mode("vapp_rename_mouse");}
static bool workspace_test(void){return workspace_rename_test()||mode("vapp_workspace_controller")||workspace_touch()||workspace_mouse();}
static bool workspace_pointer(void){return workspace_touch()||workspace_mouse();}
static bool monitor_pointer_mode(void){return mode("monitor_report_touch")||mode("monitor_report_mouse");}
static bool touch_test_mode(void){return mode("monitor_report_touch")||mode("touch")||mode("touch_search_controls")||mode("touch_search")||mode("touch_music")||mode("touch_music_import")||mode("touch_folder")||mode("touch_library")||mode("touch_cancel")||mode("touch_swipe")||mode("touch_hold")||mode("touch_compete");}
void __real_plz_pointer_feedback_paint(const PlzPaint*,const PlzMenuLayout*,size_t,int,int,bool,uint32_t);
void __wrap_plz_pointer_feedback_paint(const PlzPaint*p,const PlzMenuLayout*l,size_t slot,int x,int y,bool down,uint32_t c){if(down)touch_pressed_frames++;else touch_released_frames++;__real_plz_pointer_feedback_paint(p,l,slot,x,y,down,c);}
static unsigned drag_lift_frames,typed_drag_phase,typed_drag_held,typed_drag_confirm;
static bool typed_drag_mode(void){return mode("vapp_drag_in")||mode("vapp_drag_savefail")||mode("vapp_drag_cancel")||mode("vapp_drag_undo")||mode("vapp_drag_touch")||mode("vapp_drag_mouse")||mode("vapp_drag_out");}
static bool search_open_mode(void){return mode("touch_search")||mode("mouse_search");}
static bool search_controls_mode(void){return mode("touch_search_controls")||mode("mouse_search_controls");}
static bool mouse_search_mode(void){return mode("mouse_search")||mode("mouse_search_controls");}
static unsigned search_next_frames,search_prev_frames,search_back_frames;
static int typed_music_x,typed_music_y,typed_folder_x,typed_folder_y,typed_touch_w=1920,typed_touch_h=1080,library_touch_x,library_touch_y,search_toolbar_x,search_toolbar_y,search_result_y;
static bool monitor_toolbar_ready;static int monitor_toolbar_x,monitor_toolbar_y;
static bool typed_music_ready,typed_folder_ready,library_touch_ready,search_toolbar_ready,search_touch_ready,search_touch_selected,search_touch_accept;
/* Touch-only All library route observes real rendered Music identity and page
 * arrows. A growing registry can place it outside the first viewport. */
static bool library_all_visible,library_page_pending;
static unsigned library_all_frames,library_arrow_taps,library_page_changes,library_music_taps,library_last_tap;
static size_t library_start,library_prior_start,library_distance,library_prior_distance;
static int library_page_x,library_page_y;

void __real_plz_direct_drag_paint(PlzDirectDrag*,const PlzMenuLayout*,const PlzVisualEntry*,size_t,const PlzPaint*,PlzStyle,const PlzCustomColors*,uint64_t,unsigned,bool);
void __wrap_plz_direct_drag_paint(PlzDirectDrag*d,const PlzMenuLayout*l,const PlzVisualEntry*e,size_t n,const PlzPaint*p,PlzStyle st,const PlzCustomColors*c,uint64_t now,unsigned duration,bool reduced){
 __real_plz_direct_drag_paint(d,l,e,n,p,st,c,now,duration,reduced);
 if(typed_drag_mode()&&d->picked.virtual_id==PLZ_VAPP_MUSIC){if(d->stage==PLZ_DRAG_HELD){assert(d->motion.ready&&d->from<n&&e[d->from].name&&!strcmp(e[d->from].name,"Plaza Music"));typed_drag_held++;}if(d->stage==PLZ_DRAG_CONFIRM){assert(mode("vapp_drag_out")?d->scope_folder!=0:d->can_folder_drop);typed_drag_confirm++;}}
 if(d->stage==PLZ_DRAG_HELD&&(mode("direct_hold")||mode("direct_cancel")||mode("direct_undo")||mode("folder_out")||mode("folder_out_cancel")||mode("folder_out_undo"))){assert(d->motion.ready&&d->from<n&&e[d->from].name);drag_lift_frames++;}
}

static bool search_exact_selected;static u64 search_exact_direction;
/* Native search records the real result identity and focus transitions. The
   count of unrelated typed virtual app rows can change the number of presses. */
static bool search_route_ready,search_nav_pending;
static unsigned search_nav_moves,search_nav_verified,search_wait_frames,search_accept_frame;
static size_t search_target_distance,search_distance_before;

void __real_plz_search_panel_paint(const PlzSearchPanel*,const PlzLibraryView*,const PlzLibrary*,const PlzPaint*,PlzStyle,const PlzCustomColors*);
void __wrap_plz_search_panel_paint(const PlzSearchPanel*q,const PlzLibraryView*v,const PlzLibrary*l,const PlzPaint*p,PlzStyle st,const PlzCustomColors*c){
 search_exact_selected=false;search_exact_direction=0;search_route_ready=false;if(search_controls_mode()){if(v->selected>=PLZ_SEARCH_PAGE_ROWS)search_next_frames++;else if(search_next_frames)search_prev_frames++;}
 if(search_open_mode()&&!strcmp(q->text,"TEST")){size_t start=v->selected/PLZ_SEARCH_PAGE_ROWS*PLZ_SEARCH_PAGE_ROWS;for(size_t i=start;i<v->count&&i<start+PLZ_SEARCH_PAGE_ROWS;i++){const PlzEntry*e=plz_library_view_entry(v,l,i);if(e&&!strcmp(e->path,"sdmc:/switch/test.nro")){search_result_y=201+(int)(i-start)*58;search_touch_ready=true;if(q->focus==PLZ_SEARCH_FOCUS_RESULTS&&v->selected==i)search_touch_selected=true;break;}}}
 if(q->focus==PLZ_SEARCH_FOCUS_RESULTS)for(size_t i=0;i<v->count;i++){
  const PlzEntry*e=plz_library_view_entry(v,l,i);const PlzVirtualApp*a=plz_library_view_virtual(v,i);
  bool target=mode("vapp_search_steam")?a&&a->id==PLZ_VAPP_STEAM_LIBRARY:mode("vapp_search_pc")?a&&a->id==PLZ_VAPP_PC_CENTER:mode("vapp_search_addons")?a&&a->id==PLZ_VAPP_ADDONS:mode("vapp_search_updates")?a&&a->id==PLZ_VAPP_UPDATES:mode("vapp_search_controller")?a&&a->id==PLZ_VAPP_CONTROLLER:mode("vapp_search_store")?a&&a->id==PLZ_VAPP_STORE:mode("vapp_search_studio")?a&&a->id==PLZ_VAPP_THEMES:mode("vapp_search_monitor")?a&&a->id==PLZ_VAPP_MONITOR:(mode("vapp_search_files")||workspace_test())?a&&a->id==PLZ_VAPP_FILES:e&&!strcmp(e->path,"sdmc:/switch/test.nro");
  if(target){search_exact_selected=v->selected==i;search_exact_direction=i<v->selected?HidNpadButton_Up:i>v->selected?HidNpadButton_Down:0;
   if(mode("search")&&!strcmp(q->text,"T")){
    search_route_ready=true;search_target_distance=i<v->selected?v->selected-i:i-v->selected;
    if(search_nav_pending){assert(search_target_distance+1==search_distance_before);search_nav_pending=false;search_nav_verified++;}
   }
   break;}
 }
 __real_plz_search_panel_paint(q,v,l,p,st,c);
}

/* Selected-NRO scenario follows actual asynchronous browser readiness and
   the actual rendered discovery-action state, never fixed scan timing. */
static bool selected_browser_row,selected_browser_info,selected_browser_action;
static bool selected_browser_requested,selected_browser_busy,selected_browser_done;
static u64 selected_browser_direction;
static unsigned selected_browser_step;
static atomic_uint selected_browser_delayed_workers;
static bool selected_browser_delay_verified(void){
#if defined(PLZ_ASYNC_SCAN_HOST_TEST) && defined(PLZ_BROWSER_ASYNC_HOST_TEST)
 return atomic_load(&selected_browser_delayed_workers)>=2;
#else
 return true; /* Ordinary launcher host recording uses synchronous scan ticks. */
#endif
}

void __real_plz_file_browser_paint(const PlzFileBrowser*,const PlzPaint*,PlzStyle,const PlzCustomColors*);
void __wrap_plz_file_browser_paint(const PlzFileBrowser*b,const PlzPaint*p,PlzStyle st,const PlzCustomColors*c){
 if(mode("browser_selected")){
  selected_browser_row=selected_browser_info=selected_browser_action=false;selected_browser_direction=0;
  char path[PLZ_PATH_CAP];
  if(plz_file_browser_info_path(b,path,sizeof path)&&!strcmp(path,"sdmc:/AExternal/Manual.nro")){
   selected_browser_info=true;selected_browser_action=plz_file_browser_discovery_action(b);
   if(selected_browser_requested){
    const char*status=plz_file_browser_discovery_status(b);
    if(!selected_browser_action&&!strcmp(status,"Checking selected NRO on scan worker..."))selected_browser_busy=true;
    if(selected_browser_busy&&selected_browser_action&&!strncmp(status,"Library entry: Accepted",23))selected_browser_done=true;
   }
  }else if(!plz_file_browser_info(b)&&plz_file_browser_state(b)==PLZ_BROWSER_READY){
   const char*dir=plz_file_browser_path(b);
   const char*name=!strcmp(dir,"sdmc:/")?"AExternal":!strcmp(dir,"sdmc:/AExternal")?"Manual.nro":NULL;
   const PlzBrowserKind expected=!strcmp(dir,"sdmc:/")?PLZ_BROWSER_FOLDER:PLZ_BROWSER_FILE;
   if(name)for(size_t i=0;i<plz_file_browser_count(b);i++){
    const PlzBrowserRow*r=plz_file_browser_row(b,i);
    if(r&&r->kind==expected&&!strcmp(r->name,name)){
     size_t selected=plz_file_browser_selected(b);selected_browser_row=true;
     selected_browser_direction=i<selected?HidNpadButton_Up:i>selected?HidNpadButton_Down:0;break;
    }
   }
  }
 }
 __real_plz_file_browser_paint(b,p,st,c);
}
static unsigned file_app_frames,file_info_frames,monitor_app_frames,monitor_pages,monitor_history_frames,monitor_report_frames,monitor_startup_frames;
static unsigned file_search_frames,file_query_frames,file_filtered_frames,file_sorted_frames,file_root_frames;
/* Drive real File Manager paint state; no synthetic view mutation. */
static bool ws_sd,ws_plaza,ws_inner,ws_confirm,ws_edit,ws_exists,ws_has_a,ws_success,ws_valid,ws_renaming,ws_rename_available,ws_rename_success,ws_has_c,ws_selected_c,ws_selected_a;static u64 ws_a_direction;
static size_t ws_key;
static char ws_draft[PLZ_BROWSER_QUERY_CAP];
static unsigned ws_step,ws_last;
static unsigned loops,loads,system_launches;
static bool ws_done;
enum {WS_NONE,WS_OPEN,WS_CANCEL,WS_CONFIRM,WS_TYPE_A,WS_REVIEW,WS_TYPE_DOT,WS_RENAME,WS_TYPE_B,WS_TYPE_C,WS_SELECT_A};
static int workspace_rename_action(void){
 int action=WS_NONE;
 switch(ws_step){
 case 0:if(ws_sd)action=WS_OPEN;break;
 case 1:if(ws_plaza&&ws_exists)action=WS_OPEN;break;
 case 2:if(ws_inner&&ws_has_a&&ws_rename_available){if(!ws_selected_a)return WS_SELECT_A;action=WS_RENAME;}break;
 case 3:if(ws_renaming&&!ws_draft[0])action=WS_TYPE_A;break;
 case 4:if(ws_renaming&&!strcmp(ws_draft,"A")){assert(!ws_valid);action=WS_REVIEW;}break;
 case 5:if(ws_renaming&&!ws_confirm&&!strcmp(ws_draft,"A")){assert(!ws_valid);action=WS_CANCEL;}break;
 case 6:if(ws_inner&&!ws_edit&&ws_rename_available)action=WS_RENAME;break;
 case 7:if(ws_renaming&&!ws_draft[0])action=WS_TYPE_B;break;
 case 8:if(ws_renaming&&!strcmp(ws_draft,"B")){assert(!ws_valid);action=WS_REVIEW;}break;
 case 9:if(ws_renaming&&!ws_confirm&&!strcmp(ws_draft,"B")){assert(!ws_valid);action=WS_CANCEL;}break;
 case 10:if(ws_inner&&!ws_edit&&ws_rename_available)action=WS_RENAME;break;
 case 11:if(ws_renaming&&!ws_draft[0])action=WS_TYPE_C;break;
 case 12:if(ws_renaming&&!strcmp(ws_draft,"C")){assert(ws_valid);action=WS_REVIEW;}break;
 case 13:if(ws_confirm)action=WS_CANCEL;break;
 case 14:if(ws_inner&&!ws_edit&&ws_rename_available){assert(access("sdmc:/switch/Plaza-NX2/workspace/A/note.txt",F_OK)==0&&access("sdmc:/switch/Plaza-NX2/workspace/C",F_OK)!=0);action=WS_RENAME;}break;
 case 15:if(ws_renaming&&!ws_draft[0])action=WS_TYPE_C;break;
 case 16:if(ws_renaming&&!strcmp(ws_draft,"C")){assert(ws_valid);action=WS_REVIEW;}break;
 case 17:if(ws_confirm)action=WS_CONFIRM;break;
 case 18:if(ws_inner&&!ws_edit&&ws_has_c&&ws_selected_c&&ws_rename_success&&!ws_has_a){assert(!loads&&!system_launches);puts("FILE_RENAME confirmed, same/existing rejected, cancel preserved, renamed folder selected");ws_done=true;}break;
 default:assert(0);
 }
 if(action!=WS_NONE)ws_step++;
 return action;
}
static int workspace_action(void){
 if(!file_app_frames||ws_done)return WS_NONE;
 if(workspace_rename_test())return workspace_rename_action();
 int action=WS_NONE;
 switch(ws_step){
 case 0:if(ws_sd)action=WS_OPEN;break;
 case 1:if(ws_plaza&&!ws_exists&&!ws_confirm)action=WS_OPEN;break;
 case 2:if(ws_confirm)action=WS_CANCEL;break;
 case 3:if(ws_plaza&&!ws_edit){assert(access("sdmc:/switch/Plaza-NX2/workspace",F_OK)!=0);action=WS_OPEN;}break;
 case 4:if(ws_confirm)action=WS_CONFIRM;break;
 case 5:if(ws_plaza&&ws_success&&ws_exists)action=WS_OPEN;break;
 case 6:if(ws_inner&&!ws_edit)action=WS_OPEN;break;
 case 7:if(ws_edit&&!ws_confirm&&!ws_draft[0])action=WS_TYPE_A;break;
 case 8:if(ws_edit&&!ws_confirm&&!strcmp(ws_draft,"A"))action=WS_REVIEW;break;
 case 9:if(ws_confirm)action=WS_CANCEL;break;
 case 10:if(ws_inner&&!ws_edit){assert(access("sdmc:/switch/Plaza-NX2/workspace/A",F_OK)!=0);action=WS_OPEN;}break;
 case 11:if(ws_edit&&!ws_confirm&&!ws_draft[0])action=WS_TYPE_A;break;
 case 12:if(ws_edit&&!ws_confirm&&!strcmp(ws_draft,"A"))action=WS_REVIEW;break;
 case 13:if(ws_confirm)action=WS_CONFIRM;break;
 case 14:if(ws_inner&&!ws_edit&&ws_has_a&&ws_success)action=WS_OPEN;break;
 case 15:if(ws_edit&&!ws_confirm&&!ws_draft[0])action=WS_TYPE_DOT;break;
 case 16:if(ws_edit&&!ws_confirm&&!strcmp(ws_draft,".")){assert(!ws_valid);action=WS_REVIEW;}break;
 case 17:if(ws_edit&&!ws_confirm&&!strcmp(ws_draft,".")){assert(!ws_valid);action=WS_CANCEL;}break;
 case 18:if(ws_inner&&!ws_edit&&ws_has_a&&ws_success){assert(!loads&&!system_launches);puts("FILE_WORKSPACE confirmed, cancel and invalid path preserved, nested folder visible and no launch");ws_done=true;}break;
 default:assert(0);
 }
 if(action!=WS_NONE)ws_step++;
 return action;
}
static bool workspace_point(int*x,int*y){
 if(loops<ws_last+4)return false;
 int action=workspace_action(),lx=0,ly=0;
 switch(action){case WS_OPEN:lx=450;ly=115;break;case WS_CANCEL:lx=100;ly=630;break;case WS_REVIEW:case WS_CONFIRM:lx=1010;ly=630;break;case WS_TYPE_A:lx=95;ly=220;break;case WS_TYPE_DOT:lx=715;ly=490;break;case WS_RENAME:lx=1100;ly=682;break;case WS_SELECT_A:lx=150;ly=178;break;case WS_TYPE_B:lx=240;ly=220;break;case WS_TYPE_C:lx=390;ly=220;break;default:return false;}
 ws_last=loops;*x=lx*typed_touch_w/1280;*y=ly*typed_touch_h/720;return true;
}
static bool file_fixture_selected;static u64 file_fixture_direction;
static bool file_selected,monitor_selected,controller_selected,updates_selected;static u64 file_direction,monitor_direction,controller_direction,updates_direction;static unsigned controller_roster_frames,controller_return_frames,update_app_frames,update_results,update_return_frames,update_legacy_frames;
void __real_plz_local_update_paint(const PlzLocalUpdateView*,const PlzPaint*,PlzStyle,const PlzCustomColors*);
void __wrap_plz_local_update_paint(const PlzLocalUpdateView*v,const PlzPaint*p,PlzStyle st,const PlzCustomColors*c){if(v->read_only){assert(v->stage!=PLZ_LUV_REVIEW&&v->stage!=PLZ_LUV_STAGING&&v->phase==PLZ_LU_NONE);update_app_frames++;if(v->stage==PLZ_LUV_RESULT)update_results++;}__real_plz_local_update_paint(v,p,st,c);}
void __real_plz_update_paint(const PlzUpdateCenter*,const PlzPaint*,PlzStyle,const PlzCustomColors*);
void __wrap_plz_update_paint(const PlzUpdateCenter*v,const PlzPaint*p,PlzStyle st,const PlzCustomColors*c){update_legacy_frames++;__real_plz_update_paint(v,p,st,c);}
void __real_plz_file_browser_paint_mode(const PlzFileBrowser*,const PlzPaint*,PlzStyle,const PlzCustomColors*,bool);
void __wrap_plz_file_browser_paint_mode(const PlzFileBrowser*b,const PlzPaint*p,PlzStyle st,const PlzCustomColors*c,bool ro){if(ro){file_app_frames++;if(workspace_test()){
 bool ready=plz_file_browser_state(b)==PLZ_BROWSER_READY;
 const char*path=plz_file_browser_path(b);ws_sd=ready&&!strcmp(path,"sdmc:/");ws_plaza=ready&&!strcmp(path,"sdmc:/switch/Plaza-NX2");ws_inner=ready&&!strcmp(path,"sdmc:/switch/Plaza-NX2/workspace");ws_edit=plz_file_browser_creating(b);ws_key=plz_file_browser_search_key(b);ws_valid=plz_file_browser_create_name_valid(b);ws_confirm=plz_file_browser_create_confirming(b);ws_exists=plz_file_browser_workspace_exists(b);ws_success=!strcmp(plz_file_browser_notice(b),"Workspace folder created");ws_renaming=plz_file_browser_renaming(b);ws_rename_available=plz_file_browser_rename_available(b);ws_rename_success=!strcmp(plz_file_browser_notice(b),"Workspace folder renamed");snprintf(ws_draft,sizeof ws_draft,"%s",plz_file_browser_search_draft(b));ws_has_a=ws_has_c=ws_selected_c=ws_selected_a=false;ws_a_direction=0;
 if(ws_inner)for(size_t i=0;i<plz_file_browser_count(b);i++){const PlzBrowserRow*r=plz_file_browser_row(b,i);if(r&&r->kind==PLZ_BROWSER_FOLDER){if(!strcmp(r->name,"A")){ws_has_a=true;size_t selected=plz_file_browser_selected(b);ws_selected_a=i==selected;ws_a_direction=i<selected?HidNpadButton_Up:i>selected?HidNpadButton_Down:0;}if(!strcmp(r->name,"C")){ws_has_c=true;ws_selected_c=i==plz_file_browser_selected(b);}}}
 }if(mode("vapp_search_files")){if(plz_file_browser_search_active(b))file_search_frames++;if(!strcmp(plz_file_browser_query(b),"A"))file_query_frames++;if(plz_file_browser_filter(b)==PLZ_BROWSER_FILTER_FILES){file_filtered_frames++;for(size_t i=0;i<plz_file_browser_count(b);i++)assert(plz_file_browser_row(b,i)->kind==PLZ_BROWSER_FILE);}if(plz_file_browser_sort(b)==PLZ_BROWSER_SORT_NAME_DESC)file_sorted_frames++;if(file_filtered_frames&&!strcmp(plz_file_browser_path(b),"sdmc:/")&&!plz_file_browser_query(b)[0])file_root_frames++;}const PlzBrowserRow*info=plz_file_browser_info(b);if(info&&!strcmp(info->name,"safe-readonly.txt"))file_info_frames++;file_fixture_selected=false;file_fixture_direction=0;for(size_t i=0;i<plz_file_browser_count(b);i++){const PlzBrowserRow*r=plz_file_browser_row(b,i);if(r&&!strcmp(r->name,"safe-readonly.txt")){size_t selected=plz_file_browser_selected(b);file_fixture_selected=i==selected;file_fixture_direction=i<selected?HidNpadButton_Up:i>selected?HidNpadButton_Down:0;break;}}}__real_plz_file_browser_paint_mode(b,p,st,c,ro);}
void __real_plz_diagnostics_view_paint(const PlzDiagnosticsView*,const PlzDiagnostics*,const PlzPaint*,PlzStyle,const PlzCustomColors*);
void __wrap_plz_diagnostics_view_paint(const PlzDiagnosticsView*v,const PlzDiagnostics*d,const PlzPaint*p,PlzStyle st,const PlzCustomColors*c){if(v->monitor){assert(v->page!=5);if(v->export_attempted){assert(v->export_status==PLZ_DIAG_EXPORT_OK);monitor_report_frames++;}monitor_app_frames++;monitor_pages|=1u<<v->page;if(v->page==9){PlzDiagValue present=plz_diagnostics_get(d,PLZ_DIAG_STARTUP_FIRST_PRESENT_US),input=plz_diagnostics_get(d,PLZ_DIAG_STARTUP_INPUT_CYCLE_US),action=plz_diagnostics_get(d,PLZ_DIAG_STARTUP_HOME_ACTION_US);assert(present.known&&input.known&&input.value<=present.value&&action.known&&action.value>=present.value);monitor_startup_frames++;}if(v->page==6){const PlzDiagFrameHistory*h=&d->hardware.history;assert(d->hardware.captured&&h->samples&&h->samples<=PLZ_DIAG_HISTORY_WINDOW);uint64_t total=0;uint32_t peak=0;for(unsigned i=0;i<h->samples;i++){assert(h->interval_us[i]);total+=h->interval_us[i];if(h->interval_us[i]>peak)peak=h->interval_us[i];}assert(total==h->total_us&&peak==h->peak_us);monitor_history_frames++;}}__real_plz_diagnostics_view_paint(v,d,p,st,c);}
static unsigned virtual_music_frames,virtual_history_frames,virtual_ui_step;
static unsigned music_search_keyboard_frames,music_search_query_frames,music_search_closed_frames,music_sort_modes;
static unsigned import_touch_step,import_touch_last,import_review_frames,import_result_frames,import_play_frames;
static atomic_uint import_expected_pcm;static atomic_bool import_pcm_verified;
static bool import_device_ready,import_files_ready,import_review_ready,import_result_ready,import_closed_ready,import_row_focus;
static unsigned museum_article_frames,museum_gallery_frames,museum_zoom_frames,museum_video_frames;
static unsigned museum_timeline_frames,museum_timeline_citation_frames,museum_timeline_max,museum_timeline_media_frames,museum_timeline_return_frames;
static unsigned museum_room_focus_frames,museum_repeat_max,museum_pan_frames,museum_missing_frames,museum_pointer_frames;
static bool music_selected,history_selected;static u64 music_direction,history_direction;
void __real_plz_local_view_paint_art(const PlzLocalView*,const PlzLocalDeviceSnapshot*,unsigned,const PlzPaint*,PlzStyle,const PlzCustomColors*,const PlzAlbumThumb*,PlzAlbumState);
void __wrap_plz_local_view_paint_art(const PlzLocalView*v,const PlzLocalDeviceSnapshot*d,unsigned vol,const PlzPaint*p,PlzStyle st,const PlzCustomColors*c,const PlzAlbumThumb*t,PlzAlbumState a){virtual_music_frames++;if(group_route_mode()){group_ready=d->available&&!d->busy&&d->catalog_total==5;group_picker_seen=v->group_picker;group_current=v->browse.group;group_count=d->catalog.count;group_playing=d->active&&!d->paused&&!strcmp(d->current_relative,"Music/Alpha.flac");if(group_step>=3){assert(group_playing&&d->generation==group_generation);assert(d->position>=group_pos1);group_pos1=d->position;}else if(group_playing){group_generation=d->generation;group_pos0=d->position;}if(group_current!=PLZ_GROUP_NONE&&group_count){for(size_t i=0;i<d->count;i++){assert(!d->row_missing[i]&&!strcmp(d->row[i].artist,"Group A"));if(group_current==PLZ_GROUP_ALBUM)assert(!strcmp(d->row[i].album,"Shared"));}}}if(mode("account_music_route")){account_ready=d->available&&!d->busy&&d->catalog.count>0;account_playing=d->active&&!d->paused;if(v->official_help||account_cycles){assert(account_playing&&!strcmp(d->current_relative,"Music/Account demo.wav"));if(!account_open_frames)account_pcm_start=d->position;assert(d->position>=account_pcm_end);account_pcm_end=d->position;}account_observe(v->official_help,v->selected,v->control);}if(mode("touch_music")){if(v->keyboard)music_search_keyboard_frames++;if(!strcmp(v->browse.query,"A")){if(v->keyboard)music_search_query_frames++;else music_search_closed_frames++;}if(!v->keyboard)music_sort_modes|=1u<<v->browse.sort;}
 if(mode("touch_music_import")){
  import_device_ready=d->available&&!d->busy&&d->playlist_ready&&d->catalog_total>=2;
  import_files_ready=d->importing.stage==PLZ_IMPORT_FILES_READY&&d->importing.files.count==1;
  import_review_ready=d->importing.stage==PLZ_IMPORT_REVIEW&&d->importing.count==2;
  if(import_review_ready){assert(!strcmp(d->importing.row[0],"Music/Import second.wav")&&!strcmp(d->importing.row[1],"Music/Local test.wav"));import_review_frames++;}
  import_result_ready=d->importing.stage==PLZ_IMPORT_RESULT&&d->importing.result==PLZ_IMPORT_OK;
  if(import_result_ready)import_result_frames++;
  import_closed_ready=import_result_frames&&d->importing.stage==PLZ_IMPORT_CLOSED&&d->playlist_selected&&d->catalog.count==2&&!strcmp(d->row[0].title,"Import second");
  import_row_focus=import_closed_ready&&!v->controls&&!v->selected;
  if(import_closed_ready&&d->active&&!strcmp(d->current_relative,"Music/Import second.wav")){import_play_frames++;atomic_store(&import_expected_pcm,2222u*vol/100u);}
 }
 __real_plz_local_view_paint_art(v,d,vol,p,st,c,t,a);}
void __real_plz_history_view_paint(const PlzHistoryView*,const PlzPaint*,PlzStyle,const PlzCustomColors*);
void __wrap_plz_history_view_paint(const PlzHistoryView*v,const PlzPaint*p,PlzStyle st,const PlzCustomColors*c){virtual_history_frames++;if(mode("time_capsule_timeline")){if(v->timeline){museum_timeline_frames++;if(v->source_details)museum_timeline_citation_frames++;if(v->selected>museum_timeline_max)museum_timeline_max=(unsigned)v->selected;if(v->media.active)museum_timeline_media_frames++;}else if(museum_timeline_frames&&v->entrance)museum_timeline_return_frames++;}
 if(v->entrance&&v->entrance_focus>0)museum_room_focus_frames++;
 if(!v->entrance&&!v->media.active&&v->selected>museum_repeat_max)museum_repeat_max=(unsigned)v->selected;
 if(v->media.active){if(v->media.tab==PLZ_MM_ARTICLE)museum_article_frames++;
  else if(v->media.tab==PLZ_MM_GALLERY){
   if(mode("time_capsule_controller")&&v->media.slot){assert(v->media.image_state==PLZ_MM_MISSING&&!v->media.image);museum_missing_frames++;}
   else assert(v->media.image_state==PLZ_MM_ORIGINAL&&v->media.image);
   museum_gallery_frames++;if(v->media.zoom>1&&v->media.crop){museum_zoom_frames++;if(v->media.pan_x!=50&&v->media.pan_y!=50)museum_pan_frames++;}}
  else if(v->media.tab==PLZ_MM_VIDEO){assert(!v->media.image);museum_video_frames++;}}
 __real_plz_history_view_paint(v,p,st,c);}

static bool org_folder_selected,org_music_in_folder,org_music_in_favourites,org_music_root_first,org_root_restored,org_fav_dock,org_dock_active;
static u64 org_folder_direction;static unsigned org_folder_count_frames;static size_t org_folder_index;
static unsigned emu_home_frames,emu_grid_frames;
static unsigned rom_grid_frames,rom_list_frames,rom_grid_step;static unsigned rom_console_frames,rom_console_touch_sent,rom_console_mouse_step,rom_category_step,rom_category_touch_sent,rom_category_mouse_step;static unsigned rom_sort_step,rom_sort_touch_sent,rom_sort_mouse_step;static bool rom_sort_alpha;static size_t rom_sort_index;static char rom_sort_identity[PLZ_ROM_ID_CAP];static bool rom_category_nes,rom_category_snes;static size_t rom_category_index;static PlzRomSystem rom_console_focus,rom_console_remembered;static size_t rom_grid_index,rom_browse_count;static bool rom_grid_active,rom_grid_touch_sent,rom_grid_touch_landed;
static bool emu_selected,fixture_app_selected,fixture_favourite_toggled;
static size_t emu_index,fixture_index,z1_index,z2_index;
static int fixture_x,fixture_y;static bool fixture_pixel_ready;
static size_t switch_index,alpha_index;static bool switch_selected,alpha_selected;static u64 switch_direction,alpha_direction;static unsigned installed_test_step,installed_open_frame;
static bool z1_selected,z2_selected;static u64 z1_direction,z2_direction;static unsigned multi_test_step;
static u64 fixture_direction,emu_direction;
static u64 target_direction(const PlzMenuLayout*l,size_t count,size_t target){
 static const int dx[]={-1,1,0,0},dy[]={0,0,-1,1};
 static const u64 keys[]={HidNpadButton_Left,HidNpadButton_Right,HidNpadButton_Up,HidNpadButton_Down};
 if(target>=count||target==l->selected)return 0;
 size_t dist=l->selected>target?l->selected-target:target-l->selected;u64 best=0;
 for(unsigned i=0;i<4;i++){size_t n=plz_menu_move(l->style,count,l->selected,dx[i],dy[i],0),d=n>target?n-target:target-n;if(d<dist){dist=d;best=keys[i];}}
 return best;
}
void __real_plz_rom_view_paint(const PlzRomView*,const PlzPaint*,PlzStyle,const PlzCustomColors*);
void __wrap_plz_rom_view_paint(const PlzRomView*v,const PlzPaint*p,PlzStyle s,const PlzCustomColors*c){
 if(plz_rom_view_count(v)==PLZ_ROM_SYSTEM_COUNT+3u&&!plz_rom_view_selected(v)){emu_grid_frames++;rom_console_focus=plz_rom_view_console_focus(v);rom_console_remembered=plz_rom_view_remembered_console(v);rom_category_index=plz_rom_view_index(v);rom_category_nes=plz_rom_view_console_pinned(v,PLZ_ROM_NES);rom_category_snes=plz_rom_view_console_pinned(v,PLZ_ROM_SNES);if(rom_console_focus==PLZ_ROM_NES&&rom_console_remembered==PLZ_ROM_NES)rom_console_frames++;}
 if(mode("rom_sort_browse")&&plz_rom_view_selected(v)){rom_sort_index=plz_rom_view_index(v);rom_sort_alpha=plz_rom_view_alphabetical(v);rom_browse_count=plz_rom_view_count(v);rom_list_frames++;const PlzRomEntry*e=plz_rom_view_selected(v);if(rom_sort_step==3&&!rom_sort_identity[0])memcpy(rom_sort_identity,e->id,sizeof rom_sort_identity);if(rom_sort_step>=4&&rom_sort_step<=7&&rom_sort_identity[0])assert(!strcmp(rom_sort_identity,e->id));}
 if((mode("rom_grid_browse")||mode("rom_console_resume")||mode("rom_category_resume"))&&plz_rom_view_selected(v)){rom_grid_active=plz_rom_view_grid(v);rom_grid_index=plz_rom_view_index(v);rom_browse_count=plz_rom_view_count(v);if(rom_grid_active){rom_grid_frames++;if(rom_grid_touch_sent&&rom_grid_index==6)rom_grid_touch_landed=true;}else rom_list_frames++;}
 __real_plz_rom_view_paint(v,p,s,c);
}

static unsigned inventory_dialog_frames,inventory_postdismiss_frames,inventory_titles,inventory_reasons;
static bool inventory_dialog_mode(void){return mode("brerun_unlinked")||mode("brerun_changed")||mode("brerun_missing");}
static PlzPaint inventory_real_paint;
static const char*inventory_expected_reason;
static void inventory_record_text(void*ctx,PlzRect r,int px,uint32_t c,PlzTextAlign a,const char*t){
 if(!strcmp(t,"Game unavailable"))inventory_titles++;
 if(!strcmp(t,inventory_expected_reason))inventory_reasons++;
 inventory_real_paint.text(ctx,r,px,c,a,t);
}
void __real_plz_org_inventory_notice_paint(const PlzPaint*,PlzStyle,const PlzCustomColors*,const char*);
void __wrap_plz_org_inventory_notice_paint(const PlzPaint*p,PlzStyle st,const PlzCustomColors*c,const char*reason){
 assert(inventory_dialog_mode());
 if(mode("brerun_unlinked"))assert(!strcmp(reason,"No verified existing game association."));
 if(mode("brerun_changed"))assert(!strcmp(reason,"Game or existing association changed."));
 if(mode("brerun_missing"))assert(!strcmp(reason,"Existing association is invalid or unavailable.")||!strcmp(reason,"Current game or association could not be verified."));
 inventory_dialog_frames++;inventory_expected_reason=reason;inventory_real_paint=*p;PlzPaint recorded=*p;recorded.text=inventory_record_text;
 __real_plz_org_inventory_notice_paint(&recorded,st,c,reason);
}
static unsigned progress_frames,progress_art_frames,progress_scan_frames;static unsigned fallback_nro,fallback_title,fallback_rom,fallback_nup;
bool __real_plz_menu_folder_decorations(const PlzMenuLayout*,unsigned,size_t,PlzFolderDecorations*);
bool __wrap_plz_menu_folder_decorations(const PlzMenuLayout*l,unsigned slot,size_t count,PlzFolderDecorations*out){if(l->start+slot==org_folder_index&&count>=2)org_folder_count_frames++;return __real_plz_menu_folder_decorations(l,slot,count,out);}
void __real_plz_menu_paint_status(const PlzMenuLayout*,const PlzCustomColors*,const PlzVisualEntry*,size_t,const PlzPaint*,const char*,const char*,const char*);
void __wrap_plz_menu_paint_status(const PlzMenuLayout*l,const PlzCustomColors*c,const PlzVisualEntry*e,size_t n,const PlzPaint*p,const char*clock,const char*date,const char*battery){
 if(l&&e){
  if(mode("frontend_v2_home")&&l->category&&!strncmp(l->category,"Home",4)){
   size_t spotify=SIZE_MAX,discord=SIZE_MAX;bool moonlight=false,transfer=false;unsigned apps=0;
   for(size_t i=0;i<n;i++)if(e[i].name&&e[i].symbol){
    assert(strcmp(e[i].name,"Plaza Music")&&strcmp(e[i].name,"Music Player"));
    if(!strcmp(e[i].symbol,"SPOTIFY"))spotify=i;
    if(!strcmp(e[i].symbol,"DISCORD"))discord=i;
    if(!strcmp(e[i].symbol,"MOONLIGHT"))moonlight=true;
    if(!strcmp(e[i].symbol,"TRANSFER"))transfer=true;
    for(size_t j=0;j<plz_virtual_app_count();j++)if(!strcmp(e[i].name,plz_virtual_app_at(j)->title)){apps++;break;}
   }
   v2_catalog=apps==PLZ_VAPP_COUNT&&spotify!=SIZE_MAX&&discord!=SIZE_MAX&&moonlight&&transfer;
   v2_spotify_selected=l->selected==spotify;v2_discord_selected=l->selected==discord;
   v2_spotify_direction=target_direction(l,n,spotify);v2_discord_direction=target_direction(l,n,discord);
   if(v2_step==2&&v2_spotify_selected)v2_step=3;
   if(v2_step==5&&v2_discord_selected)v2_step=6;
  }
  if(search_controls_mode()&&search_prev_frames)search_back_frames++;
  if(inventory_dialog_mode()&&inventory_dialog_frames){assert(l->selected<n&&e[l->selected].name&&!strcmp(e[l->selected].name,"Synthetic game"));inventory_postdismiss_frames++;}
  org_dock_active=l->dock_focus;org_fav_dock=l->toolbar&&l->dock_selected<l->toolbar->count&&!strcmp(l->toolbar->slot[l->dock_selected].label,"Favourites");org_folder_index=SIZE_MAX;org_folder_selected=false;studio_toolbar_active=l->dock_focus;studio_toolbar_selected=false;if(l->toolbar&&l->dock_selected<l->toolbar->count)studio_toolbar_selected=!strcmp(l->toolbar->slot[l->dock_selected].label,"Theme Studio");
  size_t music_index=SIZE_MAX,history_index=SIZE_MAX,file_index=SIZE_MAX,monitor_index=SIZE_MAX,store_index=SIZE_MAX,studio_index=SIZE_MAX,controller_index=SIZE_MAX,updates_index=SIZE_MAX,addon_index=SIZE_MAX,pc_index=SIZE_MAX,steam_index=SIZE_MAX;steam_selected=false;pc_selected=false;addon_selected=false;music_selected=history_selected=file_selected=monitor_selected=store_selected=studio_selected=controller_selected=updates_selected=false;
  emu_selected=false;fixture_app_selected=false;fixture_index=SIZE_MAX;emu_index=SIZE_MAX;z1_index=z2_index=switch_index=alpha_index=SIZE_MAX;z1_selected=z2_selected=switch_selected=alpha_selected=false;
  for(size_t i=0;i<n;i++)if(e[i].name){
   if(e[i].folder_shape&&!strcmp(e[i].name,"A")){org_folder_index=i;org_folder_selected=l->selected==i;}
   if(e[i].folder_shape&&!strcmp(e[i].name,"Emulators")){emu_home_frames++;emu_selected=l->selected==i;emu_index=i;}
   if(!e[i].folder_shape&&!strcmp(e[i].name,"Test local art")){fixture_index=i;fixture_app_selected=l->selected==i;}
   if(!e[i].folder_shape&&!strcmp(e[i].name,"Z01 fixture")){z1_index=i;z1_selected=l->selected==i;}
   if(!e[i].folder_shape&&!strcmp(e[i].name,"Z02 fixture")){z2_index=i;z2_selected=l->selected==i;}
   if(e[i].folder_shape&&!strcmp(e[i].name,"Switch games")){switch_index=i;switch_selected=l->selected==i;}
   if(!e[i].folder_shape&&!strcmp(e[i].name,"Alpha system game")){alpha_index=i;alpha_selected=l->selected==i;}
   if(e[i].symbol&&!strcmp(e[i].symbol,"MUSIC")){music_index=i;music_selected=l->selected==i;if(e[i].favourite&&l->category){if(strstr(l->category,"> A"))org_music_in_folder=true;if(strstr(l->category,"Favourites"))org_music_in_favourites=true;if(!strncmp(l->category,"Home",4)&&!strchr(l->category,'>')&&i==0)org_music_root_first=true;}}
   if(e[i].symbol&&!strcmp(e[i].symbol,"FILES")){file_index=i;file_selected=l->selected==i;}
   if(e[i].symbol&&!strcmp(e[i].symbol,"STORE")){store_index=i;store_selected=l->selected==i;}
   if(e[i].symbol&&!strcmp(e[i].symbol,"THEMES")){studio_index=i;studio_selected=l->selected==i;}
   if(e[i].symbol&&!strcmp(e[i].symbol,"STEAM_META")){steam_index=i;steam_selected=l->selected==i;if(steam_seen&&steam_selected)steam_virtual_return_frames++;}
   if(e[i].symbol&&!strcmp(e[i].symbol,"PC_CENTER")){pc_index=i;pc_selected=l->selected==i;if(pc_seen&&pc_selected)pc_return_frames++;}
   if(e[i].symbol&&!strcmp(e[i].symbol,"ADDONS")){addon_index=i;addon_selected=l->selected==i;if(addon_app_frames&&addon_selected)addon_return_frames++;}
   if(e[i].symbol&&!strcmp(e[i].symbol,"UPDATES")){updates_index=i;updates_selected=l->selected==i;if(update_app_frames&&updates_selected)update_return_frames++;}
   if(e[i].symbol&&!strcmp(e[i].symbol,"CONTROLLER")){controller_index=i;controller_selected=l->selected==i;if(controller_roster_frames&&controller_selected&&l->category&&!strstr(l->category,"Diagnostics"))controller_return_frames++;}
   if(e[i].symbol&&!strcmp(e[i].symbol,"MONITOR")){monitor_index=i;monitor_selected=l->selected==i;}
   if(e[i].symbol&&!strcmp(e[i].symbol,"HISTORY")){history_index=i;history_selected=l->selected==i;}
  }
  typed_music_ready=music_index>=l->start&&music_index-l->start<l->visible;typed_folder_ready=org_folder_index>=l->start&&org_folder_index-l->start<l->visible;
  if(mode("touch_library")){
   library_all_visible=l->category&&!strncmp(l->category,"All ",4)&&music_index!=SIZE_MAX;
   if(library_all_visible){
    library_all_frames++;library_start=l->start;
    library_distance=music_index<l->start?l->start-music_index:music_index>=l->start+l->visible?music_index-(l->start+l->visible-1):0;
    if(library_page_pending&&library_start!=library_prior_start){
     assert(library_distance<library_prior_distance);library_page_pending=false;library_page_changes++;
    }
    if(!typed_music_ready){
     bool prev=music_index<l->start;
     PlzRect arrow=prev?l->page_prev:l->page_next;
     assert(arrow.w>0&&arrow.h>0&&(prev?l->start>0:l->start+l->visible<n));
     library_page_x=(arrow.x+arrow.w/2)*typed_touch_w/1280;
     library_page_y=(arrow.y+arrow.h/2)*typed_touch_h/720;
     int direction=0;assert(plz_menu_page_touch(l,library_page_x,library_page_y,typed_touch_w,typed_touch_h,&direction)&&direction==(prev?-1:1));
    }
   }
  }
  if(l->start>0&&mode("mouse_scroll"))mouse_page_frames++;
  monitor_toolbar_ready=false;library_touch_ready=false;search_toolbar_ready=false;rgb_toolbar_ready=false;if(home_options_mode()){
   PlzRect op=plz_menu_options_bounds(l);assert(op.w&&op.h);if(l->toolbar)for(unsigned j=0;j<l->toolbar->count;j++){PlzRect d=l->toolbar->slot[j].rect;assert(op.x>=d.x+d.w||d.x>=op.x+op.w||op.y>=d.y+d.h||d.y>=op.y+op.h);}home_options_x=(op.x+op.w/2)*typed_touch_w/1280;home_options_y=(op.y+op.h/2)*typed_touch_h/720;
   if(home_options_active&&!l->pointer_options_active&&!home_options_picked)home_options_canceled=true;
   if(l->pointer_options_active)home_options_armed=true;
   home_options_active=l->pointer_options_active;
  }if(org_pointer_mode()){org_pointer_ready=false;if(org_pointer_bs&&org_pointer_cancel_sent)org_pointer_cancel=true;for(size_t k=0;k<n;k++)if(e[k].folder_shape&&e[k].name&&!strcmp(e[k].name,"C"))org_pointer_created=true;if(l->toolbar)for(unsigned j=0;j<l->toolbar->count;j++)if(!strcmp(l->toolbar->slot[j].label,"Options")){PlzRect r=l->toolbar->slot[j].rect;org_pointer_x=(r.x+r.w/2)*typed_touch_w/1280;org_pointer_y=(r.y+r.h/2)*typed_touch_h/720;org_pointer_ready=true;}}if(rgb_mode()&&rgb_exit_requested)rgb_home_frames++;if(l->toolbar)for(unsigned j=0;j<l->toolbar->count;j++){PlzRect r=l->toolbar->slot[j].rect;if(!strcmp(l->toolbar->slot[j].label,"System Monitor")){monitor_toolbar_x=(r.x+r.w/2)*typed_touch_w/1280;monitor_toolbar_y=(r.y+r.h/2)*typed_touch_h/720;monitor_toolbar_ready=true;}if(!strcmp(l->toolbar->slot[j].label,"Library")){library_touch_x=(r.x+r.w/2)*typed_touch_w/1280;library_touch_y=(r.y+r.h/2)*typed_touch_h/720;library_touch_ready=true;}if(!strcmp(l->toolbar->slot[j].label,"Theme Studio")){rgb_toolbar_x=(r.x+r.w/2)*typed_touch_w/1280;rgb_toolbar_y=(r.y+r.h/2)*typed_touch_h/720;rgb_toolbar_ready=true;}if(!strcmp(l->toolbar->slot[j].label,"Search")){search_toolbar_x=(r.x+r.w/2)*typed_touch_w/1280;search_toolbar_y=(r.y+r.h/2)*typed_touch_h/720;search_toolbar_ready=true;}}
  if(typed_music_ready){PlzRect r=plz_menu_visual_tile_rect(l,music_index-l->start);typed_music_x=(r.x+r.w/2)*typed_touch_w/1280;typed_music_y=(r.y+r.h/2)*typed_touch_h/720;}
  if(typed_folder_ready){PlzRect r=plz_menu_visual_tile_rect(l,org_folder_index-l->start);typed_folder_x=(r.x+r.w/2)*typed_touch_w/1280;typed_folder_y=(r.y+r.h/2)*typed_touch_h/720;}
  fixture_pixel_ready=fixture_index>=l->start&&fixture_index-l->start<l->visible;
  if(fixture_pixel_ready){PlzRect r=plz_menu_visual_tile_rect(l,fixture_index-l->start);fixture_x=(r.x+r.w/2)*typed_touch_w/1280;fixture_y=(r.y+r.h/2)*typed_touch_h/720;}
  fixture_direction=target_direction(l,n,fixture_index);emu_direction=target_direction(l,n,emu_index);z1_direction=target_direction(l,n,z1_index);z2_direction=target_direction(l,n,z2_index);switch_direction=target_direction(l,n,switch_index);alpha_direction=target_direction(l,n,alpha_index);music_direction=target_direction(l,n,music_index);history_direction=target_direction(l,n,history_index);file_direction=target_direction(l,n,file_index);monitor_direction=target_direction(l,n,monitor_index);controller_direction=target_direction(l,n,controller_index);updates_direction=target_direction(l,n,updates_index);addon_direction=target_direction(l,n,addon_index);pc_direction=target_direction(l,n,pc_index);steam_direction=target_direction(l,n,steam_index);store_direction=target_direction(l,n,store_index);studio_direction=target_direction(l,n,studio_index);org_folder_direction=target_direction(l,n,org_folder_index);if(virtual_ui_step>=13&&org_folder_selected&&l->category&&!strncmp(l->category,"Home",4)&&!strchr(l->category,'>'))org_root_restored=true;
 }
 if(l&&plz_menu_progress_visible(l->progress)){
  const PlzMenuProgress*m=l->progress;progress_frames++;
  if(m->art_known){size_t count=m->ready+m->queued+m->loading+m->failed+m->not_requested;assert(count>0&&count<=l->visible);progress_art_frames++;}
  if(m->scan!=PLZ_PROGRESS_SCAN_NONE&&m->visited){assert(m->visited>=m->candidates);progress_scan_frames++;}
 }
 if(l&&e)for(size_t i=l->start;i<n&&i-l->start<l->visible;i++){
  const PlzVisualEntry*v=&e[i];if(!v->kind||v->folder_shape)continue;
  if(!strcmp(v->kind,"Homebrew NRO")){assert(v->symbol&&!strcmp(v->symbol,"HB"));fallback_nro++;}
  else if(!strcmp(v->kind,"ROM shortcut - artwork unknown")){assert(v->symbol&&!strcmp(v->symbol,"ROM"));fallback_rom++;}
  else if(!strcmp(v->kind,"Cached system record")){assert(v->symbol&&!strcmp(v->symbol,"CACHED"));}
  else if(strstr(v->kind,"system title")||!strcmp(v->kind,"System title")){assert(v->symbol&&!strcmp(v->symbol,"TITLE"));fallback_title++;}
  else if(!strcmp(v->kind,"NUP content only")){assert(v->symbol&&!strcmp(v->symbol,"NUPDATA"));fallback_nup++;}
  else if(v->symbol&&!strcmp(v->symbol,"NUP"))fallback_nup++;
 }
 __real_plz_menu_paint_status(l,c,e,n,p,clock,date,battery);
}
#endif

static uint64_t focus_hash;
static unsigned loops,begins,ends,loads,handoff_attempts,system_launches,storage_reads,sd_opens,sd_closes,sd_reads,fs_inits,fs_exits;
u32 __nx_applet_exit_mode;static unsigned reload_requests,old_polls,new_polls,rescan_requests;static bool home_held,sleep_held;
static bool card_mode(void);
static unsigned browser_accepts,browser_backs,plugin_opens,history_opens;
static unsigned selected_refresh_requests;
bool __real_plz_session_refresh_selected_nro(PlzSession*,const char*);
bool __wrap_plz_session_refresh_selected_nro(PlzSession*s,const char*p){assert(!strcmp(p,"sdmc:/AExternal/Manual.nro"));bool accepted=__real_plz_session_refresh_selected_nro(s,p);if(accepted)selected_refresh_requests++;return accepted;}

bool __real_plz_history_view_open(PlzHistoryView*);
bool __wrap_plz_history_view_open(PlzHistoryView*v){history_opens++;return __real_plz_history_view_open(v);}
static atomic_uint icon_periodic_wakes;static _Thread_local unsigned benchmark_worker;
static atomic_uint runtime_reads;static atomic_int runtime_last;
static unsigned pc_grid_frames,pc_detail_frames,pc_review_frames,pc_stream_frames,pc_desktop_frames;
static unsigned steam_intro_frames,steam_missing_frames,steam_grid_frames,steam_keyboard_frames,steam_query_frames,steam_detail_frames,steam_return_frames;
static bool steam_closed_expected;
void __real_plz_steam_view_paint(const PlzSteamView*,const PlzPaint*,PlzStyle,const PlzCustomColors*);
void __wrap_plz_steam_view_paint(const PlzSteamView*v,const PlzPaint*p,PlzStyle st,const PlzCustomColors*c){steam_seen=true;
 if(mode("account_steam_route")){account_ready=v->result==PLZ_STEAM_READY;account_observe(v->official_help,v->selected,v->category);}
 if(v->result==PLZ_STEAM_IDLE){assert(!v->worker&&!v->snapshot);steam_intro_frames++;}
 if(v->result==PLZ_STEAM_MISSING)steam_missing_frames++;
 if(v->result==PLZ_STEAM_READY){assert(v->snapshot&&v->snapshot->count==3&&!strcmp(v->snapshot->exported_utc,"2027-01-02T09:00:00Z"));steam_grid_frames++;
  if(v->keyboard)steam_keyboard_frames++;
  if(!strcmp(v->query,"A")&&v->count==1)steam_query_frames++;
  if(v->detail){assert(v->count==1&&v->snapshot->record[v->filtered[v->selected]].appid==123);steam_detail_frames++;}
 }
 __real_plz_steam_view_paint(v,p,st,c);
}

void __real_plz_runtime_view_paint(const PlzRuntimeView*,const PlzPaint*,PlzStyle,const PlzCustomColors*);
void __wrap_plz_runtime_view_paint(const PlzRuntimeView*v,const PlzPaint*p,PlzStyle s,const PlzCustomColors*c){if(v->catalog_only){pc_seen=true;
 assert(v->stage!=PLZ_RTV_HANDOFF&&v->stage!=PLZ_RTV_RECHECKING);
 if(v->stage==PLZ_RTV_LIST)pc_grid_frames++;
 else if(v->catalog_index==9)pc_stream_frames++;
 else if(v->catalog_index==10){pc_desktop_frames++;if(steam_closed_expected)steam_return_frames++;}
 else if(v->stage==PLZ_RTV_REVIEWED)pc_review_frames++;
 else if(v->stage==PLZ_RTV_DETAIL)pc_detail_frames++;
 }__real_plz_runtime_view_paint(v,p,s,c);}

PlzRuntimeResult __real_plz_runtime_review_root(const char*,PlzRuntimeKind,const char*,const char*,PlzRuntimeCancel,void*,PlzRuntimeReview*);
PlzRuntimeResult __wrap_plz_runtime_review_root(const char*r,PlzRuntimeKind k,const char*n,const char*a,PlzRuntimeCancel c,void*x,PlzRuntimeReview*out){PlzRuntimeResult result=__real_plz_runtime_review_root(r,k,n,a,c,x,out);atomic_store(&runtime_last,(int)result);atomic_fetch_add(&runtime_reads,1);return result;}
PlzPlugins*__real_plz_plugins_new(const char*);
PlzPlugins*__wrap_plz_plugins_new(const char*p){assert(!strcmp(p,"sdmc:/kaihen/plugins"));plugin_opens++;return __real_plz_plugins_new(p); }
PlzBrowserAction __real_plz_file_browser_accept(PlzFileBrowser*);
bool __real_plz_file_browser_back(PlzFileBrowser*);
PlzBrowserAction __wrap_plz_file_browser_accept(PlzFileBrowser*b){PlzBrowserAction result=__real_plz_file_browser_accept(b);if(result==PLZ_BROWSER_ENTERED||result==PLZ_BROWSER_INFO)browser_accepts++;return result;}
bool __wrap_plz_file_browser_back(PlzFileBrowser*b){browser_backs++;return __real_plz_file_browser_back(b);}
static unsigned card_queries,card_dialog_frames;
static unsigned controller_queries,controller_power_queries,controller_test_frames,controller_test_exited;
void __real_plz_controller_view_paint(const PlzControllerStatusView*,const PlzControllerStatus*,const PlzPaint*,PlzStyle,const PlzCustomColors*);
void __wrap_plz_controller_view_paint(const PlzControllerStatusView*v,const PlzControllerStatus*s,const PlzPaint*p,PlzStyle st,const PlzCustomColors*c){
 if(v->testing){assert(v->input.available&&v->input.left_known&&v->input.right_known&&v->input.lx==-12000&&v->input.ry==22000&&(v->input.buttons&HidNpadButton_B));controller_test_frames++;}
 else {controller_roster_frames++;if(controller_test_frames)controller_test_exited++;}
 __real_plz_controller_view_paint(v,s,p,st,c);
}
static bool album_red,album_green,album_green_playing,album_exit_clear;
static bool theme_preview_ready,theme_preview_cleared;
static bool custom_icon_drawn,background_drawn,background_changed,icon_drawn,audio_started,audio_stopped,audio_nonzero,audio_local;
static unsigned audio_submitted,audio_count;static AudioOutBuffer*audio_queue[6];
static unsigned standalone_mode_queries;
static int mode(const char*s){const char*p=getenv("PLZ_GRAPHICS_TEST");return p&&!strcmp(p,s);}
/* Host-only observation: do not advance inputs until the actual UI has
 * published its worker reply. Inject a real worker delay > old 8-frame gap.
 * Never mutate the view or synthesize success. */
static const PlzStoreView*store_view_observed;
static unsigned store_step;
static atomic_uint store_delayed_calls;
void __real_plz_store_view_tick(PlzStoreView*);
void __wrap_plz_store_view_tick(PlzStoreView*v){__real_plz_store_view_tick(v);if(mode("store_ui"))store_view_observed=v;}
static void store_test_delay(void){if(mode("store_ui")){struct timespec t={0,180000000};while(nanosleep(&t,&t)!=0)assert(errno==EINTR);atomic_fetch_add(&store_delayed_calls,1);}}
PlzAddonResult __real_plz_addon_list(const char*,PlzAddonListing*,size_t,size_t*);
PlzAddonResult __wrap_plz_addon_list(const char*r,PlzAddonListing*out,size_t cap,size_t*n){store_test_delay();return __real_plz_addon_list(r,out,cap,n);}
PlzAddonResult __real_plz_addon_inspect(const char*,PlzAddonInfo*);
PlzAddonResult __wrap_plz_addon_inspect(const char*p,PlzAddonInfo*out){store_test_delay();return __real_plz_addon_inspect(p,out);}
static u64 store_test_input(void){
 const PlzStoreView*v=store_view_observed;
 if(!v||v->busy)return 0;
 if(store_step>=9){assert(!v->active);if(store_step==9){store_step++;return HidNpadButton_Down;}if(store_step==10){store_step++;printf("STORE_UI settled install/remove/rollback; delayed calls=%u\n",atomic_load(&store_delayed_calls));assert(atomic_load(&store_delayed_calls)>=5);return HidNpadButton_A;}return 0;}
 assert(v->active&&v->snapshot);
 const PlzStoreSnapshot*s=v->snapshot;
 assert(s->inbox_result==PLZ_ADDON_OK&&s->installed_result==PLZ_ADDON_OK);
 assert(s->inbox_count==1&&!strcmp(s->inbox[0].filename,"sample.plzaddon"));
 const PlzAddonListing*e=s->installed_count?&s->installed[0]:NULL;
 if(e)assert(s->installed_count==1&&!strcmp(e->id,"sample")&&e->status==PLZ_ADDON_OK);
 switch(store_step++){
 case 0:assert(v->tab==PLZ_STORE_INDEPENDENT&&!e);return HidNpadButton_R;
 case 1:assert(v->tab==PLZ_STORE_INBOX&&!e&&!v->preview);return HidNpadButton_A;
 case 2:assert(v->tab==PLZ_STORE_INBOX&&v->preview&&v->preview->status==PLZ_ADDON_OK&&v->preview->preview_absent);return HidNpadButton_A;
 case 3:assert(v->tab==PLZ_STORE_INBOX&&!v->preview&&e&&e->state.enabled&&*e->state.current&&!*e->state.previous);return HidNpadButton_R;
 case 4:assert(v->tab==PLZ_STORE_INSTALLED&&e&&e->state.enabled);return HidNpadButton_Y;
 case 5:assert(v->confirm&&v->pending.op==PLZ_STORE_REMOVE);return HidNpadButton_A;
 case 6:assert(!v->confirm&&e&&!e->state.enabled&&!*e->state.current&&*e->state.previous);return HidNpadButton_Plus;
 case 7:assert(v->confirm&&v->pending.op==PLZ_STORE_ROLLBACK);return HidNpadButton_A;
 case 8:assert(!v->confirm&&e&&e->state.enabled&&*e->state.current&&!*e->state.previous);return HidNpadButton_B;
 default:assert(0);return 0;
 }
}

bool __real_plz_session_rescan(PlzSession*);
bool __wrap_plz_session_rescan(PlzSession*s){rescan_requests++;return __real_plz_session_rescan(s);}
static bool local_update_mode(void){const char*p=getenv("PLZ_GRAPHICS_TEST");return p&&!strncmp(p,"local_update_",13);}
static bool stream_mode(void){const char*p=getenv("PLZ_GRAPHICS_TEST");return p&&!strncmp(p,"stream_",7);}
static bool hot_mode(void){return mode("hotok")||mode("hotpartial")||mode("hotfail")||mode("hotunsupported")||mode("hotcancel")||mode("hotstuck");}
Result kaihenGetRoSession(Service*s){if(!hot_mode())return 1;s->session=1;return 0;}
Result kaihenOpenHomebrewSession(Service*ro,Service*s){assert(ro->session==1);s->session=2;return 0;}
Result henGetStatus(Service*s,HenStatus*out){assert(s->session==2);*out=(HenStatus){1,mode("hotunsupported")?14:15,0};return 0;}
Result henReloadFromApplication(Service*s,Service*out){assert(s->session==2&&!mode("hotunsupported")&&!mode("hotcancel"));reload_requests++;out->session=3;return 0;}
Result henGetReloadStatus(Service*s,HenReloadStatus*out){
 if(s->session==2){if(mode("hotstuck")){svcSleepThread(2000000000);return 1;}old_polls++;if(mode("hotfail")){*out=(HenReloadStatus){.phase=HenReloadPhase_Failed,.stage=2,.result=123};return 0;}if(old_polls>1)return 1;*out=(HenReloadStatus){.phase=HenReloadPhase_Running,.stage=2};return 0;}
 assert(s->session==3);new_polls++;*out=(HenReloadStatus){.phase=mode("hotpartial")?HenReloadPhase_Failed:HenReloadPhase_Finished,.stage=8,.result=mode("hotpartial")?321:0,.plugins_started=4};return 0;
}
Result henCancelReload(Service*s){(void)s;assert(0);return 1;}
bool serviceIsActive(Service*s){return s&&s->session;}
void serviceClose(Service*s){assert(s->session==2);s->session=0;}
Result svcCloseHandle(u32 h){assert(h==2||h==3);return 0;}
Result appletBeginBlockingHomeButtonShortAndLongPressed(int64_t t){assert(t==0&&hot_mode());home_held=true;return 0;}
Result appletEndBlockingHomeButtonShortAndLongPressed(void){assert(home_held);home_held=false;return 0;}
Result appletSetAutoSleepDisabled(bool hold){assert(hot_mode());sleep_held=hold;return 0;}
NWindow*nwindowGetDefault(void){if(getenv("PLZ_STARTUP_PROFILE"))assert(!clock_gettime(CLOCK_MONOTONIC,&startup_window_tick));return mode("windowfail")?NULL:&win;}
Result framebufferCreate(Framebuffer*f,NWindow*w,u32 width,u32 height,u32 format,u32 n){
 assert(w==&win&&format==PIXEL_FORMAT_RGBA_8888&&n==2);
 if(mode("createfail")||(mode("fallback")&&width==1920))return 1;
 assert((width==1920&&height==1080)||(width==1280&&height==720));
 f->width=width;f->height=height;f->stride=width*4+32;f->ready=true;return 0;
}
Result framebufferMakeLinear(Framebuffer*f){
 assert(f->ready);if(mode("linearfail"))return 1;
 f->pixels=malloc((size_t)f->stride*f->height);assert(f->pixels);f->linear=true;return 0;
}
void*framebufferBegin(Framebuffer*f,u32*s){
 assert(f->ready&&f->linear&&!f->in_frame);if(mode("beginfail"))return NULL;
 f->in_frame=true;memset(f->pixels,0x5a,(size_t)f->stride*f->height);
 *s=f->stride;begins++;return f->pixels;
}
void framebufferEnd(Framebuffer*f){
 assert(f->in_frame);f->in_frame=false;ends++;
 if(ends==1){
  atomic_store(&startup_presented,true);
  if(getenv("PLZ_STARTUP_PROFILE")){struct timespec now;assert(!clock_gettime(CLOCK_MONOTONIC,&now));double ms=(now.tv_sec-startup_window_tick.tv_sec)*1000.0+(now.tv_nsec-startup_window_tick.tv_nsec)/1000000.0;printf("HOST_STARTUP first present-return mock window-to-frame-end %.3f ms\n",ms);}
 }
 unsigned char*p=f->pixels;
 if(mode("frontend_v2_home")){
  const unsigned char*q=p+(size_t)(10*f->height/720)*f->stride+(size_t)(10*f->width/1280)*4;
  if(v2_step==1&&q[0]==0x10&&q[1]==0x19&&q[2]==0x14)v2_spotify_frames++;
  if(v2_step==4&&q[0]==0x17&&q[1]==0x1b&&q[2]==0x28)v2_discord_frames++;
 }
 /* Optional synthetic-only framebuffer captures from this test driver. */
 const char*out=getenv("PLZ_PREVIEW_DIR");const char*shot=mode("steam_snapshot")&&virtual_ui_step==2&&steam_grid_frames?"steam-grid":mode("steam_snapshot")&&virtual_ui_step==4&&steam_query_frames?"steam-search":mode("steam_snapshot")&&virtual_ui_step==6&&steam_detail_frames?"steam-detail":mode("runtime_catalog")&&ends==8?"pc-center-grid":mode("runtime_catalog")&&ends==20?"pc-center-review":mode("runtime_catalog")&&ends==30?"pc-center-stream":mode("runtime_catalog")&&ends==34?"pc-center-desktop":(mode("studio_palette_cancel")||mode("studio_palette_apply")||mode("studio_palette_touch"))&&studio_dark_preview==1?"studio-dark-preview":mode("vapp_shop_library")&&virtual_ui_step==2&&store_ready?"store-grid":mode("vapp_shop_library")&&virtual_ui_step==3&&store_independent_detail_frames?"store-detail":mode("vapp_shop_library")&&virtual_ui_step==8&&store_search_frames?"store-search":mode("theme_assets_touch")&&ends==7?"theme-assets-ready":mode("theme_assets_touch")&&ends==13?"theme-assets-invalid":mode("themegrid")&&ends==1?"settings":mode("themegrid")&&ends==3?"style-preview":mode("preview_demo")&&ends==13?"style-preview-library":mode("access_reset_cancel")&&ends==7?"category-reset":NULL;
 if(out&&*out&&shot){char path[1024];int n=snprintf(path,sizeof path,"%s/%s.ppm",out,shot);assert(n>0&&n<(int)sizeof path);FILE*file=fopen(path,"wb");assert(file);fprintf(file,"P6\n%u %u\n255\n",f->width,f->height);for(u32 yy=0;yy<f->height;yy++)for(u32 xx=0;xx<f->width;xx++)assert(fwrite(p+(size_t)yy*f->stride+(size_t)xx*4,1,3,file)==3);assert(!fclose(file));}
 if(mode("theme_assets_touch")){
  unsigned char*q=p+(size_t)(220*f->height/720)*f->stride+(size_t)(1030*f->width/1280)*4;
  bool blue=q[2]>200&&q[0]<90&&q[1]>75&&q[1]<180;
  if(ends>=4&&ends<=7&&blue)theme_preview_ready=true;
  if(ends>=11&&!blue)theme_preview_cleared=true;
 }
 if(mode("album_player")){
  unsigned char*q=p+(size_t)(198*f->height/720)*f->stride+(size_t)(723*f->width/1280)*4;
  bool red=q[0]>230&&q[1]<40&&q[2]>230,green=q[0]<40&&q[1]>220&&q[2]<40;
  if(ends<42&&red)album_red=true;
  if(ends>=42&&ends<65&&green)album_green=true;
  if(ends>=96&&ends<125&&green)album_green_playing=true;
  if(ends>=130&&!red&&!green)album_exit_clear=true;
 }
 if(mode("icon")&&!icon_drawn){for(u32 yy=0;yy<f->height&&!icon_drawn;yy++)for(u32 xx=0;xx<f->width;xx++){unsigned char*q=p+(size_t)yy*f->stride+(size_t)xx*4;if(q[0]>220&&q[1]<115&&q[2]<100){icon_drawn=true;break;}}}
 if(mode("background")){
  /* Portrait fixture is fitted in the centre; sample clear points away
     from changing headers. Wait for worker publication, not frame one. */
  bool blue=false;for(unsigned y=80;y<165;y+=5){unsigned char*q=p+(size_t)(y*f->height/720)*f->stride+(f->width/2)*4;if(q[2]>150&&q[2]>q[0]+50&&q[1]>75&&q[1]<180){blue=true;break;}}
  if(ends<=6&&blue)background_drawn=true;
  if(ends>=12&&!blue)background_changed=true;
 }
 if(mode("customicon")&&!custom_icon_drawn){for(u32 yy=0;yy<f->height&&!custom_icon_drawn;yy++)for(u32 xx=0;xx<f->width;xx++){unsigned char*q=p+(size_t)yy*f->stride+(size_t)xx*4;if(q[0]>245&&q[1]<10&&q[2]>245){custom_icon_drawn=true;break;}}}
 if(mode("fullscreen")||mode("fallback")){assert(!(p[0]==0x14&&p[1]==0x1d&&p[2]==0x2a));assert(f->width==(mode("fallback")?1280u:1920u));}
 if(mode("dock_focus_motion")&&(ends==4||ends==5)){
  uint64_t h=UINT64_C(1469598103934665603);
  for(unsigned y=486*f->height/720;y<624*f->height/720;y++)for(unsigned x=248*f->width/1280;x<360*f->width/1280;x++){unsigned char*q=p+(size_t)y*f->stride+x*4;for(unsigned c=0;c<4;c++)h=(h^q[c])*UINT64_C(1099511628211);}
  if(ends==4)focus_hash=h;else{assert(h!=focus_hash);printf("DOCK_FOCUS real intermediate frame changed\n");}
 }
 if(mode("dock")&&(ends==5||ends==6)){
  unsigned row=ends==5?0:1;unsigned char*q=p+(size_t)((92+49*row+2)*f->height/720)*f->stride+(size_t)(640*f->width/1280)*4;
  assert(q[2]>q[0]+40&&q[2]>q[1]+40);
 }
 if(card_mode()){
  bool verified_badge=false;
  for(unsigned y=208;y<224&&!verified_badge;y++)for(unsigned x=198;x<214;x++){
   unsigned char*q=p+(size_t)(y*f->height/720)*f->stride+(size_t)(x*f->width/1280)*4;
   if((q[0]==0x92&&q[1]==0x34&&q[2]==0x34)||(q[0]==0x55&&q[1]==0x51&&q[2]==0x6f)){verified_badge=true;break;}
  }
  unsigned char*a=p+(size_t)(300*f->height/720)*f->stride+(size_t)(150*f->width/1280)*4;
  unsigned char*b=p+(size_t)(300*f->height/720)*f->stride+(size_t)(1130*f->width/1280)*4;
  unsigned char*c=p+(size_t)(300*f->height/720)*f->stride+(size_t)(110*f->width/1280)*4;
  unsigned char*d=p+(size_t)(300*f->height/720)*f->stride+(size_t)(1170*f->width/1280)*4;
  if(verified_badge&&!memcmp(a,b,3)&&!memcmp(c,d,3)&&memcmp(a,c,3)&&a[0]==0xf7&&a[1]==0xf8&&a[2]==0xfb&&c[0]==0xd5&&c[1]==0xd9&&c[2]==0xde)card_dialog_frames++;
 }
 assert(p[3]==255);
 for(u32 y=0;y<f->height;y++)for(u32 x=f->width*4;x<f->stride;x++)assert(p[(size_t)y*f->stride+x]==0x5a);
}
void framebufferClose(Framebuffer*f){
 assert(f->ready&&!f->in_frame&&begins==ends);
 if(mode("frontend_v2_home")){assert(v2_catalog&&v2_step==6&&v2_spotify_frames&&v2_discord_frames&&!loads&&!system_launches);puts("FRONTEND_V2 all built-ins visible; Spotify and Discord render and return to selected tiles");}
 if(mode("vapp_steam_library")||mode("vapp_steam_resume")||mode("vapp_search_steam")||mode("vapp_steam_toolbar_open")){assert(steam_intro_frames&&!loads&&!system_launches&&!atomic_load(&runtime_reads)&&!pc_grid_frames&&!pc_desktop_frames);if(mode("vapp_steam_library")||mode("vapp_steam_resume"))assert(steam_grid_frames&&steam_keyboard_frames&&steam_query_frames&&steam_detail_frames&&steam_virtual_return_frames);else assert(!steam_grid_frames&&!steam_missing_frames);puts("VAPP Steam Library opened");}
 if(mode("vapp_pc_library")||mode("vapp_pc_resume")||mode("vapp_search_pc")||mode("vapp_pc_toolbar_open")){assert(pc_grid_frames&&!loads&&!system_launches);if(mode("vapp_pc_library")||mode("vapp_pc_resume"))assert(pc_detail_frames&&pc_review_frames>=2&&pc_return_frames&&atomic_load(&runtime_reads)==1);puts("VAPP PC Gaming Center opened");}
 if(mode("vapp_addons_library")||mode("vapp_addons_resume")||mode("vapp_search_addons")||mode("vapp_addons_toolbar_open")){assert(addon_app_frames&&!store_app_frames&&!loads&&!system_launches);if(mode("vapp_addons_library")||mode("vapp_addons_resume"))assert(addon_inbox_frames&&addon_return_frames);puts("VAPP Add-on Manager opened");}
 if(mode("vapp_updates_library")||mode("vapp_updates_resume")||mode("vapp_search_updates")||mode("vapp_updates_toolbar_open")){assert(update_app_frames&&!update_legacy_frames&&!loads&&!system_launches);if(mode("vapp_updates_library")||mode("vapp_updates_resume"))assert(update_results&&update_return_frames);printf("VAPP Update Center opened frames=%u results=%u return=%u\n",update_app_frames,update_results,update_return_frames);}
 if(mode("vapp_controller_library")||mode("vapp_controller_resume")||mode("vapp_search_controller")||mode("vapp_controller_toolbar_open")){assert(controller_roster_frames&&controller_queries>=9&&controller_power_queries>=2&&!loads&&!system_launches);if(mode("vapp_controller_library")||mode("vapp_controller_resume"))assert(controller_return_frames&&controller_test_frames>=2);printf("VAPP Controller Manager opened roster=%u test=%u return=%u\n",controller_roster_frames,controller_test_frames,controller_return_frames);}
 if(mode("controller_status")){assert(controller_queries>=18&&controller_power_queries>=2&&controller_test_frames>=4&&controller_test_exited&&!loads&&!system_launches);printf("CONTROLLER_STATUS real UI read-only queries=%u power=%u test_frames=%u returned=%u\n",controller_queries,controller_power_queries,controller_test_frames,controller_test_exited);}
 if(mode("toolbar_kaihen")||mode("settings_kaihen"))assert(plugin_opens==1);
 if(mode("runtime_doom_open")||mode("runtime_doom_changed"))assert(atomic_load(&runtime_reads)==2);
 if(mode("runtime_doom_bad_hash"))assert(atomic_load(&runtime_reads)==1&&atomic_load(&runtime_last)==PLZ_RT_NRO_HASH_MISMATCH);
 if(mode("runtime_doom_bad_wad"))assert(atomic_load(&runtime_reads)==1&&atomic_load(&runtime_last)==PLZ_RT_INVALID_WAD);
 if(mode("runtime_doom_aux"))assert(atomic_load(&runtime_reads)==1&&atomic_load(&runtime_last)==PLZ_RT_AUX_MISSING);
 if(mode("steam_missing")||mode("steam_snapshot")){assert(steam_intro_frames&&steam_return_frames&&!loads&&!system_launches&&!atomic_load(&runtime_reads));if(mode("steam_missing"))assert(steam_missing_frames&&!steam_grid_frames);else assert(steam_grid_frames&&steam_keyboard_frames&&steam_query_frames&&steam_detail_frames);puts("STEAM_LIBRARY explicit local metadata / no account");}
 if(mode("runtime_catalog")){assert(pc_grid_frames&&pc_detail_frames&&pc_review_frames>=2&&pc_stream_frames&&pc_desktop_frames&&atomic_load(&runtime_reads)==1&&!loads&&!system_launches);puts("PC_CENTER read-only review and separate streaming/desktop cards");}
 if(mode("runtime_open")||mode("runtime_changed"))assert(atomic_load(&runtime_reads)==2);
 if(mode("runtime_missing"))assert(atomic_load(&runtime_reads)==1&&atomic_load(&runtime_last)==PLZ_RT_MARKER_MISSING);
 if(mode("runtime_cancel"))assert(atomic_load(&runtime_reads)==1);
 if(mode("time_capsule")){assert(history_opens==1&&loads==0);puts("TIME_CAPSULE verified offline UI opened");}
 if(mode("time_capsule_timeline")){assert(history_opens==1&&!loads&&!system_launches&&museum_timeline_frames&&museum_timeline_max>=7&&museum_timeline_citation_frames&&museum_timeline_media_frames&&museum_timeline_return_frames);puts("TIME_CAPSULE_TIMELINE chronology media return verified");}
 if(mode("time_capsule_media")){assert(history_opens==1&&!loads&&!system_launches&&museum_article_frames&&museum_gallery_frames&&museum_zoom_frames&&museum_video_frames);puts("TIME_CAPSULE_MEDIA article gallery zoom video unavailable verified");}
 if(mode("time_capsule_controller")){assert(history_opens==1&&!loads&&!system_launches&&museum_room_focus_frames&&museum_repeat_max>=3&&museum_article_frames&&museum_gallery_frames&&museum_zoom_frames&&museum_pan_frames&&museum_missing_frames&&museum_video_frames&&museum_pointer_frames>10);printf("TIME_CAPSULE_CONTROLLER analog repeat=%u pointer-active=%u gallery pan=%u missing=%u\n",museum_repeat_max,museum_pointer_frames,museum_pan_frames,museum_missing_frames);}
 if(mode("idle_artwork")){unsigned wakes=atomic_load(&icon_periodic_wakes);printf("ICON idle poll calls=%u\n",wakes);if(!getenv("PLZ_EXPECT_POLL"))assert(wakes==0);}
#ifdef PLZ_PROGRESS_TRACE
 if(mode("icon")||mode("brerun_cancel")||mode("rom_home_launch")||mode("card_present")){
  assert(mode("icon")?fallback_nro>0:mode("brerun_cancel")?fallback_nup>0:mode("rom_home_launch")?fallback_rom>0:fallback_title>0);
  printf("FALLBACK typed native rows NRO=%u TITLE=%u NUP=%u ROM=%u\n",fallback_nro,fallback_title,fallback_nup,fallback_rom);
 }
 if(inventory_dialog_mode()){assert(inventory_dialog_frames>=2&&inventory_titles==inventory_dialog_frames&&inventory_reasons==inventory_dialog_frames&&inventory_postdismiss_frames&&!loads&&!system_launches);printf("INVENTORY_NOTICE reason frames=%u selected after dismissal=%u\n",inventory_dialog_frames,inventory_postdismiss_frames);}
 if(mode("progress_status")){assert(progress_frames&&progress_art_frames&&progress_scan_frames);printf("PROGRESS measured frames=%u art=%u scan=%u, action path immediate\n",progress_frames,progress_art_frames,progress_scan_frames);}
#endif
 if(mode("vapp_toolbar_open")){assert(virtual_history_frames&&history_opens==1&&!loads&&!system_launches);puts("VAPP toolbar history opened");}
 if(mode("vapp_music_toolbar_open")){assert(virtual_music_frames&&!loads&&!system_launches);puts("VAPP toolbar music opened");}
 if(mode("vapp_library")||mode("vapp_resume")){assert(virtual_music_frames&&virtual_history_frames&&history_opens==1&&!loads&&!system_launches);printf("VAPPS real Music frames=%u History frames=%u\n",virtual_music_frames,virtual_history_frames);}
 if(mode("vapp_org_move")){assert(org_music_in_folder&&org_root_restored&&org_folder_count_frames&&virtual_music_frames&&!loads&&!system_launches);puts("VAPP_ORG actual mixed folder move/open/back");}
 if(mode("vapp_org_resume")){assert(org_music_in_folder&&org_music_root_first&&!loads&&!system_launches);puts("VAPP_ORG exact folder restart and remove");}
 if(mode("vapp_org_favourites")){assert(org_music_in_favourites&&virtual_music_frames&&!loads&&!system_launches);puts("VAPP_ORG real favourite entry");}
 if(mode("vapp_org_delete")){assert(org_music_root_first&&!loads&&!system_launches);puts("VAPP_ORG ordinary folder delete returns built-in to Home");}
 if(mode("vapp_shop_library")||mode("vapp_shop_resume")){assert(store_compat_seen==31u&&store_touch_sent&&store_mouse_sent&&store_app_frames>=7&&store_hpak_frames>=3&&store_search_frames>=2&&store_category_frames&&store_detail_frames&&store_independent_detail_frames&&store_page_frames&&studio_frames>=1&&!loads&&!system_launches);if(mode("vapp_shop_library"))assert(studio_grid_frames);puts("VAPP_SHOP real independent/local catalog and Theme Studio");}
 if(mode("vapp_store_toolbar_open")||mode("vapp_search_store")){assert(store_app_frames&&!loads&&!system_launches);puts("VAPP Store read-only opened");}
 if(mode("vapp_studio_toolbar_open")||mode("vapp_search_studio")){assert(studio_frames&&!loads&&!system_launches);puts("VAPP Theme Studio opened");}
 if(home_options_mode()){assert(home_options_armed&&home_options_canceled&&home_options_picked);puts("HOME_OPTIONS default pointer target/cancel verified");}
 if(org_pointer_mode()){assert(org_pointer_page2&&org_pointer_back_page&&org_pointer_ab&&org_pointer_bs&&org_pointer_cancel&&org_pointer_created&&org_pointer_actions&&org_pointer_names&&!loads&&!system_launches);puts("ORG_POINTER pages keyboard backspace cancel create verified");}
 if(rgb_mode()){assert(rgb_frames&&rgb_exact_frames>=2&&rgb_reset_frames&&rgb_home_frames&&touch_pressed_frames>=10&&!rescan_requests&&!loads&&!system_launches);printf("RGB_POINTER exact=%u reset=%u home=%u press=%u\n",rgb_exact_frames,rgb_reset_frames,rgb_home_frames,touch_pressed_frames);}
 if(wallpaper_mode()){wall_assert();assert(!rescan_requests&&!loads&&!system_launches);}
 if(preset_mode()){assert(studio_frames&&studio_palette_frames&&studio_dark_preview&&preset_preview_frames&&!rescan_requests&&!loads&&!system_launches);puts("STUDIO_PRESET verified");}
 if(mode("studio_palette_cancel")||mode("studio_palette_apply")||mode("studio_palette_touch")){assert(studio_frames&&studio_palette_frames>=3&&studio_dark_preview&&!rescan_requests&&!loads&&!system_launches);printf("STUDIO_PALETTE previews=%u dark=%u touch=%u\n",studio_palette_frames,studio_dark_preview,studio_touch_stage);if(mode("studio_palette_touch"))assert(studio_touch_stage==2);}
 if(mode("vapp_search_monitor")){assert(monitor_app_frames&&!loads&&!system_launches);puts("VAPP search monitor opened");}
 if(mode("vapp_search_files")){assert(file_app_frames&&file_search_frames&&file_query_frames&&file_filtered_frames&&file_sorted_frames&&file_info_frames&&file_root_frames&&!loads&&!system_launches);puts("VAPP search files opened; filename, filter, sort, metadata and root verified");}
 if(mode("vapp_tools_library")||mode("vapp_tools_resume")){assert(file_app_frames>=5&&file_info_frames>=4&&monitor_app_frames>=6&&monitor_history_frames&&(monitor_pages&(1u<<6))&&!loads&&!system_launches);printf("VAPP_TOOLS real read-only file=%u details=%u monitor=%u pages=%x\n",file_app_frames,file_info_frames,monitor_app_frames,monitor_pages);}
 if(mode("vapp_files_toolbar_open")){assert(file_app_frames&&!loads&&!system_launches);puts("VAPP File Manager toolbar opened");}
 if(monitor_pointer_mode()){assert(monitor_app_frames&&monitor_report_frames&&monitor_startup_frames&&!loads&&!system_launches);puts("MONITOR_REPORT pointer export verified");}if(mode("vapp_monitor_toolbar_open")){assert(monitor_app_frames&&!loads&&!system_launches);puts("VAPP System Monitor toolbar opened");}
 if(mode("rom_virtual_home")){assert(emu_home_frames&&emu_grid_frames&&!loads&&!system_launches);printf("VIRTUAL HOME folder frames=%u grid frames=%u\n",emu_home_frames,emu_grid_frames);}
 if(mode("rom_category_pin")){assert(rom_category_step==8&&rom_category_touch_sent&&rom_category_nes&&rom_category_snes&&!loads&&!system_launches);puts("ROM_CATEGORY controller/touch multiselect pins verified");}
 if(mode("rom_sort_browse")){assert(rom_sort_step==11&&rom_sort_touch_sent&&rom_sort_mouse_step>=3&&rom_sort_alpha&&rom_browse_count==9&&!loads&&!system_launches);puts("ROM_SORT controller/touch/mouse retained selection and category verified");}
 if(mode("rom_category_resume")){assert(rom_category_step==6&&rom_category_mouse_step==5&&rom_category_nes&&rom_category_snes&&rom_browse_count==9&&!loads&&!system_launches);puts("ROM_CATEGORY restart and mouse unpin/pin verified");}
 if(mode("rom_console_resume")){assert(rom_grid_step==6&&rom_console_frames&&rom_console_mouse_step==5&&rom_browse_count==9&&!loads&&!system_launches);puts("ROM_CONSOLE restart restores NES library; mouse remember/forget verified");}
 if(mode("rom_grid_browse")){assert(rom_grid_step==15&&rom_grid_frames>=4&&rom_list_frames>=2&&rom_grid_touch_landed&&rom_console_touch_sent&&rom_console_frames>=2&&!loads&&!system_launches);puts("ROM_GRID controller and touch browsing verified");puts("ROM_CONSOLE remember controller/touch verified");}
 if(touch_test_mode()||mouse_search_mode()){assert(touch_pressed_frames);if(mode("touch"))assert(loads==1);else if(search_open_mode())assert(search_touch_selected&&search_touch_accept&&loads==1);else if(search_controls_mode())assert(search_next_frames&&search_prev_frames&&search_back_frames&&!loads&&!system_launches);else if(mode("touch_music")||mode("touch_folder")||mode("touch_library"))assert(virtual_music_frames&&!loads&&!system_launches);else assert(!loads&&!system_launches);printf("TOUCH verified press=%u release=%u\n",touch_pressed_frames,touch_released_frames);}
 if(mode("touch_library")){assert(library_all_frames&&library_music_taps==1&&library_arrow_taps==library_page_changes&&!library_page_pending&&virtual_music_frames&&!loads&&!system_launches);printf("TOUCH_LIBRARY All frames=%u page taps=%u Music taps=%u\n",library_all_frames,library_arrow_taps,library_music_taps);}
 if(mode("touch_music_import")){printf("MUSIC_IMPORT_TOUCH review=%u saved=%u playing=%u pcm=%d gain-sample=%u\n",import_review_frames,import_result_frames,import_play_frames,atomic_load(&import_pcm_verified),atomic_load(&import_expected_pcm));fflush(stdout);assert(import_review_frames&&import_result_frames&&import_play_frames&&atomic_load(&import_pcm_verified)&&!loads&&!system_launches);}
 if(mode("touch_music")){assert(music_search_keyboard_frames&&music_search_query_frames&&music_search_closed_frames&&music_sort_modes==15&&!loads&&!system_launches);printf("MUSIC_SEARCH_TOUCH keyboard=%u query=%u closed=%u sort=%u\n",music_search_keyboard_frames,music_search_query_frames,music_search_closed_frames,music_sort_modes);}
 if(mode("mouse_scroll")){assert(mouse_page_frames&&!loads&&!system_launches);puts("MOUSE scroll actual page changed");}
 if(mode("mouse")||mode("joymouse")){assert(touch_pressed_frames&&loads==1);puts("POINTER hover and click verified");}
 if(typed_drag_mode()){assert(typed_drag_confirm&&typed_drag_held&&!loads&&!system_launches);puts("VAPP_DRAG actual typed lift and confirmation");}
 if(mode("direct_hold")||mode("direct_cancel")||mode("direct_undo")||mode("folder_out")||mode("folder_out_cancel")||mode("folder_out_undo")){assert(drag_lift_frames&&!loads&&!system_launches);printf("DRAG_LIFT actual painter held frames=%u\n",drag_lift_frames);}
 printf("HOST_GRAPHICS_CLOSE begins=%u ends=%u loads=%u system=%u\n",begins,ends,loads,system_launches);
 if(card_mode()){
  assert(card_queries>=2);
  if(mode("card_present")||mode("card_retry"))assert(system_launches==1);
  else assert(system_launches==0&&card_dialog_frames>=1);
  if(mode("card_retry"))assert(card_dialog_frames>=1);
  printf("CARTRIDGE queries=%u dialog_frames=%u system=%u\n",card_queries,card_dialog_frames,system_launches);
 }
 if(mode("rom_gc_applet")||mode("rom_psp_applet"))assert(standalone_mode_queries>0&&loads==0&&system_launches==0);
 if(local_update_mode())assert(loads==0&&system_launches==0);
 if(stream_mode()){assert(handoff_attempts==(mode("stream_launch")||mode("stream_rejected")?1u:0u));assert(loads==(mode("stream_launch")?1u:0u));printf("STREAM verified handoff attempts=%u loads=%u\n",handoff_attempts,loads);}
 if(mode("browser"))assert(browser_accepts>=1&&browser_backs>=2&&loads==0&&system_launches==0);
 if(mode("browser_selected")){assert(browser_accepts>=2&&selected_refresh_requests==1&&!loads&&!system_launches);assert(selected_browser_busy&&selected_browser_done&&selected_browser_delay_verified());printf("SELECTED_NRO explicit browser refresh accepted and completed; delayed workers=%u\n",atomic_load(&selected_browser_delayed_workers));}
 if(mode("search")){
  assert(search_accept_frame==17+search_nav_moves+search_wait_frames&&search_accept_frame>0);
  assert(search_nav_moves==search_nav_verified&&!search_nav_pending&&search_route_ready&&search_exact_selected);
  assert(begins+1==search_accept_frame&&begins==ends&&handoff_attempts==1&&loads==1&&!system_launches);
  printf("SEARCH_ROUTE exact query T; accept=%u moves=%u verified=%u waits=%u\n",search_accept_frame,search_nav_moves,search_nav_verified,search_wait_frames);
 }
 if(mode("launch_rejected"))assert(handoff_attempts==1&&loads==0);
 if(mode("system"))assert(storage_reads==6&&sd_opens==3&&sd_closes==3&&sd_reads==6&&fs_inits==3&&fs_exits==3);
 if(mode("album_player")){assert(album_red&&album_green&&album_green_playing&&album_exit_clear&&loads==0);printf("ALBUM_ART actual selected and playing cover pixels; exit clear\n");}
 if(mode("local_player")||mode("local_playlist")){assert(audio_started&&audio_stopped&&audio_local);printf("LOCAL_PLAYER actual PCM observed\n");}
 if(mode("audio"))assert(audio_started&&audio_stopped&&audio_nonzero&&audio_submitted>=3);
 if(hot_mode()){
  assert(!home_held&&!sleep_held&&!loads);
  assert(reload_requests==(mode("hotcancel")||mode("hotunsupported")?0:1));
  assert(__nx_applet_exit_mode==(mode("hotok")||mode("hotpartial")||mode("hotstuck")?1u:0u));
  if(mode("hotok")||mode("hotpartial"))assert(old_polls>=2&&new_polls==1);
  printf("HOT_RELOAD requests=%u home_exit=%u\n",reload_requests,__nx_applet_exit_mode);
 }
 if(mode("icon"))assert(icon_drawn);
 if(mode("background"))assert(background_drawn&&background_changed);
 if(mode("theme_assets_touch")){assert(theme_preview_ready&&theme_preview_cleared&&!rescan_requests&&!loads);puts("THEME_ASSETS actual preview ready and cleared after corrupt reload");}
 if(mode("background")||mode("themegrid")||mode("theme_custom")||mode("lr_pages")||mode("updates"))assert(rescan_requests==0);
 if(mode("customicon"))assert(custom_icon_drawn);
 if(mode("artwork_info")||mode("artwork_corrupt")){assert(atomic_load(&artwork_audits)>=2&&!loads&&!system_launches);if(mode("artwork_info"))assert(artwork_decoded_frames);else assert(artwork_corrupt_frames);printf("ARTWORK_INFO worker audits=%u valid=%u corrupt=%u\n",atomic_load(&artwork_audits),artwork_decoded_frames,artwork_corrupt_frames);}
 free(f->pixels);f->ready=false;
}
void padConfigureInput(unsigned n,unsigned styles){assert(n==1&&styles==HidNpadStyleSet_NpadStandard);}
void padInitializeDefault(PadState*p){p->frame=0;}
void padUpdate(PadState*p){p->frame++;}
u64 padGetButtons(const PadState*p){if(typed_drag_mode()&&!mode("vapp_drag_touch")&&!mode("vapp_drag_mouse")&&typed_drag_phase>=1&&typed_drag_phase<=2)return HidNpadButton_A;if(mode("time_capsule_controller")&&p->frame>=11&&p->frame<=13)return HidNpadButton_StickLDown;if(((mode("vapp_controller_library")||mode("vapp_controller_resume"))&&virtual_ui_step==5)||(mode("controller_status")&&p->frame==19))return HidNpadButton_Plus|HidNpadButton_Minus;if((mode("direct_hold")||mode("direct_cancel")||mode("direct_undo")||mode("folder_out_cancel")||mode("folder_out")||mode("folder_out_undo"))&&p->frame>=7&&p->frame<=10)return HidNpadButton_A;return mode("recovery")&&p->frame==1?HidNpadButton_L|HidNpadButton_R:0;}
/* One raw key per synthetic frame; '<'/'>' are L/R, l/r are D-pad. */
static bool rom_mode(void){const char*m=getenv("PLZ_GRAPHICS_TEST");return m&&!strncmp(m,"rom_",4);}
static const char*script(void){
 if(mode("time_capsule"))return "PUADAABBBB";
 if(mode("time_capsule_media"))return "PUADAAA>Ar>BBB";
 if(mode("time_capsule_controller"))return "PUADAkjrlAm..iiA>Akizq>BBBBB";
 if(mode("time_capsule_timeline"))return "PUADA+r.r>YA.B.B.B...";
 if(mode("overlay_save"))return "PUUADDDArDrDrDlABB";
 if(mode("overlay_cancel"))return "PUUADDDAXBBB";
 if(mode("overlay_defaults"))return "PUUADDDAXABB";
 if(mode("rom_gc_link"))return ".......DAUA..........AADA................";
 if(mode("rom_gc_launch")||mode("rom_gc_bad_hash")||mode("rom_gc_changed")||mode("rom_gc_missing")||mode("rom_gc_applet")||mode("rom_gc_content_changed"))return ".......DAUA..........AAA................";
 if(mode("rom_3ds_disabled")||mode("rom_ps2_disabled"))return ".......DAUA..........AAA................";
 if(mode("rom_psp_link"))return ".......DAUA..........AADA................";
 if(mode("rom_psp_launch")||mode("rom_psp_bad_hash")||mode("rom_psp_changed")||mode("rom_psp_missing")||mode("rom_psp_applet")||mode("rom_psp_content_changed"))return ".......DAUA..........AAA................";
 if(mode("rom_missing")||mode("rom_bad_hash"))return ".......DAUA..........AYzAA...............";
 if(mode("rom_link"))return ".......DAUA..........AADDA................";
 if(mode("rom_launch")||mode("rom_changed")||mode("rom_content_changed"))return ".......DAUA..........AAA................";
 if(mode("rom_cancel"))return ".......DAUA..........AAB................";
 if(mode("rom_touch_guard")||mode("rom_touch_launch"))return ".......DAUA..........AA................";
 if(mode("rom_home_launch")||mode("rom_home_changed")||mode("rom_home_missing")||mode("rom_home_stale"))return ".......A...................A................";
 if(mode("rom_home_unpin"))return ".......YDA................";
 if(mode("rom_reindex"))return ".......DAUA..........A+................";
 if(mode("rom_repin"))return ".......DAUA..........Az................";
 if(mode("rom_search"))return ".......DAUA..........XA+Yz................";
 if(mode("rom_toolbar_assign"))return "PDDDDDDDDAAA>DDDA";
 if(mode("vapp_steam_toolbar_assign"))return "PDDDDDDDDAAA>>DDDDA";
 if(mode("vapp_steam_toolbar_open"))return ".......DA....B";
 if(mode("vapp_pc_toolbar_assign"))return "PDDDDDDDDAAA>>DDDA";
 if(mode("vapp_pc_toolbar_open"))return ".......DA....B";
 if(mode("vapp_addons_toolbar_assign"))return "PDDDDDDDDAAA>>DDA";
 if(mode("vapp_addons_toolbar_open"))return ".......DA....B";
 if(mode("vapp_updates_toolbar_assign"))return "PDDDDDDDDAAA>>DA";
 if(mode("vapp_updates_toolbar_open"))return ".......DA....B";
 if(mode("vapp_controller_toolbar_assign"))return "PDDDDDDDDAAA>>A";
 if(mode("vapp_controller_toolbar_open"))return ".......DA....B";
 if(mode("vapp_store_toolbar_assign"))return "PDDDDDDDDAAA>DDDDDDDA";
 if(mode("vapp_store_toolbar_open"))return ".......DA....B";
 if(mode("vapp_files_toolbar_assign"))return "PDDDDDDDDAAA>DDDDDA";
 if(mode("vapp_monitor_toolbar_assign"))return "PDDDDDDDDAAA>DDDDDDA";
 if(mode("vapp_files_toolbar_open")||mode("vapp_monitor_toolbar_open"))return ".......DA....B";
 if(mode("vapp_toolbar_assign"))return "PDDDDDDDDAAA>DDDDA";
 if(mode("vapp_music_toolbar_assign"))return "PDDDDDDDDAAA> DDA";
 if(mode("vapp_toolbar_open")||mode("vapp_music_toolbar_open"))return ".......DA....B";
 if(mode("rom_toolbar_open"))return ".......DA..........AYz................";

 if(mode("stream_cancel"))return "PUUAUUUUA...............ABB";
 if(mode("stream_cancel_verify"))return "PUUAUUUUA...............A..ABB";
 if(stream_mode())return "PUUAUUUUA...............A..A";


 if(mode("runtime_doom_open")||mode("runtime_doom_changed"))return "PUUAUUADDDDDDDDAA.......A...........";
 if(mode("runtime_doom_bad_hash")||mode("runtime_doom_bad_wad")||mode("runtime_doom_aux"))return "PUUAUUADDDDDDDDAA...................";
 if(mode("runtime_catalog"))return "PUUAUUAXAA............A.BB>DA.B rA.BB........";
 if(mode("runtime_open")||mode("runtime_changed"))return "PUUAUUAAA.......A...........";
 if(mode("runtime_missing"))return "PUUAUUAAA...............";
 if(mode("runtime_cancel"))return "PUUAUUAAA.......B...........";
 if(mode("toolbar_assign_kaihen"))return "PDDDDDDDDAAA>DA";
 if(mode("toolbar_kaihen"))return ".......DA";
 if(mode("settings_kaihen"))return "PDDDDDDDA";
 if(mode("controller_status"))return "PDDDDDDDDDA DDAAB<.C>>X<BBB";
 if(mode("settings_diagnostics"))return "PDDDDDDDDDAAX";
 if(mode("toolbar_assign_app"))return "PDDDDDDDDAADAA";
 if(mode("toolbar_launch")||mode("toolbar_custom_launch"))return ".......DA";
 if(mode("brerun_cancel"))return ".......YDAABB";
 if(mode("brerun_remove"))return ".......YUAA";
 if(mode("brerun_link"))return ".......YDAAA";
 if(mode("brerun_changed")||mode("brerun_missing")||mode("brerun_unlinked"))return ".......A.B.A.B";
 if(mode("brerun_launch"))return ".......A";
 if(mode("tutorial"))return "B";
 if(mode("tutorial_reopen"))return "PUAAX";
 if(mode("preview_demo"))return "..........PAD";
 if(mode("theme_ds_restore"))return "PADDDAB";
 if(mode("theme_assets_touch"))return "PDA...........";
 if(mode("themegrid"))return "PADAB";
 if(mode("theme_custom"))return "PAUAB";
 if(local_update_mode())return mode("local_update_cancel")?"PUUAAAA..........B..........":mode("local_update_probe_cancel")?"PUUAAAAB....................":"PUUAAAA..........A..........";
 if(mode("store_ui"))return "PUUAUUUA";
 if(mode("cancel"))return "PAXrBBBP UUAUA";
 if(mode("background"))return "......PADDAB";
 if(mode("normal"))return "PAXrABBP UUAUA";
 if(mode("updates"))return "PADDDABPUUAADXB UA";
 if(mode("library"))return "......X";
 if(mode("org"))return "......YAA+YDA DA";
 if(mode("artwork_info")||mode("artwork_corrupt"))return "......YDDDDDA........X........B";
 if(mode("folder_back"))return "......ABAA";
 if(mode("multi_move"))return "......DYUAArAYDA";
 if(mode("launch")||mode("launch_rejected")||mode("folder_resume")||mode("search_resume")||mode("nav_resume")||mode("installed_resume"))return ".......A";
 if(mode("installed"))return "......UAA";
 if(mode("card_missing")||mode("card_wrong")||mode("card_unknown")||mode("card_history"))return "......UAAABA";
 if(mode("card_present"))return "......UAA";
 if(mode("card_retry"))return "......UAA..A.A";
 if(mode("system"))return "PUUUA XBBPUUAUA";
 if(mode("browser"))return "PUUUAY..A..ABBB";
 if(mode("browser_selected"))return "PUUUAY..A..A.X.....BBB";
 if(mode("folder_out_cancel"))return "......A.Y..B";
 if(mode("folder_out"))return "......A.Y..A";
 if(mode("folder_out_undo"))return "......A.Y..AYDDDDA";
 if(mode("direct_hold"))return "......A.r..A";
 if(mode("direct_cancel"))return "......A.r..B";
 if(mode("direct_undo"))return "......A.r..AYDDDA";
 if(mode("placement"))return "......YUUUUADDDAA>AABB";
 if(mode("placement_resume"))return ".......A";
 if(mode("diagnostics"))return "PUUAUU UUUAXXBB";
 if(mode("audio"))return "PDDDDA DrAB BPUUAUA";
 if(mode("local_playlist"))return "PDDDDA DDDDA...............rDDDDA..........UUUUUA..........lA..........BBB";
 if(mode("album_player"))return "PDDDDA DDDDA..............................D......................U..............A...............rrrA............................B.............";
 if(mode("local_player"))return "PDDDDA DDDDA...............A......rA......A...DDDA...BBB";
 if(mode("layout"))return "PDDA rDrABPUUAUA";
 if(mode("access")||mode("access_restart"))return "PDDDDDA rAB";
 if(mode("appearance_reset"))return "PXAB";
 if(mode("theme_reset"))return "PDXAB";
 if(mode("layout_reset"))return "PDDXAB";
 if(mode("audio_reset"))return "PDDDDXAB";
 if(mode("access_reset_cancel"))return "PDDDDDXBB";
 if(mode("access_reset"))return "PDDDDDXAB";
 if(mode("controls_reset"))return "PDDDDDDXAB";
 if(mode("controls"))return "PDDDDDDA rAB";
 if(mode("controls_restart"))return "......Aq";
 if(mode("search"))return "......MDDrrrrrAYA";
 if(mode("lr_pages"))return "......><";
 if(mode("ds_pages"))return "......>>A";
 if(mode("dock"))return "...DADABB";
 if(mode("dock_focus_motion"))return "...D.r.rAADAB";
 if(mode("progress_status"))return "......DrrAADAB";
 if(mode("recovery"))return "........P";
 return "";
}
static u64 key(char k){
 switch(k){case 'A':return HidNpadButton_A;case 'B':return HidNpadButton_B;case 'X':return HidNpadButton_X;case 'Y':return HidNpadButton_Y;
 case 'P':case '+':return HidNpadButton_Plus;case 'M':return HidNpadButton_Minus;case 'U':return HidNpadButton_Up;case 'D':return HidNpadButton_Down;
 case 'j':return HidNpadButton_StickLLeft;case 'k':return HidNpadButton_StickLRight;case 'i':return HidNpadButton_StickLUp;case 'm':return HidNpadButton_StickLDown;case 'l':return HidNpadButton_Left;case 'r':return HidNpadButton_Right;case '<':return HidNpadButton_L;case '>':return HidNpadButton_R;case 'q':return HidNpadButton_ZL;case 'z':return HidNpadButton_ZR;default:return 0;}
}
static u64 script_key(const char*s,unsigned frame){for(;*s;s++){if(*s==' ')continue;if(!--frame)return key(*s);}return 0;}
static bool virtual_pin_confirm_pending;
static u64 virtual_pin_command(bool pin){if(!pin)return 0;virtual_pin_confirm_pending=true;return HidNpadButton_Y;}
u64 padGetButtonsDown(PadState*p){
 if(mode("frontend_v2_home")){
  if(p->frame<6||!v2_catalog)return 0;
  if(v2_step==0){if(!v2_spotify_selected)return v2_spotify_direction;v2_step=1;return HidNpadButton_A;}
  if(v2_step==1&&v2_spotify_frames>=2){v2_step=2;return HidNpadButton_B;}
  if(v2_step==3){if(!v2_discord_selected)return v2_discord_direction;v2_step=4;return HidNpadButton_A;}
  if(v2_step==4&&v2_discord_frames>=2){v2_step=5;return HidNpadButton_B;}
  return 0;
 }
 if(group_route_mode()){
  /* Local player is now the independent Audio management screen, not a Home app. */
  if(p->frame<=17)return script_key("......PDDDDADDDDA",p->frame);
  if(group_step==0&&virtual_music_frames)group_step=1;
  switch(group_step){
  case 0:return 0;
  case 1:if(!group_ready)return 0;group_step++;return HidNpadButton_A;
  case 2:if(!group_playing)return 0;group_step++;return HidNpadButton_Left;
  case 3:group_step++;return HidNpadButton_A;
  case 4:if(!group_picker_seen)return 0;group_step++;return HidNpadButton_A;
  case 5:if(group_current!=PLZ_GROUP_ARTIST||group_count!=3)return 0;group_step++;return HidNpadButton_Left;
  case 6:group_step++;return HidNpadButton_A;
  case 7:if(!group_picker_seen)return 0;group_step++;return HidNpadButton_Down;
  case 8:group_step++;return HidNpadButton_A;
  case 9:if(group_current!=PLZ_GROUP_ALBUM||group_count!=2)return 0;group_step++;return 0;
  case 10:if(group_pointer_step==4&&group_current==PLZ_GROUP_ARTIST&&group_count==3){group_done=true;group_step++;return HidNpadButton_B;}return 0;
  default:return 0;
  }
 }
 if(account_route_mode()){
  bool steam=mode("account_steam_route");if(steam&&p->frame<=10)return script_key("......DADA",p->frame);
  if(!steam&&p->frame<=17)return script_key("......PDDDDADDDDA",p->frame);
  if(!steam&&account_ctrl_step==0&&virtual_music_frames)account_ctrl_step=1;
  switch(account_ctrl_step){
  case 0:if(!steam||!steam_selected)return steam?steam_direction:0;account_ctrl_step++;return HidNpadButton_A;
  case 1:if(steam?!steam_intro_frames:!account_ready)return 0;account_ctrl_step++;return steam?HidNpadButton_X:HidNpadButton_A;
  case 2:if(steam?!account_ready:!account_playing)return 0;account_ctrl_step++;return HidNpadButton_Right;
  case 3:if(steam){account_ctrl_step=8;return HidNpadButton_Plus;}account_ctrl_step++;return HidNpadButton_Down;
  case 4:case 5:case 6:case 7:account_ctrl_step++;return HidNpadButton_Down;
  case 8:if(!steam){account_ctrl_step++;return HidNpadButton_A;}if(!account_visible)return 0;account_ctrl_step=10;return HidNpadButton_B;
  case 9:if(!account_visible)return 0;account_ctrl_step++;return HidNpadButton_B;
  case 10:if(account_cycles==3&&account_pointer_phase==4){account_ctrl_step++;account_done=true;return HidNpadButton_B;}return 0;
  default:return 0;
  }
 }
 if(monitor_pointer_mode()||org_pointer_mode()||rgb_mode()||touch_test_mode()||mouse_search_mode()||mode("mouse_scroll"))return 0;
 if(typed_drag_mode()){
  if(p->frame<7||mode("vapp_drag_touch")||mode("vapp_drag_mouse"))return 0;
  switch(typed_drag_phase){
  case 0:if(mode("vapp_drag_out")&&!org_music_in_folder){if(!org_folder_selected)return org_folder_direction;return HidNpadButton_A;}if(!music_selected)return music_direction;typed_drag_phase=1;return HidNpadButton_A;
  case 1:if(!typed_drag_held)return 0;typed_drag_phase=2;if(mode("vapp_drag_out"))return HidNpadButton_Y;return org_folder_direction;
  case 2:if(!mode("vapp_drag_out")&&!org_folder_selected)return org_folder_direction;typed_drag_phase=3;return 0;
  case 3:if(!typed_drag_confirm)return 0;typed_drag_phase=4;return mode("vapp_drag_cancel")?HidNpadButton_B:mode("vapp_drag_out")?HidNpadButton_A:HidNpadButton_X;
  case 4:if(!mode("vapp_drag_undo"))return 0;{PlzVirtualOrganization o;assert(plz_virtual_org_load("sdmc:/switch/Plaza-NX2/config",&o)==PLZ_CONFIG_OK&&plz_virtual_org_folder(&o,PLZ_VAPP_MUSIC)==1&&plz_virtual_org_favourite(&o,PLZ_VAPP_MUSIC)&&!(o.home&plz_virtual_app_home_bit(PLZ_VAPP_MUSIC)));}typed_drag_phase++;return HidNpadButton_Y;
  case 5:case 6:case 7:typed_drag_phase++;return HidNpadButton_Down;
  case 8:typed_drag_phase++;return HidNpadButton_A;
  default:return 0;}
 }

 if(virtual_pin_confirm_pending){virtual_pin_confirm_pending=false;return HidNpadButton_A;}

 if(mode("browser_selected")){
  if(p->frame<=6)return script_key("PUUUAY",p->frame);
  switch(selected_browser_step){
   case 0:case 1:
    if(!selected_browser_row)return 0;
    if(selected_browser_direction)return selected_browser_direction;
    selected_browser_step++;selected_browser_row=false;return HidNpadButton_A;
   case 2:
    if(!selected_browser_info||!selected_browser_action)return 0;
    selected_browser_step++;selected_browser_requested=true;return HidNpadButton_X;
   case 3:if(!selected_browser_done)return 0;selected_browser_step++;return HidNpadButton_B;
   case 4:case 5:selected_browser_step++;return HidNpadButton_B;
   default:return 0;
  }
 }

 if(mode("search")&&p->frame>=17){
  assert(!search_accept_frame);
  if(!search_route_ready){search_wait_frames++;return 0;}
  if(search_exact_selected){assert(!search_nav_pending&&search_target_distance==0);search_accept_frame=p->frame;return HidNpadButton_A;}
  assert(search_exact_direction&&!search_nav_pending&&search_target_distance>0);
  search_nav_pending=true;search_distance_before=search_target_distance;search_nav_moves++;return search_exact_direction;
 }
 if(mode("vapp_org_move")){
  if(p->frame<=10)return script_key("......DADA",p->frame);
  switch(virtual_ui_step){
  case 0:if(!music_selected)return music_direction;virtual_ui_step++;return HidNpadButton_X;
  case 1:virtual_ui_step++;return HidNpadButton_Y;
  case 2:virtual_ui_step++;return HidNpadButton_Down;
  case 3:virtual_ui_step++;return HidNpadButton_A;
  case 4:virtual_ui_step++;return HidNpadButton_Down;
  case 5:virtual_ui_step++;return HidNpadButton_A;
  case 6:virtual_ui_step++;return HidNpadButton_B;
  case 7:if(!org_folder_selected)return org_folder_direction;virtual_ui_step++;return HidNpadButton_A;
  case 8:if(!org_music_in_folder||!music_selected)return music_direction;virtual_ui_step++;return HidNpadButton_A;
  case 9:if(!virtual_music_frames)return 0;virtual_ui_step++;return HidNpadButton_B;
  case 10:virtual_ui_step=13;return HidNpadButton_B;
  default:return 0;}
 }
 if(mode("vapp_org_resume")){
  if(p->frame<7)return 0;
  switch(virtual_ui_step){
  case 0:if(!org_music_in_folder||!music_selected)return 0;virtual_ui_step++;return HidNpadButton_Y;
  case 1:virtual_ui_step++;return HidNpadButton_Down;
  case 2:virtual_ui_step++;return HidNpadButton_Down;
  case 3:virtual_ui_step++;return HidNpadButton_A;
  case 4:virtual_ui_step++;return HidNpadButton_B;
  default:return 0;}
 }
 if(mode("vapp_org_favourites")){
  if(p->frame<7)return 0;
  if(!virtual_ui_step){if(!org_dock_active)return HidNpadButton_Down;if(!org_fav_dock)return HidNpadButton_Right;virtual_ui_step++;return HidNpadButton_A;}
  if(virtual_ui_step==1){if(!org_music_in_favourites||!music_selected)return music_direction;virtual_ui_step++;return HidNpadButton_A;}
  if(virtual_ui_step==2&&virtual_music_frames){virtual_ui_step++;return HidNpadButton_B;}return 0;
 }
 if(mode("vapp_org_delete")){
  if(p->frame<7)return 0;
  switch(virtual_ui_step){
  case 0:if(!music_selected)return music_direction;virtual_ui_step++;return HidNpadButton_Y;
  case 1:virtual_ui_step++;return HidNpadButton_Down;
  case 2:virtual_ui_step++;return HidNpadButton_A;
  case 3:virtual_ui_step++;return HidNpadButton_Down;
  case 4:virtual_ui_step++;return HidNpadButton_A;
  case 5:if(!org_folder_selected)return org_folder_direction;virtual_ui_step++;return HidNpadButton_Y;
  case 6:virtual_ui_step++;return HidNpadButton_Down;
  case 7:virtual_ui_step++;return HidNpadButton_Down;
  case 8:virtual_ui_step++;return HidNpadButton_A;
  case 9:virtual_ui_step++;return HidNpadButton_Down;
  case 10:virtual_ui_step++;return HidNpadButton_A;
  default:return 0;}
 }
 if(wallpaper_mode()){
  if(mode("wall_resume")||p->frame<7)return 0;
  if(!virtual_ui_step){if(!studio_toolbar_active)return HidNpadButton_Down;if(!studio_toolbar_selected)return HidNpadButton_Right;virtual_ui_step++;return HidNpadButton_A;}
  if(virtual_ui_step==1&&studio_frames){virtual_ui_step++;return HidNpadButton_R;}
  if(mode("wall_touch")||mode("wall_mouse"))return 0;
  if(virtual_ui_step==2&&studio_palette_frames){virtual_ui_step++;return HidNpadButton_Y;}
  if(virtual_ui_step==3){virtual_ui_step++;return HidNpadButton_Down;}
  if(virtual_ui_step==4&&wall_preview_frames){virtual_ui_step++;return mode("wall_cancel")?HidNpadButton_B:HidNpadButton_A;}
  if(virtual_ui_step==5&&!mode("wall_cancel")&&wall_applied_frames){virtual_ui_step++;return HidNpadButton_Down;}
  if(virtual_ui_step==6&&wall_invalid_frames){virtual_ui_step++;return HidNpadButton_A;}
  if(virtual_ui_step==7){virtual_ui_step++;return HidNpadButton_B;}
  return 0;
 }
 if(preset_mode()){
  if(p->frame<7)return 0;
  if(!virtual_ui_step){if(!studio_toolbar_active)return HidNpadButton_Down;if(!studio_toolbar_selected)return HidNpadButton_Right;virtual_ui_step++;return HidNpadButton_A;}
  if(virtual_ui_step==1&&studio_frames){virtual_ui_step++;return HidNpadButton_R;}
  if(mode("studio_preset_touch")||mode("studio_preset_mouse"))return 0;
  if(virtual_ui_step==2&&studio_palette_frames){virtual_ui_step++;return HidNpadButton_X;}
  if(virtual_ui_step==3){virtual_ui_step++;return HidNpadButton_Down;}
  if(virtual_ui_step==4){virtual_ui_step++;return HidNpadButton_Down;}
  if(virtual_ui_step==5&&studio_dark_preview){virtual_ui_step++;return HidNpadButton_A;}
  if(virtual_ui_step==6){virtual_ui_step++;preset_step=4;return HidNpadButton_Up;}
  if(virtual_ui_step==7&&preset_preview_frames){virtual_ui_step++;return mode("studio_preset_cancel")?HidNpadButton_B:HidNpadButton_A;}
  if(virtual_ui_step==8&&!mode("studio_preset_cancel")){virtual_ui_step++;return HidNpadButton_X;}
  return 0;
 }
 if(mode("studio_palette_cancel")||mode("studio_palette_apply")||mode("studio_palette_touch")){
  if(p->frame<7)return 0;
  if(!virtual_ui_step){if(!studio_toolbar_active)return HidNpadButton_Down;if(!studio_toolbar_selected)return HidNpadButton_Right;virtual_ui_step++;return HidNpadButton_A;}
  if(virtual_ui_step==1&&studio_frames){virtual_ui_step++;return HidNpadButton_R;}
  if(mode("studio_palette_touch")){
   if(studio_touch_stage==2&&p->frame>studio_touch_frame+4&&virtual_ui_step==2){virtual_ui_step++;return HidNpadButton_B;}
   if(virtual_ui_step==3&&p->frame>studio_touch_frame+6){virtual_ui_step++;return HidNpadButton_B;}
   return 0;
  }
  if(virtual_ui_step==2&&studio_palette_frames){virtual_ui_step++;return HidNpadButton_Down;}
  if(virtual_ui_step==3){virtual_ui_step++;return HidNpadButton_Down;}
  if(virtual_ui_step==4&&studio_dark_preview){virtual_ui_step++;return mode("studio_palette_cancel")?HidNpadButton_B:HidNpadButton_A;}
  if(virtual_ui_step==5){virtual_ui_step++;return mode("studio_palette_cancel")?HidNpadButton_B:HidNpadButton_B;}
  if(virtual_ui_step==6&&mode("studio_palette_apply")){virtual_ui_step++;return HidNpadButton_B;}
  return 0;
 }
 if(mode("vapp_studio_toolbar_open")){
  if(p->frame<7)return 0;
  if(!virtual_ui_step){if(!studio_toolbar_active)return HidNpadButton_Down;if(!studio_toolbar_selected)return HidNpadButton_Right;virtual_ui_step++;return HidNpadButton_A;}
  if(virtual_ui_step==1&&studio_frames){virtual_ui_step++;return HidNpadButton_B;}
  return 0;
 }
 if(mode("steam_missing")||mode("steam_snapshot")){
  if(p->frame<=12)return script_key("PUUAUUAX>DrA",p->frame);
  switch(virtual_ui_step){
  case 0:if(!pc_desktop_frames)return 0;virtual_ui_step++;return HidNpadButton_X;
  case 1:if(!steam_intro_frames)return 0;virtual_ui_step++;return HidNpadButton_X;
  case 2:if(mode("steam_missing")){if(!steam_missing_frames)return 0;virtual_ui_step=7;steam_closed_expected=true;return HidNpadButton_B;}
   if(!steam_grid_frames){return 0;}virtual_ui_step++;return HidNpadButton_Y;
  case 3:if(!steam_keyboard_frames)return 0;virtual_ui_step++;return HidNpadButton_A;
  case 4:if(!steam_query_frames)return 0;virtual_ui_step++;return HidNpadButton_B;
  case 5:virtual_ui_step++;return HidNpadButton_A;
  case 6:if(!steam_detail_frames)return 0;virtual_ui_step++;return HidNpadButton_B;
  case 7:if(mode("steam_missing")){if(!steam_return_frames)return 0;virtual_ui_step=9;return HidNpadButton_B;}
   steam_closed_expected=true;virtual_ui_step++;return HidNpadButton_B;
  case 8:if(!steam_return_frames)return 0;virtual_ui_step++;return HidNpadButton_B;
  default:return 0;}
 }
 if(mode("vapp_search_steam")){
  if(p->frame<=15)return script_key("......MDDrrrrAY",p->frame);
  if(!virtual_ui_step){if(!search_exact_selected)return search_exact_direction;virtual_ui_step++;return HidNpadButton_A;}
  if(virtual_ui_step==1&&steam_intro_frames){virtual_ui_step++;return HidNpadButton_B;}return 0;
 }
 if(mode("vapp_steam_library")||mode("vapp_steam_resume")){
  bool pin=mode("vapp_steam_library");if(pin&&p->frame<=10)return script_key("......DADA",p->frame);if(!pin&&p->frame<7)return 0;
  switch(virtual_ui_step){
  case 0:if(!steam_selected)return steam_direction;virtual_ui_step++;return virtual_pin_command(pin);
  case 1:virtual_ui_step++;return HidNpadButton_A;
  case 2:if(!steam_intro_frames)return 0;virtual_ui_step++;return HidNpadButton_X;
  case 3:if(!steam_grid_frames)return 0;virtual_ui_step++;return HidNpadButton_Y;
  case 4:if(!steam_keyboard_frames)return 0;virtual_ui_step++;return HidNpadButton_A;
  case 5:if(!steam_query_frames)return 0;virtual_ui_step++;return HidNpadButton_B;
  case 6:virtual_ui_step++;return HidNpadButton_A;
  case 7:if(!steam_detail_frames)return 0;virtual_ui_step++;return HidNpadButton_B;
  case 8:virtual_ui_step++;return HidNpadButton_B;
  default:return 0;}
 }
 if(mode("vapp_search_pc")){
  if(p->frame<=14)return script_key("......MDDrAY",p->frame);
  if(!virtual_ui_step){if(!search_exact_selected)return search_exact_direction;virtual_ui_step++;return HidNpadButton_A;}
  if(virtual_ui_step==1&&pc_grid_frames){virtual_ui_step++;return HidNpadButton_B;}return 0;
 }
 if(mode("vapp_pc_library")||mode("vapp_pc_resume")){
  bool pin=mode("vapp_pc_library");if(pin&&p->frame<=10)return script_key("......DADA",p->frame);if(!pin&&p->frame<7)return 0;
  switch(virtual_ui_step){
  case 0:if(!pc_selected)return pc_direction;virtual_ui_step++;return virtual_pin_command(pin);
  case 1:virtual_ui_step++;return HidNpadButton_A;
  case 2:if(!pc_grid_frames)return 0;virtual_ui_step++;return HidNpadButton_A;
  case 3:if(!pc_detail_frames)return 0;virtual_ui_step++;return HidNpadButton_A;
  case 4:if(!pc_review_frames)return 0;virtual_ui_step++;return HidNpadButton_A;
  case 5:if(pc_review_frames<2)return 0;virtual_ui_step++;return HidNpadButton_B;
  case 6:virtual_ui_step++;return HidNpadButton_B;
  case 7:virtual_ui_step++;return HidNpadButton_B;
  default:return 0;}
 }
 if(mode("vapp_search_addons")){
  if(p->frame<=10)return script_key("......MAY",p->frame);
  if(!virtual_ui_step){if(!search_exact_selected)return search_exact_direction;virtual_ui_step++;return HidNpadButton_A;}
  if(virtual_ui_step==1&&addon_app_frames){virtual_ui_step++;return HidNpadButton_B;}return 0;
 }
 if(mode("vapp_search_updates")||mode("vapp_search_controller")||mode("vapp_search_store")||mode("vapp_search_studio")){
  if(p->frame<=(mode("vapp_search_updates")?17u:mode("vapp_search_controller")?11u:15u))return script_key(mode("vapp_search_updates")?"......MDDrrrrrrAY":mode("vapp_search_controller")?"......MrrAY":"......MDDrrrrAY",p->frame);
  if(!virtual_ui_step){if(!search_exact_selected)return search_exact_direction;virtual_ui_step++;return HidNpadButton_A;}
  if(virtual_ui_step==1&&(store_app_frames||studio_frames||controller_roster_frames||update_app_frames)){virtual_ui_step++;return HidNpadButton_B;}
  return 0;
 }
 if(mode("vapp_addons_library")||mode("vapp_addons_resume")){
  bool pin=mode("vapp_addons_library");if(pin&&p->frame<=10)return script_key("......DADA",p->frame);if(!pin&&p->frame<7)return 0;
  switch(virtual_ui_step){
  case 0:if(!addon_selected)return addon_direction;virtual_ui_step++;return virtual_pin_command(pin);
  case 1:virtual_ui_step++;return HidNpadButton_A;
  case 2:if(!addon_ready)return 0;virtual_ui_step++;return HidNpadButton_R;
  case 3:if(!addon_inbox_frames)return 0;virtual_ui_step++;return HidNpadButton_B;
  default:return 0;}
 }
 if(mode("vapp_updates_library")||mode("vapp_updates_resume")){
  bool pin=mode("vapp_updates_library");if(pin&&p->frame<=10)return script_key("......DADA",p->frame);if(!pin&&p->frame<7)return 0;
  switch(virtual_ui_step){
  case 0:if(!updates_selected)return updates_direction;virtual_ui_step++;return virtual_pin_command(pin);
  case 1:virtual_ui_step++;return HidNpadButton_A;
  case 2:if(!update_app_frames)return 0;virtual_ui_step++;return HidNpadButton_A;
  case 3:if(!update_results)return 0;virtual_ui_step++;return HidNpadButton_B;
  default:return 0;}
 }
 if(mode("vapp_controller_library")||mode("vapp_controller_resume")){
  bool pin=mode("vapp_controller_library");if(pin&&p->frame<=10)return script_key("......DADA",p->frame);if(!pin&&p->frame<7)return 0;
  switch(virtual_ui_step){
  case 0:if(!controller_selected)return controller_direction;virtual_ui_step++;return virtual_pin_command(pin);
  case 1:virtual_ui_step++;return HidNpadButton_A;
  case 2:if(!controller_roster_frames)return 0;virtual_ui_step++;return HidNpadButton_A;
  case 3:if(!controller_test_frames)return 0;virtual_ui_step++;return HidNpadButton_B;
  case 4:if(controller_test_frames<2)return 0;virtual_ui_step++;return HidNpadButton_L;
  case 5:if(!controller_test_exited)return 0;virtual_ui_step++;return HidNpadButton_B;
  default:return 0;}
 }
 if(mode("vapp_shop_library")||mode("vapp_shop_resume")){
  bool pin=mode("vapp_shop_library");if(pin&&p->frame<=10)return script_key("......DADA",p->frame);if(!pin&&p->frame<7)return 0;
  switch(virtual_ui_step){
  case 0:if(!store_selected)return store_direction;virtual_ui_step++;return virtual_pin_command(pin);
  case 1:virtual_ui_step++;return HidNpadButton_A;
  case 2:if(!store_ready)return 0;virtual_ui_step++;return HidNpadButton_A;
  case 3:if(!store_independent_detail_frames)return 0;virtual_ui_step++;return HidNpadButton_B;
  case 4:virtual_ui_step++;return HidNpadButton_ZR;
  case 5:if(!store_page_frames)return 0;virtual_ui_step++;return HidNpadButton_ZL;
  case 6:virtual_ui_step++;return HidNpadButton_Y;
  case 7:virtual_ui_step++;return HidNpadButton_A;
  case 8:virtual_ui_step++;return HidNpadButton_B;
  case 9:virtual_ui_step++;return HidNpadButton_Minus;
  case 10:virtual_ui_step++;return HidNpadButton_R;
  case 11:if(!store_hpak_frames)return 0;virtual_ui_step++;store_compat_phase=1;return HidNpadButton_Plus;
  case 12:
   if(store_compat_phase==1){if(store_compat_seen&2u)store_compat_phase=2;return 0;}
   if(store_compat_phase==2){if(store_compat_seen&4u){store_compat_phase=3;return HidNpadButton_Plus;}return 0;}
   if(store_compat_phase==3){if(store_compat_seen&8u){store_compat_phase=4;return HidNpadButton_Plus;}return 0;}
   if(!(store_compat_seen&16u))return 0;
   assert(store_compat_seen==31u&&store_touch_sent&&store_mouse_sent);
   printf("STORE_COMPAT controller + touch + mouse rendered empty/one result; all restored\n");
   virtual_ui_step++;return HidNpadButton_A;
  case 13:if(store_detail_frames<=store_independent_detail_frames)return 0;virtual_ui_step++;return HidNpadButton_B;
  case 14:virtual_ui_step++;return HidNpadButton_B;
  case 15:if(!studio_selected)return studio_direction;virtual_ui_step++;return virtual_pin_command(pin);
  case 16:virtual_ui_step++;return HidNpadButton_A;
  case 17:if(!studio_frames)return 0;virtual_ui_step++;return pin?HidNpadButton_Down:HidNpadButton_B;
  case 18:if(pin&&!studio_grid_frames)return 0;virtual_ui_step++;return pin?HidNpadButton_A:0;
  case 19:virtual_ui_step++;return pin?HidNpadButton_B:0;
  default:return 0;}
 }
 if(mode("vapp_search_monitor")||mode("vapp_search_files")||workspace_test()){
  unsigned end=mode("vapp_search_monitor")?16u:14u;
  if(p->frame<=end)return script_key(mode("vapp_search_monitor")?"......MDDrrrrrAY":"......MrrrrrAY",p->frame);
  if(!virtual_ui_step){if(!search_exact_selected)return search_exact_direction;virtual_ui_step++;return HidNpadButton_A;}
  if(workspace_test()){
   if(workspace_pointer())return 0;
   if(workspace_rename_test()&&ws_renaming&&!ws_confirm&&!ws_draft[0]&&(ws_step==7||ws_step==11||ws_step==15)){
    size_t wanted=ws_step==7?1u:2u;if(ws_key<wanted)return HidNpadButton_Right;
   }else if(!workspace_rename_test()&&ws_step==15&&ws_edit&&!ws_confirm&&!ws_draft[0]&&ws_key!=36){
    if(ws_key/PLZ_BROWSER_KEY_COLS<36/PLZ_BROWSER_KEY_COLS)return HidNpadButton_Down;
    if(ws_key%PLZ_BROWSER_KEY_COLS<36%PLZ_BROWSER_KEY_COLS)return HidNpadButton_Right;
    assert(0);
   }
   switch(workspace_action()){case WS_OPEN:case WS_REVIEW:return HidNpadButton_Plus;case WS_CANCEL:return HidNpadButton_B;case WS_CONFIRM:case WS_TYPE_A:case WS_TYPE_DOT:case WS_TYPE_B:case WS_TYPE_C:return HidNpadButton_A;case WS_RENAME:return HidNpadButton_StickR;case WS_SELECT_A:return ws_a_direction;default:return 0;}
  }
  if(mode("vapp_search_files")){
   switch(virtual_ui_step){
   case 1:if(!file_app_frames)return 0;virtual_ui_step++;return HidNpadButton_Y;
   case 2:if(!file_search_frames)return 0;virtual_ui_step++;return HidNpadButton_A;
   case 3:virtual_ui_step++;return HidNpadButton_Plus;
   case 4:if(!file_query_frames)return 0;virtual_ui_step++;return HidNpadButton_Right;
   case 5:virtual_ui_step++;return HidNpadButton_Right;
   case 6:if(!file_filtered_frames)return 0;virtual_ui_step++;return HidNpadButton_ZR;
   case 7:if(!file_sorted_frames||!file_fixture_selected)return file_fixture_direction;virtual_ui_step++;return HidNpadButton_A;
   case 8:if(!file_info_frames)return 0;virtual_ui_step++;return HidNpadButton_B;
   case 9:virtual_ui_step++;return HidNpadButton_Minus;
   case 10:if(!file_root_frames)return 0;virtual_ui_step++;return HidNpadButton_B;
   default:return 0;}
  }
  if(virtual_ui_step==1&&monitor_app_frames){virtual_ui_step++;return HidNpadButton_B;}
  return 0;
 }
 if(mode("vapp_tools_library")||mode("vapp_tools_resume")){
  bool pin=mode("vapp_tools_library");
  if(pin&&p->frame<=10)return script_key("......DADA",p->frame);
  if(!pin&&p->frame<7)return 0;
  switch(virtual_ui_step){
  case 0:if(!file_selected)return file_direction;virtual_ui_step++;return virtual_pin_command(pin);
  case 1:virtual_ui_step++;return HidNpadButton_A;
  case 2:if(!file_fixture_selected)return file_fixture_direction;virtual_ui_step++;return HidNpadButton_A;
  case 3:if(!file_info_frames)return 0;virtual_ui_step++;return HidNpadButton_Y;
  case 4:virtual_ui_step++;return HidNpadButton_Plus;
  case 5:virtual_ui_step++;return HidNpadButton_X;
  case 6:virtual_ui_step++;return HidNpadButton_B;
  case 7:virtual_ui_step++;return HidNpadButton_B;
  case 8:if(!monitor_selected)return monitor_direction;virtual_ui_step++;return virtual_pin_command(pin);
  case 9:virtual_ui_step++;return HidNpadButton_A;
  case 10:if(!monitor_app_frames)return 0;virtual_ui_step++;return HidNpadButton_X;
  case 11:virtual_ui_step++;return HidNpadButton_A;
  case 12:virtual_ui_step++;return HidNpadButton_R;
  case 13:virtual_ui_step++;return HidNpadButton_R;
  case 14:virtual_ui_step++;return HidNpadButton_A;
  case 15:virtual_ui_step++;return HidNpadButton_B;
  case 16:virtual_ui_step++;return pin?HidNpadButton_B:0;
  default:return 0;}
 }
 if(mode("vapp_library")){
  if(p->frame<=10)return script_key("......DADA",p->frame);
  switch(virtual_ui_step){
  case 0:if(!music_selected)return music_direction;virtual_ui_step++;return virtual_pin_command(true);
  case 1:virtual_ui_step++;return HidNpadButton_A;
  case 2:if(!virtual_music_frames)return 0;virtual_ui_step++;return HidNpadButton_B;
  case 3:if(!history_selected)return history_direction;virtual_ui_step++;return virtual_pin_command(true);
  case 4:virtual_ui_step++;return HidNpadButton_A;
  case 5:if(!virtual_history_frames)return 0;virtual_ui_step++;return HidNpadButton_B;
  case 6:virtual_ui_step++;return HidNpadButton_B;
  default:return 0;}
 }
 if(mode("vapp_resume")){
  if(p->frame<7)return 0;
  switch(virtual_ui_step){
  case 0:if(!music_selected)return music_direction;virtual_ui_step++;return HidNpadButton_A;
  case 1:if(!virtual_music_frames)return 0;virtual_ui_step++;return HidNpadButton_B;
  case 2:if(!history_selected)return history_direction;virtual_ui_step++;return HidNpadButton_A;
  case 3:if(!virtual_history_frames)return 0;virtual_ui_step++;return HidNpadButton_B;
  default:return 0;}
 }
 if(mode("rom_virtual_home")){if(p->frame<9||emu_grid_frames)return 0;return emu_selected?HidNpadButton_A:emu_direction;}
 if(mode("rom_category_pin")){if(p->frame<9)return 0;switch(rom_category_step){
 case 0:if(!emu_selected)return emu_direction;rom_category_step++;return HidNpadButton_A;
 case 1:if(!rom_console_frames)return 0;rom_category_step++;return HidNpadButton_Down;
 case 2:if(rom_console_focus!=PLZ_ROM_SNES||rom_category_index!=4)return 0;rom_category_step++;return HidNpadButton_ZR;
 case 3:if(!rom_category_touch_sent||rom_category_snes||rom_category_index!=4)return 0;rom_category_step++;return HidNpadButton_ZR;
 case 4:if(!rom_category_snes||rom_category_index!=3)return 0;rom_category_step++;return HidNpadButton_Down;
 case 5:if(rom_console_focus!=PLZ_ROM_NES||rom_category_index!=4)return 0;rom_category_step++;return HidNpadButton_ZR;
 case 6:if(!rom_category_nes||!rom_category_snes||rom_category_index!=3)return 0;rom_category_step++;return 0;
 case 7:rom_category_step++;return HidNpadButton_B;
 default:return 0;}}
 if(mode("rom_sort_browse")){if(p->frame<9)return 0;switch(rom_sort_step){
 case 0:if(!emu_selected)return emu_direction;rom_sort_step++;return HidNpadButton_A;
 case 1:if(!rom_console_frames)return 0;rom_sort_step++;return HidNpadButton_A;
 case 2:if(!rom_list_frames||rom_browse_count!=9)return 0;rom_sort_step++;return HidNpadButton_Down;
 case 3:if(rom_sort_index!=1||!rom_sort_identity[0])return 0;rom_sort_step++;return HidNpadButton_Y;
 case 4:if(rom_sort_index!=0)return 0;rom_sort_step++;return HidNpadButton_StickR;
 case 5:if(!rom_sort_alpha||rom_sort_index!=1)return 0;rom_sort_step++;return 0;
 case 6:if(!rom_sort_touch_sent||rom_sort_alpha||rom_sort_index!=0)return 0;rom_sort_step++;return 0;
 case 7:if(!rom_sort_alpha||rom_sort_index!=1||rom_sort_mouse_step<3)return 0;rom_sort_step++;return HidNpadButton_B;
 case 8:rom_sort_step++;return HidNpadButton_A;
 case 9:if(!rom_sort_alpha||rom_sort_index!=0)return 0;rom_sort_step++;return HidNpadButton_B;
 case 10:rom_sort_step++;return HidNpadButton_B;
 default:return 0;}}
 if(mode("rom_category_resume")){if(p->frame<9)return 0;switch(rom_category_step){
 case 0:if(!emu_selected)return emu_direction;rom_category_step++;return HidNpadButton_A;
 case 1:if(!rom_console_frames||!rom_category_nes||!rom_category_snes||rom_category_index!=3)return 0;rom_category_step++;return 0;
 case 2:if(rom_category_nes||rom_category_index!=4||rom_category_mouse_step<3)return 0;rom_category_step++;return 0;
 case 3:if(!rom_category_nes||rom_category_index!=3||rom_category_mouse_step<5)return 0;rom_category_step++;return HidNpadButton_A;
 case 4:if(!rom_list_frames||rom_browse_count!=9)return 0;rom_category_step++;return HidNpadButton_B;
 case 5:rom_category_step++;return HidNpadButton_B;
 default:return 0;}}
 if(mode("rom_console_resume")){if(p->frame<9)return 0;switch(rom_grid_step){
 case 0:if(!emu_selected)return emu_direction;rom_grid_step++;return HidNpadButton_A;
 case 1:if(!rom_console_frames)return 0;rom_grid_step++;return 0;
 case 2:if(rom_console_remembered!=PLZ_ROM_UNKNOWN||rom_console_mouse_step<3)return 0;rom_grid_step++;return 0;
 case 3:if(rom_console_remembered!=PLZ_ROM_NES||rom_console_mouse_step<5)return 0;rom_grid_step++;return HidNpadButton_A;
 case 4:if(!rom_list_frames||rom_browse_count!=9)return 0;rom_grid_step++;return HidNpadButton_B;
 case 5:rom_grid_step++;return HidNpadButton_B;
 default:return 0;}}
 if(mode("rom_grid_browse")){if(p->frame<9)return 0;switch(rom_grid_step){
 case 0:if(!emu_selected)return emu_direction;rom_grid_step++;return HidNpadButton_A;
 case 1:if(!emu_grid_frames)return 0;rom_grid_step++;return HidNpadButton_A;
 case 2:if(!rom_list_frames||rom_browse_count!=9)return 0;rom_grid_step++;return HidNpadButton_ZL;
 case 3:if(!rom_grid_active||rom_grid_index!=0)return 0;rom_grid_step++;return HidNpadButton_Right;
 case 4:if(rom_grid_index!=1)return 0;rom_grid_step++;return HidNpadButton_Down;
 case 5:if(rom_grid_index!=4)return 0;rom_grid_step++;return HidNpadButton_R;
 case 6:if(!rom_grid_touch_landed||rom_grid_index!=6)return 0;rom_grid_step++;return HidNpadButton_ZL;
 case 7:if(rom_grid_active||rom_grid_index!=6)return 0;rom_grid_step++;return HidNpadButton_B;
 case 8:rom_grid_step++;return HidNpadButton_Down;
 case 9:rom_grid_step++;return HidNpadButton_Down;
 case 10:rom_grid_step++;return HidNpadButton_Down;
 case 11:if(rom_console_focus!=PLZ_ROM_NES)return 0;rom_grid_step++;return HidNpadButton_Y;
 case 12:if(!rom_console_touch_sent||rom_console_remembered!=PLZ_ROM_UNKNOWN)return 0;rom_grid_step++;return HidNpadButton_Y;
 case 13:if(rom_console_remembered!=PLZ_ROM_NES)return 0;rom_grid_step++;return 0;
 case 14:rom_grid_step++;return HidNpadButton_B;
 default:return 0;}}
 if(mode("library")&&p->frame>=7&&!fixture_favourite_toggled&&fixture_index!=SIZE_MAX){if(fixture_app_selected){fixture_favourite_toggled=true;return HidNpadButton_X;}return fixture_direction;}
 if(mode("library")&&p->frame>=7)return 0;
 if(mode("multi_move")&&p->frame>=7){
  switch(multi_test_step){
   case 0:if(!z1_selected)return z1_direction;multi_test_step++;return HidNpadButton_Y;
   case 1:multi_test_step++;return HidNpadButton_Up;
   case 2:multi_test_step++;return HidNpadButton_A;
   case 3:assert(z1_selected);multi_test_step++;return HidNpadButton_A;
   case 4:if(!z2_selected)return z2_direction;multi_test_step++;return HidNpadButton_A;
   case 5:multi_test_step++;return HidNpadButton_Y;
   case 6:multi_test_step++;return HidNpadButton_Down;
   case 7:multi_test_step++;return HidNpadButton_A;
   default:return 0;
  }
 }
 if((mode("installed")||card_mode())&&p->frame>=6){
  if(installed_test_step==0){if(!switch_selected)return switch_direction;installed_test_step=1;return HidNpadButton_A;}
  if(installed_test_step==1){if(!alpha_selected)return alpha_direction;installed_test_step=2;installed_open_frame=loops;return HidNpadButton_A;}
  unsigned elapsed=loops-installed_open_frame;
  if(mode("card_retry")){if(elapsed==1||elapsed==3||elapsed==5)return HidNpadButton_A;}
  else if(card_mode()&&!mode("card_present")){if(elapsed==1||elapsed==3)return HidNpadButton_A;if(elapsed==2)return HidNpadButton_B;}
  return 0;
 }
 if(mode("store_ui")&&p->frame>8)return store_test_input();
 if(mode("local_update_changed")&&p->frame==15){FILE*f=fopen("sdmc:/switch/Plaza-NX2/update-inbox/switch/Plaza-NX2/Plaza-NX2.nro","r+b");assert(f&&fputc(77,f)!=EOF&&!fclose(f));}
 if(mode("rom_gc_content_changed")&&p->frame==24){FILE*f=fopen("sdmc:/roms/A Synthetic GC.gcm","wb");assert(f&&fwrite("BAD",1,3,f)==3&&fclose(f)==0);}
 if(mode("rom_psp_content_changed")&&p->frame==24){FILE*f=fopen("sdmc:/roms/A Synthetic PSP.iso","wb");assert(f&&fwrite("BAD",1,3,f)==3&&fclose(f)==0);}
 if(mode("rom_content_changed")&&p->frame==24){FILE*f=fopen("sdmc:/roms/A Synthetic NES.nes","wb");assert(f&&fwrite("BAD",1,3,f)==3&&fclose(f)==0);}
 if(mode("stream_changed")&&p->frame==27){FILE*f=fopen("sdmc:/switch/moonlight-nx2/moonlight-nx2.nro","r+b");assert(f);fputc(77,f);assert(!fclose(f));}


 if(hot_mode()){
  if(p->frame<=7)return script_key("PUUADDA",p->frame);
  if(p->frame==8)return mode("hotcancel")?HidNpadButton_B:HidNpadButton_A;
  if(p->frame==22&&!mode("hotcancel"))return HidNpadButton_A;
  return 0;
 }
 if(mode("joymouse"))return p->frame==5||p->frame==7?HidNpadButton_L:0;
 return script_key(script(),p->frame);
}
bool appletMainLoop(void){
 if(mode("store_ui")){
  if(store_step==11)return false;
  /* A slow or broken worker fails the scenario, never skips assertions. */
  assert(loops<600);svcSleepThread(8000000);++loops;return true;
 }
 if(!loops)artwork_render_thread=pthread_self();
 if(mode("browser_selected")){
  if(selected_browser_step>=6){assert(browser_accepts>=2&&selected_refresh_requests==1&&selected_browser_busy&&selected_browser_done&&!loads&&!system_launches);assert(selected_browser_delay_verified());return false;}
  assert(loops<600);svcSleepThread(8000000);
 }

 if(mode("progress_status"))svcSleepThread(8000000);
 if(mode("theme_assets_touch")){svcSleepThread(12000000);if(loops==7){FILE*f=fopen("sdmc:/switch/Plaza-NX2/themes/Switch2/background.png","wb");assert(f&&fwrite("BAD",1,3,f)==3&&!fclose(f));}}
 if(mode("idle_artwork"))svcSleepThread(8000000);
 if(mode("runtime_doom_open")||mode("runtime_doom_changed")||mode("runtime_doom_bad_hash")||mode("runtime_doom_bad_wad")||mode("runtime_doom_aux")){svcSleepThread(15000000);if(mode("runtime_doom_changed")&&loops==23){assert(atomic_load(&runtime_reads)==1);FILE*f=fopen("sdmc:/switch/doom/default.cfg","ab");assert(f&&fputc(77,f)!=EOF&&!fclose(f));}}
 if(mode("vapp_steam_library")||mode("vapp_steam_resume")||mode("steam_missing")||mode("steam_snapshot")||mode("vapp_pc_library")||mode("vapp_pc_resume")||mode("runtime_catalog")||mode("runtime_open")||mode("runtime_changed")||mode("runtime_missing")||mode("runtime_cancel")){svcSleepThread(15000000);if(mode("runtime_changed")&&loops==15){assert(atomic_load(&runtime_reads)==1);FILE*f=fopen("sdmc:/switch/butterscotch/butterscotch.nro","r+b");assert(f&&fseek(f,60,SEEK_SET)==0&&fputc(77,f)!=EOF&&!fclose(f));}}
 if(group_route_mode()||account_route_mode()||mode("touch_music_import")||mode("vapp_addons_library")||mode("vapp_addons_resume")||mode("vapp_updates_library")||mode("vapp_updates_resume")||local_update_mode()||rom_mode()||stream_mode()||mode("local_player")||mode("local_playlist")||mode("album_player")||mode("audio")||mode("icon")||mode("customicon")||mode("artwork_info")||mode("artwork_corrupt")||mode("background")||hot_mode())svcSleepThread(8000000);
 return ++loops<=(mode("frontend_v2_home")?75u:group_route_mode()?120u:account_route_mode()?120u:mode("touch_music_import")?120u:mode("steam_missing")||mode("steam_snapshot")?65u:home_options_mode()?85u:org_pointer_mode()?70u:rgb_mode()?60u:wallpaper_mode()?90u:preset_mode()?60u:mode("studio_palette_cancel")||mode("studio_palette_apply")||mode("studio_palette_touch")?40u:typed_drag_mode()?55u:(touch_test_mode()&&!mode("touch"))||mouse_search_mode()||monitor_pointer_mode()?44u:mode("mouse_scroll")?20u:mode("time_capsule_timeline")?24u:mode("time_capsule_controller")?28u:mode("vapp_toolbar_assign")||mode("vapp_music_toolbar_assign")||mode("vapp_files_toolbar_assign")||mode("vapp_monitor_toolbar_assign")||mode("vapp_store_toolbar_assign")||mode("vapp_controller_toolbar_assign")||mode("vapp_updates_toolbar_assign")||mode("vapp_addons_toolbar_assign")||mode("vapp_pc_toolbar_assign")||mode("vapp_steam_toolbar_assign")?32u:mode("vapp_studio_toolbar_open")?30u:mode("vapp_org_move")||mode("vapp_org_resume")||mode("vapp_org_favourites")||mode("vapp_org_delete")?80u:mode("vapp_shop_library")||mode("vapp_shop_resume")?120u:mode("vapp_search_store")||mode("vapp_search_studio")||mode("vapp_search_controller")||mode("vapp_search_updates")||mode("vapp_search_addons")||mode("vapp_search_pc")||mode("vapp_search_steam")?45u:mode("vapp_steam_library")||mode("vapp_steam_resume")||mode("vapp_pc_library")||mode("vapp_pc_resume")||mode("vapp_addons_library")||mode("vapp_addons_resume")||mode("vapp_updates_library")||mode("vapp_updates_resume")||mode("vapp_controller_library")||mode("vapp_controller_resume")||mode("vapp_tools_library")||mode("vapp_tools_resume")?65u:workspace_rename_test()?145u:workspace_test()?125u:mode("vapp_search_files")?70u:mode("vapp_search_monitor")?45u:mode("vapp_library")||mode("vapp_resume")?45u:mode("card_retry")?20u:mode("artwork_info")||mode("artwork_corrupt")?38u:mode("browser_selected")?600u:mode("controller_status")?29u:mode("idle_artwork")?70u:mode("runtime_doom_open")||mode("runtime_doom_changed")||mode("runtime_doom_bad_hash")||mode("runtime_doom_bad_wad")||mode("runtime_doom_aux")?50u:mode("runtime_catalog")?65u:mode("runtime_open")||mode("runtime_changed")||mode("runtime_missing")||mode("runtime_cancel")?35u:(mode("overlay_save")||mode("overlay_cancel")||mode("overlay_defaults"))?23u:local_update_mode()?38u:rom_mode()?65u:stream_mode()?55u:mode("album_player")?144u:mode("local_playlist")?96u:mode("local_player")?70u:mode("toolbar_assign_kaihen")||mode("toolbar_assign_app")||mode("settings_diagnostics")?25u:hot_mode()?30u:(mode("placement")||mode("direct_hold")||mode("direct_undo")||mode("direct_cancel")||mode("folder_out_cancel")||mode("folder_out")||mode("folder_out_undo"))?26u:mode("audio")||mode("system")||mode("layout")||mode("updates")||mode("org")||mode("search")||mode("multi_move")||mode("browser")||mode("diagnostics")?22u:14u);
}
bool envHasNextLoad(void){return mode("runtime_doom_open")||mode("runtime_doom_changed")||mode("runtime_doom_bad_hash")||mode("runtime_doom_bad_wad")||mode("runtime_doom_aux")||mode("runtime_open")||mode("runtime_changed")||mode("runtime_missing")||mode("runtime_cancel")||rom_mode()||mode("stream_launch")||mode("stream_rejected")||mode("stream_changed")||mode("stream_cancel")||mode("stream_cancel_verify")||mode("toolbar_launch")||mode("toolbar_custom_launch")||mode("toolbar_custom_touch")||mode("brerun_launch")||mode("brerun_changed")||mode("brerun_missing")||mode("brerun_unlinked")||mode("placement_resume")||mode("launch")||mode("launch_rejected")||mode("mouse")||mode("joymouse")||mode("touch")||search_open_mode()||mode("controls_restart")||mode("search")||mode("ds_pages")||mode("folder_back")||mode("folder_resume")||mode("search_resume")||mode("nav_resume");}
Result envSetNextLoad(const char*p,const char*a){
 if(mode("runtime_doom_open")){assert(!strcmp(p,"sdmc:/switch/doom/doom.nro")&&!strcmp(a,"\"sdmc:/switch/doom/doom.nro\""));handoff_attempts++;loads++;return 0;}
 if(mode("runtime_open")){assert(!strcmp(p,"sdmc:/switch/butterscotch/butterscotch.nro")&&!strcmp(a,"\"sdmc:/switch/butterscotch/butterscotch.nro\""));handoff_attempts++;loads++;return 0;}
 if(mode("toolbar_launch")||mode("toolbar_custom_launch")||mode("toolbar_custom_touch")){assert(!strcmp(p,"sdmc:/switch/test.nro")&&!strcmp(a,"\"sdmc:/switch/test.nro\""));handoff_attempts++;loads++;return 0;}
 if(mode("rom_gc_launch")){assert(!strcmp(p,"sdmc:/switch/dolphin/plz_test_dolphin.nro"));assert(!strcmp(a,"\"sdmc:/switch/dolphin/plz_test_dolphin.nro\" --game \"sdmc:/roms/A Synthetic GC.gcm\""));handoff_attempts++;loads++;return 0;}
 if(mode("rom_psp_launch")){assert(!strcmp(p,"sdmc:/switch/ppsspp-nx/plz_test_psp.nro"));assert(!strcmp(a,"\"sdmc:/switch/ppsspp-nx/plz_test_psp.nro\" \"sdmc:/roms/A Synthetic PSP.iso\""));handoff_attempts++;loads++;return 0;}
 if(rom_mode()){assert(mode("rom_launch")||mode("rom_touch_launch")||mode("rom_home_launch"));assert(!strcmp(p,"sdmc:/retroarch/cores/plz_test_rom_core.nro"));assert(!strcmp(a,"\"sdmc:/retroarch/cores/plz_test_rom_core.nro\" \"sdmc:/roms/A Synthetic NES.nes\""));handoff_attempts++;loads++;return 0;}
 if(stream_mode()){assert(mode("stream_launch")||mode("stream_rejected"));assert(!strcmp(p,"sdmc:/switch/moonlight-nx2/moonlight-nx2.nro")&&!strcmp(a,"\"sdmc:/switch/moonlight-nx2/moonlight-nx2.nro\""));handoff_attempts++;if(mode("stream_rejected"))return 1;loads++;return 0;}


 if(mode("toolbar_launch")||mode("toolbar_custom_launch")||mode("toolbar_custom_touch")){assert(!strcmp(p,"sdmc:/switch/test.nro")&&!strcmp(a,"\"sdmc:/switch/test.nro\""));handoff_attempts++;loads++;return 0;}
 if(mode("brerun_launch")){assert(!strcmp(p,"sdmc:/switch/brerun-11111111111111111111111111111111.nro")&&!strcmp(a,"\"sdmc:/switch/brerun-11111111111111111111111111111111.nro\""));handoff_attempts++;loads++;return 0;}
 assert(mode("placement_resume")||mode("launch")||mode("launch_rejected")||mode("mouse")||mode("joymouse")||mode("touch")||search_open_mode()||mode("controls_restart")||mode("search")||mode("ds_pages")||mode("folder_back")||mode("folder_resume")||mode("search_resume")||mode("nav_resume"));assert(!strcmp(p,(mode("ds_pages")||mode("nav_resume"))?"sdmc:/switch/z08.nro":"sdmc:/switch/test.nro"));
 assert(!strcmp(a,(mode("ds_pages")||mode("nav_resume"))?"\"sdmc:/switch/z08.nro\"":"\"sdmc:/switch/test.nro\""));handoff_attempts++;if(mode("launch_rejected"))return 1;loads++;return 0;
}

/* Recording OS metadata/launch API doubles; real code uses libounce. */
static bool card_mode(void){return mode("card_missing")||mode("card_wrong")||mode("card_retry")||mode("card_unknown")||mode("card_present")||mode("card_history");}
static bool installed_mode(void){return mode("installed")||mode("installed_resume")||card_mode();}
Result nsIsGameCardInserted(bool*out){
 card_queries++;
 if(mode("card_unknown"))return 1;
 *out=mode("card_wrong")||mode("card_present")||(mode("card_retry")&&installed_open_frame&&loops>=installed_open_frame+3);
 return 0;
}
Result nsListApplicationIdOnGameCard(u64*out,s32 cap,s32*n){
 assert(cap>0);*n=1;out[0]=mode("card_wrong")?0x222:0x111;return 0;
}
Result nsCountApplicationContentMeta(u64 id,s32*out){
 assert(id==0x111||id==0x222);*out=1;if(mode("card_history"))return 1;return 0;
}
Result nsListApplicationContentMetaStatus(u64 id,s32 offset,NsApplicationContentMetaStatus*out,s32 cap,s32*n){
 assert(offset==0&&cap==1);*n=1;*out=(NsApplicationContentMetaStatus){.meta_type=NcmContentMetaType_Application,.storageID=(card_mode()&&id==0x111)?NcmStorageId_GameCard:NcmStorageId_BuiltInUser,.application_id=id};
 return 0;
}
Result nsInitialize(void){assert(!mode("recovery"));return installed_mode()||mode("system")?0:1;}
void nsExit(void){assert(installed_mode()||mode("system"));}
Result nsListApplicationRecord(NsApplicationRecord*r,s32 cap,s32 offset,s32*out){
 assert((installed_mode()||mode("system"))&&cap==16&&offset>=0);*out=0;if(mode("system"))return 0;
 if(offset==0){r[0].application_id=0x111;r[1].application_id=0x222;*out=2;}
 return 0;
}
Result nsGetApplicationControlData(NsApplicationControlSource source,u64 id,NsApplicationControlData*d,size_t size,u64*actual){
 assert(installed_mode()&&(source==NsApplicationControlSource_Storage||source==NsApplicationControlSource_StorageOnly)&&size==sizeof*d);
 if(id==0x111){strcpy(d->nacp.lang_data.lang[0].name,"Alpha system game");strcpy(d->nacp.lang_data.lang[0].author,"Publisher");d->nacp.apparent_platform=0;}
 else if(id==0x222){d->nacp.titles_data_format=1;d->nacp.apparent_platform=1;}
 else return 1;
 strcpy(d->nacp.display_version,"1.0");d->icon[0]=255;d->icon[1]=216;d->icon[2]=255;*actual=sizeof(NacpStruct)+3;return 0;
}
Result nsGetApplicationControlData2(NsApplicationControlSource source,u64 id,NsApplicationControlData*d,size_t size,uint8_t flag,uint8_t idx,u64*actual,u32*unk){assert(flag<=1&&idx<=1);*unk=0;return nsGetApplicationControlData(source,id,d,size,actual);}
Result nsGetApplicationDesiredLanguage(NacpStruct*n,NacpLanguageEntry**e){assert(n->titles_data_format==0);*e=&n->lang_data.lang[0];return 0;}
Result pdmqryInitialize(void){return installed_mode()?0:1;}void pdmqryExit(void){assert(installed_mode());}
Result pdmqryQueryLastPlayTime(bool flag,PdmLastPlayTime*p,const u64*id,s32 count,s32*n){assert(!flag&&count==1);*n=1;*p=(PdmLastPlayTime){.application_id=*id,.last_played_minutes=20,.flag=1};return 0;}
AppletType appletGetAppletType(void){if(mode("rom_gc_applet")||mode("rom_psp_applet")){standalone_mode_queries++;return AppletType_LibraryApplet;}return AppletType_Application;}
Result appletRequestLaunchApplication(u64 id,AppletStorage*s){assert(installed_mode()&&id==0x111&&!s);system_launches++;return 0;}

/* Synthetic system service readings used only to verify adapter paths. */
Result timeInitialize(void){if(getenv("PLZ_STARTUP_PROFILE"))assert(atomic_load(&startup_presented));return mode("system")?0:1;}void timeExit(void){assert(mode("system"));}
Result timeGetCurrentTime(TimeType t,u64*out){assert(mode("system")&&t==TimeType_UserSystemClock);*out=1234;return 0;}
Result timeToCalendarTimeWithMyRule(u64 stamp,TimeCalendarTime*c,TimeCalendarAdditionalInfo*i){assert(stamp==1234);(void)i;*c=(TimeCalendarTime){2027,1,1,19,15,0,0};return 0;}
Result psmInitialize(void){return mode("system")?0:1;}void psmExit(void){assert(mode("system"));}
Result psmGetBatteryChargePercentage(u32*out){*out=78;return 0;}
Result psmGetBatteryChargeInfoFields(PsmBatteryChargeInfoFields*out){out->battery_charging=true;out->temperature_celcius=33500;return 0;}
Result tsInitialize(void){return mode("system")?0:1;}void tsExit(void){assert(mode("system"));}
Result tsOpenSession(TsSession*s,u32 code){assert(mode("system")&&(code==TsDeviceCode_LocationInternal||code==TsDeviceCode_LocationExternal));s->code=code;return 0;}
Result tsSessionGetTemperature(TsSession*s,float*out){assert(s->code);*out=s->code==TsDeviceCode_LocationExternal?48.2f:38.1f;return 0;}void tsSessionClose(TsSession*s){assert(s->code);s->code=0;}
Result tcInitialize(void){return mode("system")?0:1;}void tcExit(void){assert(mode("system"));}Result tcGetSkinTemperatureMilliC(s32*out){*out=32100;return 0;}
Result nsGetStorageSize(NcmStorageId id,s64*total,s64*free){if(!mode("system"))return 1;storage_reads++;if(id==NcmStorageId_SdCard)return 1;*total=1000;*free=500;return 0;}
FsFileSystem*fsdevGetDeviceFileSystem(const char*name){assert(!strcmp(name,"sdmc"));return NULL;}
Result fsInitialize(void){if(!mode("system"))return 1;fs_inits++;return 0;}void fsExit(void){assert(mode("system"));fs_exits++;}
Result fsOpenSdCardFileSystem(FsFileSystem*s){assert(mode("system"));sd_opens++;s->open=1;return 0;}
void fsFsClose(FsFileSystem*s){assert(s->open);s->open=0;sd_closes++;}
Result fsFsGetTotalSpace(FsFileSystem*s,const char*p,s64*v){assert(s->open&&!strcmp(p,"/"));sd_reads++;*v=2000;return 0;}
Result fsFsGetFreeSpace(FsFileSystem*s,const char*p,s64*v){assert(s->open&&!strcmp(p,"/"));sd_reads++;*v=500;return 0;}
u64 armGetSystemTick(void){return loops*(mode("dock_focus_motion")?UINT64_C(16000000):mode("hotstuck")?UINT64_C(20000000000):mode("mouse")||mode("joymouse")||workspace_pointer()||group_route_mode()||account_route_mode()||touch_test_mode()||mouse_search_mode()||rgb_mode()||org_pointer_mode()||mode("mouse_scroll")?UINT64_C(100000000):UINT64_C(1000000000));}u64 armTicksToNs(u64 t){return t;}

/* Real host worker threads and recording audio service doubles. */
static void*start_thread(void*ctx){Thread*t=ctx;benchmark_worker=t->benchmark_worker;if(benchmark_worker==2){atomic_fetch_add(&selected_browser_delayed_workers,1);svcSleepThread(120000000);}t->entry(t->arg);return NULL;}
Result threadCreate(Thread*t,void(*entry)(void*),void*arg,void*stack,size_t size,int priority,int cpu){(void)stack;(void)cpu;t->benchmark_worker=mode("browser_selected")&&size==0x10000&&priority==0x2f?2u:size==0x10000&&priority==0x2d?1u:0u;t->entry=entry;t->arg=arg;return 0;}
Result threadStart(Thread*t){return (Result)pthread_create(&t->id,NULL,start_thread,t);}
Result threadWaitForExit(Thread*t){return (Result)pthread_join(t->id,NULL);}
Result threadClose(Thread*t){(void)t;return 0;}
void mutexInit(Mutex*m){assert(!pthread_mutex_init(m,NULL));}
void mutexLock(Mutex*m){assert(!pthread_mutex_lock(m));}
void mutexUnlock(Mutex*m){assert(!pthread_mutex_unlock(m));}
void svcSleepThread(int64_t ns){if(benchmark_worker==1&&ns==2000000)atomic_fetch_add(&icon_periodic_wakes,1);if(ns>0){struct timespec t={ns/1000000000,ns%1000000000};nanosleep(&t,NULL);}}
void armDCacheFlush(void*p,size_t n){assert(p&&n==4096);}
Result audoutInitialize(void){if(getenv("PLZ_STARTUP_PROFILE"))assert(atomic_load(&startup_presented));assert(!mode("recovery"));return group_route_mode()||mode("account_music_route")||mode("touch_music_import")||mode("audio")||mode("local_player")||mode("local_playlist")||mode("album_player")?0:1;}
void audoutExit(void){assert(audio_stopped);}
u32 audoutGetSampleRate(void){return 48000;}
u32 audoutGetChannelCount(void){return 2;}
PcmFormat audoutGetPcmFormat(void){return PcmFormat_Int16;}
Result audoutStartAudioOut(void){audio_started=true;return 0;}
Result audoutStopAudioOut(void){audio_stopped=true;return 0;}
Result audoutAppendAudioOutBuffer(AudioOutBuffer*b){assert(audio_started&&!audio_stopped&&audio_count<6&&!((uintptr_t)b->buffer%4096)&&b->buffer_size==4096&&b->data_size==4096);int16_t*p=b->buffer;for(unsigned i=0;i<2048;i++)if(p[i]){audio_nonzero=true;if(p[i]==1666||p[i]==1777)audio_local=true;unsigned expected=atomic_load(&import_expected_pcm);if(expected&&(unsigned)p[i]==expected)atomic_store(&import_pcm_verified,true);}audio_queue[audio_count++]=b;audio_submitted++;return 0;}
Result audoutGetReleasedAudioOutBuffer(AudioOutBuffer**b,u32*n){if(!audio_count){*b=NULL;*n=0;return 0;}*b=audio_queue[0];*n=1;memmove(audio_queue,audio_queue+1,(--audio_count)*sizeof audio_queue[0]);return 0;}
Result audoutFlushAudioOutBuffers(bool*flushed){audio_count=0;*flushed=true;return 0;}

/* Pointer API recording doubles; physical sensors are not claimed. */
Result padPointerInitialize(PadPointer*p,s32 w,s32 h){assert(!mode("recovery"));assert((w==1920&&h==1080)||(w==1280&&h==720));memset(p,0,sizeof*p);return mode("joymouse")||mode("time_capsule_controller")?0:1;}
void padPointerUpdate(PadPointer*p,const PadState*pad){if(mode("time_capsule_controller")){p->engaged=p->active=history_opens>0;if(p->engaged)museum_pointer_frames++;p->x=640;p->y=360;p->delta_x=p->delta_y=0;p->buttons_old=p->buttons_cur=0;return;}assert(mode("joymouse"));p->engaged=p->active=pad->frame>=3;if(pad->frame>=3)assert(fixture_pixel_ready);p->x=fixture_x;p->y=fixture_y;p->delta_x=pad->frame==3?1:0;p->buttons_old=p->buttons_cur;p->buttons_cur=(pad->frame==5||pad->frame==7)?1:0;}
u32 padPointerGetButtonsDown(const PadPointer*p){return p->buttons_cur&~p->buttons_old;}
void padPointerExit(PadPointer*p){(void)p;assert(mode("joymouse")||mode("time_capsule_controller"));}
void hidInitializeMouse(void){assert(!mode("recovery"));}
static bool rgb_point(int*x,int*y){int lx=0,ly=0;
 if(home_options_mode()){
  if(loops==7||loops==11||loops==15||loops==47){assert(home_options_x&&home_options_y);if(loops==11)assert(home_options_armed&&home_options_active);if(loops==15)assert(home_options_canceled&&!home_options_active);*x=home_options_x;*y=home_options_y;return true;}
  if(loops==19||loops==51){assert(home_options_active&&fixture_pixel_ready);home_options_picked=true;*x=fixture_x;*y=fixture_y;return true;}
  if(loops==23){assert(org_pointer_actions);lx=765;ly=604;}
  else if(loops==27){assert(org_pointer_page2);lx=175;ly=604;}
  else if(loops==31||loops==55){assert(org_pointer_back_page);lx=400;ly=126;}
  else if(loops==33){lx=130;ly=240;}
  else if(loops==35){lx=275;ly=240;}
  else if(loops==37){assert(org_pointer_ab);lx=235;ly=590;}
  else if(loops==41){assert(org_pointer_bs);org_pointer_cancel_sent=true;lx=1045;ly=590;}
  else if(loops==57){assert(org_pointer_cancel);lx=420;ly=240;}
  else if(loops==61){lx=625;ly=590;}
  if(lx){*x=(lx*typed_touch_w+1279)/1280;*y=(ly*typed_touch_h+719)/720;return true;}return false;
 }
 if(org_pointer_mode()){
  if(loops==7||loops==35){assert(org_pointer_ready);*x=org_pointer_x;*y=org_pointer_y;return true;}
  if(loops==11){assert(org_pointer_actions);lx=765;ly=604;}
  else if(loops==15){assert(org_pointer_page2);lx=175;ly=604;}
  else if(loops==19||loops==39){assert(org_pointer_back_page);lx=400;ly=126;}
  else if(loops==21){lx=130;ly=240;}
  else if(loops==23){lx=275;ly=240;}
  else if(loops==25){assert(org_pointer_ab);lx=235;ly=590;}
  else if(loops==29){assert(org_pointer_bs);org_pointer_cancel_sent=true;lx=1045;ly=590;}
  else if(loops==43){assert(org_pointer_cancel);lx=420;ly=240;}
  else if(loops==47){lx=625;ly=590;}
  if(lx){*x=(lx*typed_touch_w+1279)/1280;*y=(ly*typed_touch_h+719)/720;return true;}return false;
 }

 if(loops==7){assert(rgb_toolbar_ready);*x=rgb_toolbar_x;*y=rgb_toolbar_y;return true;}
 if(loops==11){assert(studio_frames);lx=425;ly=655;}
 else if(loops==15||loops==31){assert(rgb_frames);lx=937;ly=339;}
 else if(loops==19||loops==35){lx=1104;ly=421;}
 else if(loops==23||loops==39){lx=770;ly=503;}
 else if(loops==27){assert(rgb_exact_frames);lx=640;ly=644;}
 else if(loops==43){assert(rgb_reset_frames&&rgb_exact_frames>=2);lx=rgb_save_mode()?200:1000;ly=644;}
 else if(loops==47){rgb_exit_requested=true;lx=1100;ly=655;}
 if(!lx)return false;
 *x=(lx*typed_touch_w+1279)/1280;*y=(ly*typed_touch_h+719)/720;return true;
}

static bool wall_point(int*x,int*y){
 if(!studio_palette_frames||wall_step>=3||loops<wall_frame+4)return false;
 int lx[]={800,200,107},ly[]={653,170,653};
 if(wall_step==2&&!wall_preview_frames)return false;
 *x=(lx[wall_step]*typed_touch_w+1279)/1280;*y=(ly[wall_step]*typed_touch_h+719)/720;wall_step++;wall_frame=loops;return true;
}
static bool preset_point(int*x,int*y){
 if(!studio_palette_frames||preset_step>=6||loops<preset_frame+3)return false;
 int lx[]={470,200,107,200,107,470},ly[]={653,230,653,380,653,653};
 if(preset_step==2&&!studio_dark_preview)return false;
 if(preset_step==4&&!preset_preview_frames)return false;
 *x=(lx[preset_step]*typed_touch_w+1279)/1280;*y=(ly[preset_step]*typed_touch_h+719)/720;
 preset_step++;preset_frame=loops;return true;
}
/* Controller first, then explicit touch and mouse open/close in the same live view. */
static bool group_point(bool mouse,int*x,int*y){
 if(!group_route_mode()||group_step!=10||group_pointer_step>=4||mouse!=(group_pointer_step>=2)||loops<group_pointer_last+4)return false;
 int lx=0,ly=0;if(group_pointer_step==0&&!group_picker_seen){lx=180;ly=681;}else if(group_pointer_step==1&&group_picker_seen){lx=600;ly=420;}else if(group_pointer_step==2&&!group_picker_seen&&group_current==PLZ_GROUP_NONE&&group_count==5){lx=180;ly=681;}else if(group_pointer_step==3&&group_picker_seen){lx=600;ly=215;}if(!lx)return false;
 *x=lx*typed_touch_w/1280;*y=ly*typed_touch_h/720;group_pointer_step++;group_pointer_last=loops;return true;
}
static bool account_point(bool mouse,int*x,int*y){
 if(!account_route_mode()||account_ctrl_step!=10||account_pointer_phase>=4||loops<account_pointer_last+4||mouse!=(account_pointer_phase>=2))return false;
 bool close=(account_pointer_phase&1)!=0;
 if(close?!account_visible:(account_visible||account_cycles!=1+account_pointer_phase/2))return false;
 /* Aim at the visible Steam sign-in help action in the bottom bar. */
 int lx=close?1100:mode("account_steam_route")?330:1050,ly=676;
 *x=lx*typed_touch_w/1280;*y=ly*typed_touch_h/720;account_pointer_phase++;account_pointer_last=loops;return true;
}
static bool store_pointer_mode(void){return mode("vapp_shop_library")||mode("vapp_shop_resume");}
size_t hidGetMouseStates(HidMouseState*m,size_t count){assert(count==1);if((!group_route_mode()&&!account_route_mode()&&!mode("rom_sort_browse")&&!mode("rom_category_resume")&&!mode("rom_console_resume")&&!mode("monitor_report_mouse")&&!mode("mouse")&&!mode("mouse_scroll")&&!mode("vapp_drag_mouse")&&!mode("touch_compete")&&!mouse_search_mode()&&!rgb_mouse_mode()&&!org_pointer_mouse()&&!mode("studio_preset_mouse")&&!mode("wall_mouse")&&!workspace_mouse()&&!store_pointer_mode())||loops<3)return 0;memset(m,0,sizeof*m);m->attributes=HidMouseAttribute_IsConnected;m->sampling_number=loops;if(store_pointer_mode()){
 if(store_compat_phase==2&&(store_compat_seen&2u)&&!store_mouse_sent){m->delta_x=1000*typed_touch_w/1280-typed_touch_w/2;m->delta_y=100*typed_touch_h/720-typed_touch_h/2;m->buttons=1;store_mouse_sent=1;}return 1;
 }if(group_route_mode()){static int ox,oy;if(loops==3){ox=typed_touch_w/2;oy=typed_touch_h/2;}int x,y;if(group_point(true,&x,&y)){m->delta_x=x-ox;m->delta_y=y-oy;m->buttons=1;ox=x;oy=y;}return 1;}if(account_route_mode()){static int ox,oy;if(loops==3){ox=typed_touch_w/2;oy=typed_touch_h/2;}int x,y;if(account_point(true,&x,&y)){m->delta_x=x-ox;m->delta_y=y-oy;m->buttons=1;ox=x;oy=y;}return 1;}if(workspace_mouse()){static int oldx,oldy;if(loops==3){oldx=typed_touch_w/2;oldy=typed_touch_h/2;}int x,y;if(workspace_point(&x,&y)){m->delta_x=x-oldx;m->delta_y=y-oldy;m->buttons=1;oldx=x;oldy=y;}return 1;}if(mode("rom_sort_browse")){
 if(rom_sort_step==7&&!rom_sort_mouse_step){m->delta_x=1130*typed_touch_w/1280-typed_touch_w/2;m->delta_y=640*typed_touch_h/720-typed_touch_h/2;rom_sort_mouse_step=1;}
 else if(rom_sort_step==7&&rom_sort_mouse_step==1){m->buttons=1;rom_sort_mouse_step=2;}
 else if(rom_sort_mouse_step==2)rom_sort_mouse_step=3;
 return 1;
 }if(mode("rom_category_resume")){
 if(rom_category_step==2&&!rom_category_mouse_step){m->delta_x=970*typed_touch_w/1280-typed_touch_w/2;m->delta_y=540*typed_touch_h/720-typed_touch_h/2;rom_category_mouse_step=1;}
 else if(rom_category_step==2&&rom_category_mouse_step==1){m->buttons=1;rom_category_mouse_step=2;}
 else if(rom_category_mouse_step==2)rom_category_mouse_step=3;
 else if(rom_category_step==3&&rom_category_mouse_step==3){m->buttons=1;rom_category_mouse_step=4;}
 else if(rom_category_mouse_step==4)rom_category_mouse_step=5;
 return 1;
 }if(mode("rom_console_resume")){
 if(rom_grid_step==2&&!rom_console_mouse_step){m->delta_x=970*typed_touch_w/1280-typed_touch_w/2;m->delta_y=480*typed_touch_h/720-typed_touch_h/2;rom_console_mouse_step=1;}
 else if(rom_grid_step==2&&rom_console_mouse_step==1){m->buttons=1;rom_console_mouse_step=2;}
 else if(rom_console_mouse_step==2)rom_console_mouse_step=3;
 else if(rom_grid_step==3&&rom_console_mouse_step==3){m->buttons=1;rom_console_mouse_step=4;}
 else if(rom_console_mouse_step==4)rom_console_mouse_step=5;
 return 1;
 }if(mode("monitor_report_mouse")){static int old_x,old_y;if(loops==3){old_x=typed_touch_w/2;old_y=typed_touch_h/2;}int x=0,y=0;if(loops==7){assert(monitor_toolbar_ready);x=monitor_toolbar_x;y=monitor_toolbar_y;}else if(loops==13||loops==17||loops==21||loops==25){assert(monitor_app_frames);x=1110*typed_touch_w/1280;y=630*typed_touch_h/720;}else if(loops==29){assert(monitor_startup_frames);x=1100*typed_touch_w/1280;y=40*typed_touch_h/720;}if(x){m->delta_x=x-old_x;m->delta_y=y-old_y;m->buttons=1;old_x=x;old_y=y;}return 1;}if(mode("wall_mouse")||mode("studio_preset_mouse")||rgb_mouse_mode()||org_pointer_mouse()){static int ox,oy;if(loops==3){ox=typed_touch_w/2;oy=typed_touch_h/2;}int x,y;if(mode("wall_mouse")?wall_point(&x,&y):mode("studio_preset_mouse")?preset_point(&x,&y):rgb_point(&x,&y)){m->delta_x=x-ox;m->delta_y=y-oy;m->buttons=1;ox=x;oy=y;}return 1;}if(mode("touch_compete")){if(loops==3){m->delta_x=1270*typed_touch_w/1280-typed_touch_w/2;m->delta_y=710*typed_touch_h/720-typed_touch_h/2;}if(loops>=6&&loops<=9)m->buttons=1;return 1;}if(mouse_search_mode()){
 static int oldx,oldy;if(loops==3){oldx=typed_touch_w/2;oldy=typed_touch_h/2;}
 int x=0,y=0;if(loops==7){assert(search_toolbar_ready);x=search_toolbar_x;y=search_toolbar_y;}
 else if(search_open_mode()){int lx=0,ly=0;if(loops==11||loops==23){lx=492;ly=326;}else if(loops==15){lx=410;ly=202;}else if(loops==19){lx=410;ly=326;}else if(loops==27){assert(search_touch_ready&&!loads);lx=900;ly=search_result_y;}else if(loops==31){assert(search_touch_selected&&!loads);search_touch_accept=true;lx=1130;ly=604;}x=lx*typed_touch_w/1280;y=ly*typed_touch_h/720;}
 else{int lx=0;if(loops==11)lx=990;else if(loops==15){assert(search_next_frames);lx=775;}else if(loops==19){assert(search_prev_frames);lx=690;}if(lx){x=lx*typed_touch_w/1280;y=604*typed_touch_h/720;}}
 if(x){m->delta_x=x-oldx;m->delta_y=y-oldy;m->buttons=1;oldx=x;oldy=y;}return 1;
 }if(mode("vapp_drag_mouse")){if(loops==3){assert(typed_music_ready);m->delta_x=typed_music_x-typed_touch_w/2;m->delta_y=typed_music_y-typed_touch_h/2;}if(loops==7||loops==8)m->buttons=1;if(loops==9){assert(typed_folder_ready);m->delta_x=typed_folder_x-typed_music_x;m->delta_y=typed_folder_y-typed_music_y;m->buttons=1;}if(loops==10)m->buttons=1;if(loops==13){m->delta_x=640*typed_touch_w/1280-typed_folder_x;m->delta_y=476*typed_touch_h/720-typed_folder_y;m->buttons=1;}return 1;}
 if(mode("mouse_scroll")){if(loops==6)m->wheel_delta_y=-1;return 1;}if(loops==3){assert(fixture_pixel_ready);m->delta_x=fixture_x-typed_touch_w/2;m->delta_y=fixture_y-typed_touch_h/2;}if(loops==5||loops==7)m->buttons=1;return 1;}
Result hidSetTouchScreenOutputRanges(s32 w,s32 h){typed_touch_w=w;typed_touch_h=h;studio_touch_w=(unsigned)w;studio_touch_h=(unsigned)h;assert((w==1920&&h==1080)||(w==1280&&h==720));return store_pointer_mode()||group_route_mode()||account_route_mode()||(mode("wall_touch")||mode("studio_preset_touch")||rgb_touch_mode()||org_pointer_touch())||mode("studio_palette_touch")||mode("vapp_drag_touch")||mode("theme_assets_touch")||touch_test_mode()||mode("toolbar_custom_touch")||mode("rom_touch_guard")||mode("rom_touch_launch")||mode("rom_grid_browse")||mode("rom_category_pin")||mode("rom_sort_browse")||workspace_touch()?0:1;}
void hidInitializeTouchScreen(void){assert(store_pointer_mode()||group_route_mode()||account_route_mode()||(mode("wall_touch")||mode("studio_preset_touch")||rgb_touch_mode()||org_pointer_touch())||mode("studio_palette_touch")||mode("vapp_drag_touch")||mode("theme_assets_touch")||touch_test_mode()||mode("toolbar_custom_touch")||mode("rom_touch_guard")||mode("rom_touch_launch")||mode("rom_grid_browse")||mode("rom_category_pin")||mode("rom_sort_browse")||workspace_touch());}
size_t hidGetTouchScreenStates(HidTouchScreenState*t,size_t count){assert(count==1&&(store_pointer_mode()||group_route_mode()||account_route_mode()||((mode("wall_touch")||mode("studio_preset_touch")||rgb_touch_mode()||org_pointer_touch())||mode("studio_palette_touch")||mode("vapp_drag_touch")||mode("theme_assets_touch")||touch_test_mode()||mode("toolbar_custom_touch")||mode("rom_touch_guard")||mode("rom_touch_launch")||mode("rom_grid_browse")||mode("rom_category_pin")||mode("rom_sort_browse")||workspace_touch())));memset(t,0,sizeof*t);t->sampling_number=loops;if(store_pointer_mode()){
 if(store_compat_phase==1&&(store_compat_seen&1u)&&!store_touch_sent){t->count=1;t->touches[0].x=1000*typed_touch_w/1280;t->touches[0].y=100*typed_touch_h/720;store_touch_sent=1;}return 1;
 }if(group_route_mode()){int x,y;if(group_point(false,&x,&y)){t->count=1;t->touches[0].x=x;t->touches[0].y=y;}return 1;}if(account_route_mode()){int x,y;if(account_point(false,&x,&y)){t->count=1;t->touches[0].x=x;t->touches[0].y=y;}return 1;}if(workspace_touch()){int x,y;if(workspace_point(&x,&y)){t->count=1;t->touches[0].x=x;t->touches[0].y=y;}return 1;}if(mode("monitor_report_touch")){if(loops==7){assert(monitor_toolbar_ready);t->count=1;t->touches[0].x=monitor_toolbar_x;t->touches[0].y=monitor_toolbar_y;}else if(loops==13||loops==17||loops==21||loops==25){assert(monitor_app_frames);t->count=1;t->touches[0].x=1110*typed_touch_w/1280;t->touches[0].y=630*typed_touch_h/720;}else if(loops==29){assert(monitor_startup_frames);t->count=1;t->touches[0].x=1100*typed_touch_w/1280;t->touches[0].y=40*typed_touch_h/720;}return 1;}if(mode("wall_touch")){int x,y;if(wall_point(&x,&y)){t->count=1;t->touches[0].x=x;t->touches[0].y=y;}}else if(mode("studio_preset_touch")){int x,y;if(preset_point(&x,&y)){t->count=1;t->touches[0].x=x;t->touches[0].y=y;}}else if(rgb_touch_mode()||org_pointer_touch()){int x,y;if(rgb_point(&x,&y)){t->count=1;t->touches[0].x=x;t->touches[0].y=y;}}else if(mode("studio_palette_touch")){
 if(!studio_touch_stage&&studio_palette_frames){t->count=1;t->touches[0].x=200*studio_touch_w/1280;t->touches[0].y=239*studio_touch_h/720;studio_touch_stage=1;studio_touch_frame=loops;}
 else if(studio_touch_stage==1&&studio_dark_preview&&loops>studio_touch_frame+2){t->count=1;t->touches[0].x=107*studio_touch_w/1280;t->touches[0].y=653*studio_touch_h/720;studio_touch_stage=2;studio_touch_frame=loops;}
 }else if(mode("vapp_drag_touch")){if(loops==7||loops==8){assert(typed_music_ready);t->count=1;t->touches[0].x=typed_music_x;t->touches[0].y=typed_music_y;}else if(loops==9||loops==10){assert(typed_folder_ready);t->count=1;t->touches[0].x=typed_folder_x;t->touches[0].y=typed_folder_y;}else if(loops==13){t->count=1;t->touches[0].x=640*typed_touch_w/1280;t->touches[0].y=476*typed_touch_h/720;}}else if(mode("rom_sort_browse")){if(rom_sort_step==6&&rom_sort_alpha&&!rom_sort_touch_sent){rom_sort_touch_sent=true;t->count=1;t->touches[0].x=1130*typed_touch_w/1280;t->touches[0].y=640*typed_touch_h/720;}}else if(mode("rom_category_pin")){if(rom_category_step==3&&rom_category_snes&&rom_category_index==3&&!rom_category_touch_sent){rom_category_touch_sent=true;t->count=1;t->touches[0].x=970*typed_touch_w/1280;t->touches[0].y=540*typed_touch_h/720;}}else if(mode("rom_grid_browse")){if(rom_grid_step==6&&rom_grid_index==8&&!rom_grid_touch_sent){rom_grid_touch_sent=true;t->count=1;t->touches[0].x=150*typed_touch_w/1280;t->touches[0].y=150*typed_touch_h/720;}else if(rom_grid_step==12&&rom_console_remembered==PLZ_ROM_NES&&!rom_console_touch_sent){rom_console_touch_sent=true;t->count=1;t->touches[0].x=970*typed_touch_w/1280;t->touches[0].y=480*typed_touch_h/720;}}else if(mode("rom_touch_guard")||mode("rom_touch_launch")){if(loops==24){t->count=1;t->touches[0].x=mode("rom_touch_guard")?30:525;t->touches[0].y=750;}}else if(mode("theme_assets_touch")){if(loops==9){t->count=1;t->touches[0].x=750;t->touches[0].y=324;}}else if(mode("toolbar_custom_touch")){if(loops==8){t->count=1;t->touches[0].x=225;t->touches[0].y=967;}}else if(mode("touch_search_controls")){int x=0,y=0;if(loops==7){assert(search_toolbar_ready);t->count=1;t->touches[0].x=search_toolbar_x;t->touches[0].y=search_toolbar_y;return 1;}if(loops==11)x=990;else if(loops==15){assert(search_next_frames);x=775;}else if(loops==19){assert(search_prev_frames);x=690;}if(x){y=604;t->count=1;t->touches[0].x=x*typed_touch_w/1280;t->touches[0].y=y*typed_touch_h/720;}}
 else if(mode("touch_search")){int x=0,y=0;if(loops==7){assert(search_toolbar_ready);t->count=1;t->touches[0].x=search_toolbar_x;t->touches[0].y=search_toolbar_y;return 1;}if(loops==11||loops==23){x=492;y=326;}else if(loops==15){x=410;y=202;}else if(loops==19){x=410;y=326;}else if(loops==27){assert(search_touch_ready&&!loads);x=900;y=search_result_y;}else if(loops==31){assert(search_touch_selected&&!loads);search_touch_accept=true;x=1130;y=604;}if(x){t->count=1;t->touches[0].x=x*typed_touch_w/1280;t->touches[0].y=y*typed_touch_h/720;}}
 else if(mode("touch_library")){
  if(loops==7){assert(library_touch_ready);t->count=1;t->touches[0].x=library_touch_x;t->touches[0].y=library_touch_y;}
  else if(loops==11){t->count=1;t->touches[0].x=640*typed_touch_w/1280;t->touches[0].y=161*typed_touch_h/720;library_last_tap=loops;}
  else if(loops>=17&&library_all_visible&&!library_music_taps&&!library_page_pending&&loops>=library_last_tap+4){
   t->count=1;library_last_tap=loops;
   if(typed_music_ready){t->touches[0].x=typed_music_x;t->touches[0].y=typed_music_y;library_music_taps++;}
   else{assert(library_distance>0);t->touches[0].x=library_page_x;t->touches[0].y=library_page_y;library_arrow_taps++;library_page_pending=true;library_prior_start=library_start;library_prior_distance=library_distance;}
  }
 }
 else if(mode("touch_folder")){if(loops==7){assert(typed_folder_ready);t->count=1;t->touches[0].x=typed_folder_x;t->touches[0].y=typed_folder_y;}else if(loops==13){assert(typed_music_ready);t->count=1;t->touches[0].x=typed_music_x;t->touches[0].y=typed_music_y;}}
 else if(mode("touch_music_import")){
  if(loops==7){assert(typed_music_ready);t->count=1;t->touches[0].x=typed_music_x;t->touches[0].y=typed_music_y;import_touch_step=1;import_touch_last=loops;}
  else if(loops>=import_touch_last+4){int x=0,y=0;
   if(import_touch_step==1&&import_device_ready){x=700;y=40;}
   else if(import_touch_step==2&&import_files_ready){x=100;y=650;}
   else if(import_touch_step==3&&import_review_ready){x=100;y=650;}
   else if(import_touch_step==4&&import_result_ready){x=1100;y=650;}
   else if(import_touch_step==5&&import_closed_ready){x=100;y=155;}
   else if(import_touch_step==6&&import_row_focus){x=100;y=155;}
   if(x){t->count=1;t->touches[0].x=x*typed_touch_w/1280;t->touches[0].y=y*typed_touch_h/720;import_touch_step++;import_touch_last=loops;}
  }
 }
 else if(mode("touch_music")){if(loops==7){assert(typed_music_ready);t->count=1;t->touches[0].x=typed_music_x;t->touches[0].y=typed_music_y;}
  else if(loops==11||loops==15||loops==19||loops==23||loops==27||loops==31){int x=loops==11?760:loops==15?70:1080,y=loops==11?90:loops==15?190:loops==19?650:40;t->count=1;t->touches[0].x=x*typed_touch_w/1280;t->touches[0].y=y*typed_touch_h/720;}
 }
 else if(mode("touch_cancel")||mode("touch_swipe")||mode("touch_hold")||mode("touch_compete")){if(loops==7||(mode("touch_hold")&&loops>=8&&loops<=14)){assert(fixture_pixel_ready);t->count=1;t->touches[0].x=fixture_x;t->touches[0].y=fixture_y;}else if(loops==8&&mode("touch_cancel")){t->count=2;t->touches[0].x=fixture_x;t->touches[0].y=fixture_y;}else if(loops==8&&mode("touch_swipe")){t->count=1;t->touches[0].x=fixture_x+100*typed_touch_w/1280;t->touches[0].y=fixture_y;}}
 else if(loops==4){t->count=1;assert(fixture_pixel_ready);t->touches[0].x=fixture_x;t->touches[0].y=fixture_y;}
 return 1;}

/* Recording-only stubs. Dedicated plugin adapter test exercises supported API. */
Result henGetRunningPluginName(Service*h,u32 i,HenPluginName*n){(void)h;(void)i;(void)n;return 1;}
Result henGetPluginProcess(Service*h,const HenPluginName*n,HenPluginProcess*p){(void)h;(void)n;(void)p;return 1;}
Result henRunPluginAction(Service*h,const HenPluginName*n,HenPluginAction a){(void)h;(void)n;(void)a;return 1;}
Result henGetPluginActionStatus(Service*h,HenPluginActionStatus*s){(void)h;(void)s;return 1;}

/* Synthetic HID input state, never actual controller or pairing access. */
static bool controller_native_mode(void){return mode("controller_status")||mode("vapp_controller_library")||mode("vapp_controller_resume")||mode("vapp_search_controller")||mode("vapp_controller_toolbar_open");}
void*hidGetSharedmemAddr(void){return controller_native_mode()?&win:NULL;}
u32 hidGetNpadStyleSet(HidNpadIdType id){assert(controller_native_mode());controller_queries++;return id==HidNpadIdType_No1?HidNpadStyleTag_NpadFullKey:id==HidNpadIdType_Handheld?HidNpadStyleTag_NpadHandheld:0;}
static size_t controller_state(HidNpadIdType id,HidNpadCommonState*s,size_t n){assert(controller_native_mode()&&n==1);s->sampling_number=42;s->buttons=HidNpadButton_B|HidNpadButton_L;s->analog_stick_l=(HidAnalogStickState){-12000,5000};s->analog_stick_r=(HidAnalogStickState){100,22000};s->attributes=id==HidNpadIdType_No1?HidNpadAttribute_IsConnected|HidNpadAttribute_IsWired:HidNpadAttribute_IsConnected|HidNpadAttribute_IsLeftConnected|HidNpadAttribute_IsRightConnected;return 1;}
size_t hidGetNpadStatesFullKey(HidNpadIdType id,HidNpadCommonState*s,size_t n){return controller_state(id,s,n);}
size_t hidGetNpadStatesHandheld(HidNpadIdType id,HidNpadCommonState*s,size_t n){return controller_state(id,s,n);}
size_t hidGetNpadStatesJoyDual(HidNpadIdType id,HidNpadCommonState*s,size_t n){return controller_state(id,s,n);}
size_t hidGetNpadStatesJoyLeft(HidNpadIdType id,HidNpadCommonState*s,size_t n){return controller_state(id,s,n);}
size_t hidGetNpadStatesJoyRight(HidNpadIdType id,HidNpadCommonState*s,size_t n){return controller_state(id,s,n);}
size_t hidGetNpadStatesSystemExt(HidNpadIdType id,HidNpadCommonState*s,size_t n){return controller_state(id,s,n);}
size_t hidGetNpadStatesSystem(HidNpadIdType id,HidNpadCommonState*s,size_t n){return controller_state(id,s,n);}
size_t hidGetNpadStatesGc(HidNpadIdType id,HidNpadGcState*s,size_t n){HidNpadCommonState c={0};size_t count=controller_state(id,&c,n);s->attributes=c.attributes;return count;}
void hidGetNpadPowerInfoSingle(HidNpadIdType id,HidPowerInfo*s){assert(id==HidNpadIdType_No1);controller_power_queries++;*s=(HidPowerInfo){.is_powered=true,.battery_level=3};}
void hidGetNpadPowerInfoSplit(HidNpadIdType id,HidPowerInfo*l,HidPowerInfo*r){assert(id==HidNpadIdType_Handheld);controller_power_queries++;*l=(HidPowerInfo){.is_charging=true,.battery_level=2};*r=(HidPowerInfo){.battery_level=4};}

__attribute__((destructor)) static void account_report(void){if(account_route_mode()){assert(account_done&&account_open_frames&&account_cycles==3&&account_pointer_phase==4&&!account_visible&&!loads&&!system_launches&&!atomic_load(&runtime_reads));if(mode("account_music_route"))assert(account_playing&&audio_nonzero&&account_pcm_end>account_pcm_start);puts("ACCOUNT_ROUTE controller, touch, mouse, exact return and no account action verified");}}

__attribute__((destructor)) static void group_report(void){if(group_route_mode()){assert(group_done&&group_pointer_step==4&&group_pos1>group_pos0&&!loads&&!system_launches);puts("MUSIC_GROUP actual decoded tags, exact artist/album, clear, controller/touch/mouse, uninterrupted PCM verified");}}
