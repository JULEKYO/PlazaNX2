/* SPDX-License-Identifier: ISC
 * Clean rewrite native graphics binding. Standalone diagnostic, not HBMenu. */
#include <switch.h>
#ifndef __SWITCH2__
#error "Official Switch 2 libounce required"
#endif
#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "session.h"
#include "navigation_state.h"
#include "home_placement.h"
#include "home_placement_view.h"
#include "home_toolbar.h"
#include "rom_screen_switch2.h"
#include "direct_drag.h"
#include "brerun_link_view.h"
#include "cartridge.h"
#include "cartridge_ns.h"
#include "file_browser.h"
#include "file_browser_view.h"
#include "file_ops_panel.h"
#include "diagnostics.h"
#include "diagnostics_view.h"
#include "controller_status_view.h"
#include "developer_overlay.h"
#include "library_view.h"
#include "launch.h"
#include "appearance.h"
#include "raster.h"
#ifdef PLZ_FTP_NATIVE
#include "native_ftp_worker_switch2.h"
#include "transfer_view.h"
#endif
#define PLZ_ADVANCED_ROWS 6u
#ifdef PLZ_GPU_RENDERER
#include "gpu_window_switch2.h"
#endif
#include "update_view.h"
#include "local_update_view.h"
#include "release_transport.h"
#include "organization_view.h"
#include "installed_ns.h"
#include "system_switch2.h"
#include "cpu_metrics_switch2.h"
#include "system_view.h"
#include "icon_cache.h"
#include "artwork_cache.h"
#include "icon_override.h"
#include "audio_view.h"
#include "local_player_view.h"
#include "service_view.h"
#include "album_art_worker.h"
#include "stream_view.h"
#include "preferences.h"
#include "layout_config.h"
#include "pointer_switch2.h"
#include "hot_reload_switch2.h"
#include "plugins_switch2.h"
#include "background.h"
#include "background_worker.h"
#include "worker_signal.h"
#include "worker_core.h"
#include "pc_runtime_view.h"
#include "steam_library_view.h"
#include "showcase/home.h"
#include "store_view.h"
#include "accessibility.h"
#include "search_view.h"
#include "controls.h"
#include "tutorial.h"
#include "time_capsule_view.h"
#ifndef PLZ_FRAME_WIDTH
#define PLZ_FRAME_WIDTH 1920
#define PLZ_FRAME_HEIGHT 1080
#endif
static int frame_width=PLZ_FRAME_WIDTH,frame_height=PLZ_FRAME_HEIGHT;
#define CONFIG_ROOT "sdmc:/switch/Plaza-NX2"
#define CONFIG_DIR CONFIG_ROOT "/config"
/* Single icon worker; all cache slots and visual pointers stay on render
   thread. Only immutable job copies cross the mutex. No filesystem or NS
   query is performed while holding the lock or the framebuffer. */
typedef struct {
 Thread thread;Mutex lock;PlzWorkerSignal wake;bool stop,pending,busy,ready,allow_source,retryable,repair_requested,repair_done,repair_ok;PlzArtworkCacheStats stats;
 PlzIconJob job,finished;PlzIcon decoded;unsigned char input[256u*1024u];
 bool audit_pending;uint64_t audit_request,audit_complete;PlzEntry audit_entry;PlzArtworkReport audit_report;
} IconWorker;
static void icon_worker_main(void*arg){
 IconWorker*w=arg;PlzInstalledNs*ns=NULL;bool ns_attempted=false;PlzArtworkCache*disk=plz_artwork_cache_open(CONFIG_ROOT,"sdmc:/",PLZ_ARTWORK_CACHE_LIMIT);unsigned writes=0;
 PlzArtworkCacheStats first_stats=plz_artwork_cache_stats(disk);mutexLock(&w->lock);w->stats=first_stats;mutexUnlock(&w->lock);
 for(;;){
  mutexLock(&w->lock);while(!w->stop&&!w->pending&&!w->repair_requested&&!w->audit_pending)plz_worker_signal_wait(&w->wake,&w->lock);bool stop=w->stop,pending=w->pending,allow=w->allow_source,repair=w->repair_requested,audit=w->audit_pending;PlzIconJob job=w->job;w->repair_requested=false;
  PlzEntry audit_entry={0};uint64_t audit_request=w->audit_request;
  if(audit){audit_entry=w->audit_entry;w->audit_pending=false;}
  if(pending)w->pending=false;
  mutexUnlock(&w->lock);
  if(stop)break;
  if(repair){bool ok=disk&&plz_artwork_cache_clear(disk);PlzArtworkCacheStats measured=plz_artwork_cache_stats(disk);mutexLock(&w->lock);w->repair_ok=ok;w->repair_done=true;w->stats=measured;mutexUnlock(&w->lock);}
  if(audit){
   PlzArtworkReport report={0};size_t bytes=0;
   if(plz_icon_override_read_report(CONFIG_ROOT,&audit_entry,w->input,sizeof w->input,&bytes,&report)){
    bool valid=plz_icon_dimensions(w->input,bytes,&report.width,&report.height)&&plz_icon_encoded_valid(w->input,bytes,true);
    report.state=valid?PLZ_ARTWORK_DECODED:PLZ_ARTWORK_CORRUPT;
   }
   mutexLock(&w->lock);if(w->audit_request==audit_request&&!w->stop){w->audit_complete=audit_request;w->audit_report=report;}mutexUnlock(&w->lock);
  }
  if(!pending)continue;
  w->decoded.w=w->decoded.h=0;bool retryable=false;size_t n=0;
  bool valid=plz_icon_override_read(CONFIG_ROOT,&job.entry,w->input,sizeof w->input,&n)&&plz_icon_decode(w->input,n,&w->decoded);
  if(!valid&&allow&&disk&&!job.force_refresh&&(job.entry.icon_available||job.entry.kind==PLZ_HOME_BREW||job.entry.kind==PLZ_NUP_INVENTORY))valid=plz_artwork_cache_read(disk,&job.entry,&w->decoded,NULL);
  if(!valid&&allow&&job.entry.icon_available){
   PlzArtworkToken token;bool cacheable=disk&&plz_artwork_cache_source(disk,&job.entry,&token);
   n=0;bool loaded=false;
   if(job.entry.kind==PLZ_HOME_BREW)loaded=plz_scan_read_nro_icon("sdmc:/",job.entry.path,w->input,sizeof w->input,&n);
   else if(job.entry.kind==PLZ_NUP_INVENTORY)loaded=plz_scan_read_nup_icon("sdmc:/",job.entry.path,w->input,sizeof w->input,&n);
   else if(job.entry.kind==PLZ_INSTALLED_TITLE){uint64_t id=0;if(!ns_attempted){ns=plz_installed_ns_open_icons();ns_attempted=true;}if(ns&&plz_installed_id(job.entry.path,&id))(void)plz_installed_ns_decode_icon(ns,id,&w->decoded);}
   if(loaded)(void)plz_icon_decode(w->input,n,&w->decoded);
   retryable=job.entry.icon_available&&!loaded&&!w->decoded.w;
   if(cacheable&&w->decoded.w&&w->decoded.h&&plz_artwork_cache_store(disk,&job.entry,&token,&w->decoded))writes++;
  }else if(!valid&&allow&&disk){PlzArtworkToken token;if(plz_artwork_cache_source(disk,&job.entry,&token))(void)plz_artwork_cache_store_metadata(disk,&job.entry,&token);}
  if(writes>=8){PlzArtworkCacheStats measured=plz_artwork_cache_stats(disk);mutexLock(&w->lock);w->stats=measured;mutexUnlock(&w->lock);writes=0;}
  mutexLock(&w->lock);w->finished=job;w->retryable=retryable;w->ready=true;mutexUnlock(&w->lock);
 }
 plz_installed_ns_close(ns);plz_artwork_cache_close(disk);
}
static IconWorker*icon_worker_open(void){
 IconWorker*w=calloc(1,sizeof*w);if(!w)return NULL;mutexInit(&w->lock);if(!plz_worker_signal_init(&w->wake)){free(w);return NULL;}
 if(R_FAILED(plz_worker_create(&w->thread,icon_worker_main,w,0x10000,0x2d,PLZ_WORKER_ICON))){plz_worker_signal_drop(&w->wake);free(w);return NULL;}
 if(R_FAILED(threadStart(&w->thread))){threadClose(&w->thread);plz_worker_signal_drop(&w->wake);free(w);return NULL;}return w;
}
static void icon_worker_close(IconWorker*w){if(!w)return;mutexLock(&w->lock);w->stop=true;w->pending=false;plz_worker_signal_notify(&w->wake);mutexUnlock(&w->lock);(void)threadWaitForExit(&w->thread);(void)threadClose(&w->thread);plz_worker_signal_drop(&w->wake);free(w);}
typedef struct {
 PlzVisualEntry *visual;PlzFolderSummary *folder_summary;
 const PlzEntry **entry;
 size_t count,selected;size_t display_rows[PLZ_HOME_SLOT_MAX];PlzHomePlacement*placement;PlzHomePlacementView placement_view;PlzBreRunAssociations*brerun_links;PlzBreRunLinkView brerun_link_view;bool brerun_links_writable;bool placement_dirty,placement_edit,show_placement,config_writable;uint64_t placement_save_tick,discovery_save_tick;
 uint64_t last_candidates,last_entries_tick;
 size_t last_installed_revision;
 PlzInstalledCatalog installed;
 PlzInstalledNs*ns;PlzCartridge cartridge;bool show_card_dialog;uint64_t card_target,card_last_poll;PlzCardStatus card_dialog_status;
 struct {uint64_t id,checked_ns;PlzCardSource source;} card_sources[PLZ_CARD_HISTORY_LIMIT];size_t card_sources_count,card_library_saved_count;
 PlzFileBrowser*browser;PlzRomScreen*rom_screen;bool show_rom,rom_from_library;PlzFileOpsPanel*fileops;PlzDiagnostics diagnostics;PlzDiagnosticsView diagnostics_view;bool show_diagnostics,show_diag_category,show_discovery,discovery_show_names,repairing_artwork;unsigned diag_selected;size_t discovery_page;uint64_t diag_tick;PlzControllerStatus controllers;PlzControllerStatusView controller_view;bool show_controller_status,controller_virtual;
 PlzSystemDevice system_device;PlzCpuMeter*cpu_meter;
 PlzSystemStatus system_status;
 PlzIconCache*icons;IconWorker*icon_worker;PlzRasterWorker*raster_worker;
 uint64_t artwork_audit;char artwork_audit_identity[PLZ_PATH_CAP];PlzArtworkReport artwork_report;
#ifdef PLZ_GPU_RENDERER
 PlzGpuWindow*gpu;PlzGpuStats gpu_stats;
#endif
 PlzBackground background,wallpaper_preview;PlzBackgroundWorker*background_worker,*wallpaper_worker;
 PlzWallpaperChoices wallpaper_choices;unsigned wallpaper_selected;bool wallpaper_open;
 PlzPointerDevice pointer;PlzPointerClick pointer_click;PlzPointerEvent pointer_event;bool pointer_options;
 struct {PlzPointerSource source;bool down,released,main,had_tile,valid,dragged;size_t slot;int x,y,start_x,start_y;uint64_t started,ended;PlzViewKind kind;uint32_t folder;PlzDirectIdentity id;} contact;
 PlzAudioDevice*audio;PlzAudioPreferences audio_pref,audio_saved;
 bool show_audio,audio_from_settings,show_player;unsigned audio_selected;PlzLocalView player_view;PlzAlbumWorker*album_worker;PlzAlbumThumb*album_thumb;char album_relative[PLZ_ALBUM_PATH];uint64_t album_generation,album_catalog_generation;PlzAlbumState album_state;
 PlzLayoutSpec layout,layout_editing;size_t layout_selected;bool show_layout,layout_invalid;
 bool show_system,recovery,reload_confirm;bool show_kaihen,plugin_confirm; unsigned kaihen_selected;PlzPlugins*plugins;PlzPluginSnapshot plugin_snapshot;PlzPluginAction plugin_action;uint64_t plugin_generation;char plugin_target[PLZ_PLUGIN_NAME_CAP];bool diagnostics_from_settings,diagnostics_virtual,browser_virtual,store_virtual,theme_virtual;PlzDirectDrag direct_drag;size_t direct_prior_slot;uint32_t direct_prior_folder;char direct_prior_path[PLZ_PATH_CAP];bool direct_prior_valid,direct_extended,background_attempted;PlzHomeToolbar toolbar;PlzToolbarEditor toolbar_editor;PlzToolbarPresentation toolbar_presentation;bool toolbar_dirty,toolbar_writable;char toolbar_launch[PLZ_PATH_CAP];PlzHotReload*hot_reload;PlzRuntimeView runtime_view;PlzRuntimeWorker*runtime_worker;bool runtime_virtual;PlzSteamView steam_library;PlzServiceView service;bool transfer_virtual,store_home_origin,runtime_home_origin,update_home_origin;
 PlzLibraryView library_view,folder_return;bool folder_return_valid,nav_pending,home_focus_pending,virtual_pin_writable,history_virtual;PlzVirtualOrganization virtual_org;PlzNavigationState nav_saved;
 bool multi_active,multi_pick;size_t multi_count,multi_target;char multi_ids[128][PLZ_PATH_CAP];
 PlzSearchPanel search;PlzAccessibility accessibility,access_editing;size_t access_selected;
 PlzControls controls,controls_editing;size_t controls_selected;PlzTutorialPreferences tutorial_pref;PlzTutorialScreen tutorial;uint64_t held_direction,repeat_next;
 PlzDeveloperOverlay profile,profile_editing;size_t profile_selected;bool show_profile_editor;
 bool show_access,show_advanced,show_about,show_theme_assets,show_controls,show_profile,restore_confirm,library_from_settings,theme_assets_from_settings,show_transfer;
#ifdef PLZ_FTP_NATIVE
 PlzNativeFtpWorker*transfer_worker;bool transfer_reveal,transfer_leave;
#endif
 unsigned advanced_selected,theme_asset_selected;
 bool theme_geometry_checked;PlzLayoutResult theme_geometry_result;
 uint64_t frame_ns,scan_ns,paint_ns,present_ns,previous_frame_tick,selection_tick;size_t previous_selected;PlzToolbarFocusMotion toolbar_focus_motion;PlzMenuLayout last_visual_layout;bool last_visual_valid,scene_seen;uint64_t scene_key,scene_tick,feedback_tick;char feedback_identity[PLZ_PATH_CAP];
 PlzAppearance appearance,editing;
 PlzCustomColors palette_preset;PlzAppearanceResult palette_preset_result;
 PlzColorEditor editor;
 bool show_editor,show_settings,show_updates,show_library_picker,show_themes,theme_from_settings,editor_from_themes,layout_from_themes,dock_focus;unsigned dock_selected,picker_selected,theme_selected;
 unsigned settings_selected,storage_selected,about_selected;PlzHistoryView history;bool category_reset_confirm;
 PlzUpdateCenter updates;PlzLocalUpdateView local_update;bool update_virtual;
 PlzOrganization organization;
 PlzReleaseTransport *release_check;
 PlzStoreView store;
 bool show_stream;PlzStreamWorker*stream_worker;PlzStreamView stream_view;PlzStreamSnapshot stream_snapshot;
 bool update_network;
 char notice[128],inventory_notice[128];
} View;
#ifdef PLZ_GPU_RENDERER
static void gpu_icon_observe(void*ctx,const PlzIcon*i,bool published){PlzGpuPaint*p=ctx;if(published)(void)plz_gpu_image_register(p,i->rgba,i->w,i->h,1);else plz_gpu_image_forget(p,i->rgba);}
static void gpu_museum_observe(void*ctx,const uint8_t*p,unsigned w,unsigned h,bool published){PlzGpuPaint*gpu=ctx;if(published)(void)plz_gpu_image_register(gpu,p,w,h,1);else plz_gpu_image_forget(gpu,p);}
static void gpu_background_forget(View*v){if(v&&v->gpu&&v->background.rgba)plz_gpu_image_forget(plz_gpu_window_paint(v->gpu),v->background.rgba);}
#endif
static void history_media_setup(View*v){
 (void)plz_history_view_media_root(&v->history,CONFIG_ROOT);
#ifdef PLZ_GPU_RENDERER
 if(v->gpu)plz_history_view_media_observer(&v->history,gpu_museum_observe,plz_gpu_window_paint(v->gpu));
#endif
}
static void background_request(View*v,bool force){
 if(!v||v->recovery)return;
 if(!v->background_worker)v->background_worker=plz_background_worker_open(CONFIG_ROOT,"sdmc:/config/plazanx2/wallpaper.jpg");

#ifdef PLZ_GPU_RENDERER
 gpu_background_forget(v);
#endif
 v->background=(PlzBackground){0};if(!v->background_worker)return;
 unsigned w=frame_width,h=frame_height;
 if((uint64_t)w*PLZ_VIEW_H>(uint64_t)h*PLZ_VIEW_W)w=h*PLZ_VIEW_W/PLZ_VIEW_H;else h=w*PLZ_VIEW_H/PLZ_VIEW_W;
 bool custom=v->layout.enabled&&!plz_layout_is_original_grid(&v->layout);
 unsigned slot=v->wallpaper_choices.slots[v->appearance.style];
 if(slot)(void)plz_background_worker_inbox(v->background_worker,v->appearance.style,custom,slot,false,w,h,force);
 else (void)plz_background_worker_request(v->background_worker,v->appearance.style,custom,NULL,w,h,force);
}
static void background_reload(View*v){background_request(v,false);}
static void wallpaper_preview_clear(View*v){
#ifdef PLZ_GPU_RENDERER
 if(v->gpu&&v->wallpaper_preview.rgba)plz_gpu_image_forget(plz_gpu_window_paint(v->gpu),v->wallpaper_preview.rgba);
#endif
 v->wallpaper_preview=(PlzBackground){0};
}
static void wallpaper_preview_request(View*v,unsigned slot){
 wallpaper_preview_clear(v);v->wallpaper_selected=slot;
 if(!slot||v->recovery)return;
 if(!v->wallpaper_worker)v->wallpaper_worker=plz_background_worker_open(CONFIG_ROOT,NULL);
 if(v->wallpaper_worker)(void)plz_background_worker_inbox(v->wallpaper_worker,v->appearance.style,false,slot,true,432,243,true);
}
static void background_stop(View*v){if(v){
#ifdef PLZ_GPU_RENDERER
 gpu_background_forget(v);
#endif
 plz_background_worker_close(v->background_worker);v->background_worker=NULL;v->background=(PlzBackground){0};wallpaper_preview_clear(v);plz_background_worker_close(v->wallpaper_worker);v->wallpaper_worker=NULL;v->wallpaper_open=false;}}
static bool ensure_directory(const char *path){
 struct stat s;
 if(mkdir(path,0777)!=0&&errno!=EEXIST)return false;
 return stat(path,&s)==0&&S_ISDIR(s.st_mode);
}
static const char*view_name(PlzViewKind k){
 switch(k){case PLZ_VIEW_SEARCH:return "Search";case PLZ_VIEW_HOME:return "Home";case PLZ_VIEW_ALL:return "All";case PLZ_VIEW_HOMEBREW:return "Homebrew";case PLZ_VIEW_GAMES:return "Games";case PLZ_VIEW_FAVOURITES:return "Favourites";case PLZ_VIEW_HIDDEN:return "Hidden";case PLZ_VIEW_FOLDERS:return "Folders";case PLZ_VIEW_FOLDER:return "Folder";case PLZ_VIEW_SWITCH1:return "Switch Games";case PLZ_VIEW_SWITCH2:return "Switch 2 Games";case PLZ_VIEW_UNKNOWN_GAMES:return "Unknown games";default:return "All";}
}
static size_t display_row(const View*v,size_t slot){return v&&slot<v->count?v->display_rows[slot]:PLZ_HOME_EMPTY;}
static const PlzFolder*display_folder(View*v,const PlzLibrary*l,size_t slot){size_t row=display_row(v,slot);return row!=PLZ_HOME_EMPTY?plz_library_view_folder(&v->library_view,l,row):NULL;}
static void display_choose(View*v,size_t slot){if(slot>=v->count)return;v->selected=slot;size_t row=display_row(v,slot);if(row!=PLZ_HOME_EMPTY)(void)plz_library_view_choose(&v->library_view,row);}
static bool placement_save(View*v){if(!v->config_writable||!v->placement)return false;bool ok=plz_home_placement_save(v->placement,CONFIG_DIR)==PLZ_CONFIG_OK;if(ok)v->placement_dirty=false;v->placement_save_tick=armTicksToNs(armGetSystemTick());return ok;}
static void entries_impl(View*v,PlzSession*s,bool rebuild){
 PlzLibrary*l=plz_session_library(s);
 v->last_visual_valid=false;v->toolbar_dirty=true;
 /* A discovery refresh can change a compact row identity even if its number is unchanged. */
 if(v->show_placement&&v->placement_edit&&v->placement_view.source!=SIZE_MAX){plz_home_placement_view_begin_edit(&v->placement_view,v->selected);snprintf(v->notice,sizeof v->notice,"Library changed - pick tile again");}
 plz_pointer_reset(&v->pointer_click);
 if(v->nav_pending&&plz_navigation_restore_organization(&v->nav_saved,l,&v->library_view,!v->recovery,&v->virtual_org)==PLZ_NAV_EXACT){v->nav_pending=false;rebuild=false;}
 if(!v->recovery&&!v->library_view.home_emulators){v->library_view.home_emulators=true;rebuild=true;}
 PlzVirtualOrganization prior_virtual=plz_library_view_virtual_state(&v->library_view);
 if(v->library_view.virtual_enabled!=!v->recovery||prior_virtual.home!=v->virtual_org.home||prior_virtual.favourites!=v->virtual_org.favourites||memcmp(prior_virtual.folder,v->virtual_org.folder,sizeof prior_virtual.folder)){v->library_view.virtual_enabled=!v->recovery;plz_library_view_virtual_org(&v->library_view,&v->virtual_org);rebuild=true;}
 if(rebuild&&!plz_library_view_rebuild(&v->library_view,l))plz_library_view_select(&v->library_view,l,PLZ_VIEW_HOME,0);
 if(v->nav_pending&&v->nav_saved.kind==PLZ_VIEW_HOME&&v->nav_saved.selected_folder==PLZ_FOLDER_AUTO_EMULATORS){
  for(size_t i=0;i<v->library_view.count;i++){const PlzFolder*f=plz_library_view_folder(&v->library_view,l,i);if(plz_library_view_is_emulator_folder(f)){v->library_view.selected=i;v->nav_pending=false;break;}}
 }
 /* If the built-in catalog is explicitly unpinned, prefer the first
    discovered app. Otherwise retain the first Home tile and avoid jumping
    past the entire built-in catalog as background discovery finishes. */
 if(v->home_focus_pending&&v->library_view.kind==PLZ_VIEW_HOME){
  for(size_t i=0;i<v->library_view.count;i++){if(plz_library_view_entry(&v->library_view,l,i)){v->library_view.selected=i;v->home_focus_pending=false;break;}}
 }
 size_t prior_slot=v->selected,compact_sel=v->library_view.selected;
 v->count=v->library_view.count;
 if(v->library_view.kind==PLZ_VIEW_HOME&&v->placement&&!v->recovery){bool changed=false;size_t display_count=0;if(plz_home_placement_build(v->placement,v->appearance.style,&v->library_view,l,v->display_rows,&display_count,&changed)){v->count=display_count;v->placement_dirty|=changed;}else{for(size_t i=0;i<PLZ_HOME_SLOT_MAX;i++)v->display_rows[i]=i<v->count?i:SIZE_MAX;snprintf(v->notice,sizeof v->notice,"Layout limit; showing automatic order");}}
 else for(size_t i=0;i<v->count;i++)v->display_rows[i]=i;
 if((v->placement_edit||v->direct_extended)&&v->library_view.kind==PLZ_VIEW_HOME){PlzMenuLayout menu;if(plz_menu_layout_config(v->appearance.style,v->count,prior_slot,&v->layout,&menu)&&menu.capacity){size_t extended=((v->count+menu.capacity-1)/menu.capacity+1)*menu.capacity;if(extended>PLZ_HOME_SLOT_MAX)extended=PLZ_HOME_SLOT_MAX;for(size_t i=v->count;i<extended;i++)v->display_rows[i]=PLZ_HOME_EMPTY;v->count=extended;}}
 v->selected=v->count?0:0;
 if((v->placement_edit||v->direct_extended)&&prior_slot<v->count)v->selected=prior_slot;
 else for(size_t i=0;i<v->count;i++)if(v->display_rows[i]==compact_sel){v->selected=i;break;}
 v->last_entries_tick=armTicksToNs(armGetSystemTick());v->last_candidates=plz_session_scan_stats(s).candidates;v->last_installed_revision=v->installed.revision;
 for(size_t i=0;i<v->count;i++){
  size_t row=display_row(v,i);const PlzEntry*e=row==PLZ_HOME_EMPTY?NULL:plz_library_view_entry(&v->library_view,l,row);
  const PlzFolder*f=display_folder(v,l,i);
  v->entry[i]=e;
  v->folder_summary[i]=(PlzFolderSummary){0};
  if(f){v->folder_summary[i].visible_count=SIZE_MAX;v->visual[i]=(PlzVisualEntry){f->name,"Virtual folder",f->color?f->color:0xb38b42,plz_org_folder_symbol(f->icon),false,NULL,0,0,plz_library_folder_style(l)+1};continue;}
  const PlzVirtualApp*app=plz_library_view_virtual(&v->library_view,row);
  if(app){v->visual[i]=(PlzVisualEntry){app->title,app->summary,app->id==PLZ_VAPP_SPOTIFY?0x167d51:app->id==PLZ_VAPP_DISCORD?0x475db4:app->id==PLZ_VAPP_MOONLIGHT?0x136b78:app->id==PLZ_VAPP_TRANSFER?0x365a6e:app->id==PLZ_VAPP_HISTORY?0x8e6e45:app->id==PLZ_VAPP_FILES?0x267d77:app->id==PLZ_VAPP_MONITOR?0x61549c:app->id==PLZ_VAPP_STORE?0x2d687f:app->id==PLZ_VAPP_CONTROLLER?0x315e89:app->id==PLZ_VAPP_UPDATES?0x286d74:app->id==PLZ_VAPP_ADDONS?0x866044:(app->id==PLZ_VAPP_PC_CENTER||app->id==PLZ_VAPP_RUNTIME)?0x3c617f:app->id==PLZ_VAPP_STEAM_LIBRARY?0x415b9b:0x88587e,app->id==PLZ_VAPP_SPOTIFY?"SPOTIFY":app->id==PLZ_VAPP_DISCORD?"DISCORD":app->id==PLZ_VAPP_MOONLIGHT?"MOONLIGHT":app->id==PLZ_VAPP_TRANSFER?"TRANSFER":app->id==PLZ_VAPP_HISTORY?"HISTORY":app->id==PLZ_VAPP_FILES?"FILES":app->id==PLZ_VAPP_MONITOR?"MONITOR":app->id==PLZ_VAPP_STORE?"STORE":app->id==PLZ_VAPP_CONTROLLER?"CONTROLLER":app->id==PLZ_VAPP_UPDATES?"UPDATES":app->id==PLZ_VAPP_ADDONS?"ADDONS":(app->id==PLZ_VAPP_PC_CENTER||app->id==PLZ_VAPP_RUNTIME)?"PC_CENTER":app->id==PLZ_VAPP_STEAM_LIBRARY?"STEAM_META":"THEMES",plz_virtual_org_favourite(&v->virtual_org,app->id),NULL,0,0,0};plz_showcase_tile(&v->visual[i]);continue;}
  if(!e){v->visual[i]=(PlzVisualEntry){0};continue;}
  bool hb=e->kind==PLZ_HOME_BREW,rom=e->kind==PLZ_ROM_SHORTCUT;
  const char*kind=rom?"ROM shortcut - artwork unknown":hb?"Homebrew NRO":e->kind==PLZ_INSTALLED_TITLE?(plz_installed_fresh(&v->installed,e->path)?(e->platform==PLZ_PLATFORM_SWITCH1?"Switch 1 system title":e->platform==PLZ_PLATFORM_SWITCH2?"Switch 2 system title":"System title"):"Cached system record"):e->content_only?"NUP content only":e->platform==PLZ_PLATFORM_SWITCH1?"Switch 1 inventory":e->platform==PLZ_PLATFORM_SWITCH2?"Switch 2 inventory":plz_entry_suggested_platform(e)==PLZ_PLATFORM_SWITCH2?"Switch 2 inventory - name match":"Game inventory - unknown";
  if(!hb&&!rom&&e->kind!=PLZ_INSTALLED_TITLE&&!e->content_only&&plz_brerun_association_lookup(v->brerun_links,e->path))kind="BreRun linked - recheck on Open";
  /* Keep actual supplied artwork and its backing color unchanged. Exact
     category tags only drive the no-art fallback, never launch eligibility. */
  const char*symbol=rom?"ROM":hb?"HB":e->kind==PLZ_INSTALLED_TITLE?(plz_installed_fresh(&v->installed,e->path)?"TITLE":"CACHED"):e->kind==PLZ_NUP_INVENTORY?(e->content_only?"NUPDATA":"NUP"):"ARCH";
  v->visual[i]=(PlzVisualEntry){plz_entry_display_name(e),kind,rom?0x76569a:hb?0x4879bb:0x556b78,symbol,e->favourite,NULL,0,0,0};
 }
}
static PlzCardSource card_source(const View*v,uint64_t id){for(size_t i=0;i<v->card_sources_count;i++)if(v->card_sources[i].id==id)return v->card_sources[i].source;return PLZ_CARD_SOURCE_UNKNOWN;}
static void entries(View*v,PlzSession*s){entries_impl(v,s,true);}
static void entries_current(View*v,PlzSession*s){entries_impl(v,s,false);}
static const PlzFolderSummary*visible_folder_summary(View*v,const PlzLibrary*l,size_t slot,const PlzFolder*f){
 PlzFolderSummary*out=&v->folder_summary[slot];if(out->visible_count==SIZE_MAX){*out=(PlzFolderSummary){0};if(plz_library_view_is_emulator_folder(f))out->visible_count=PLZ_ROM_SYSTEM_COUNT-1u;else{(void)plz_folder_summary(l,f->id,out);out->visible_count+=plz_virtual_org_folder_count(&v->virtual_org,f->id);}}return out;
}
static bool card_source_known(const View*v,uint64_t id){for(size_t i=0;i<v->card_sources_count;i++)if(v->card_sources[i].id==id)return v->card_sources[i].source!=PLZ_CARD_SOURCE_UNKNOWN||armTicksToNs(armGetSystemTick())-v->card_sources[i].checked_ns<2000000000u;return false;}
static void card_record_source(View*v,uint64_t id,PlzCardSource source){
 if(source==PLZ_CARD_SOURCE_PHYSICAL||source==PLZ_CARD_SOURCE_BOTH)(void)plz_card_remember(&v->cartridge,id);
 for(size_t i=0;i<v->card_sources_count;i++)if(v->card_sources[i].id==id){v->card_sources[i].source=source;v->card_sources[i].checked_ns=armTicksToNs(armGetSystemTick());return;}
 if(v->card_sources_count<PLZ_CARD_HISTORY_LIMIT){size_t i=v->card_sources_count++;v->card_sources[i].id=id;v->card_sources[i].source=source;v->card_sources[i].checked_ns=armTicksToNs(armGetSystemTick());}
}
static PlzCardStatus card_for_entry(View*v,const PlzEntry*e){uint64_t id=0;if(!e||e->kind!=PLZ_INSTALLED_TITLE||!plz_installed_id(e->path,&id))return(PlzCardStatus){0};return plz_card_status(&v->cartridge,id,card_source(v,id));}
static void card_tick(View*v,bool dir_ok){
 if(v->recovery||!v->ns)return;
 uint64_t now=armTicksToNs(armGetSystemTick());if(!v->card_last_poll||now-v->card_last_poll>=1000000000u){
  v->card_last_poll=now;PlzCardSnapshot before=v->cartridge.card;(void)plz_card_refresh(&v->cartridge,plz_card_ns_snapshot,v->ns);
  if(before.presence!=v->cartridge.card.presence||before.count!=v->cartridge.card.count||memcmp(before.ids,v->cartridge.card.ids,sizeof before.ids))v->card_sources_count=0;
 }
 /* One new visible/selected source query, never a full NS inventory rescan. */
 if(v->count&&v->selected<v->count){const PlzEntry*e=v->entry[v->selected];uint64_t id=0;
  if(e&&e->kind==PLZ_INSTALLED_TITLE&&plz_installed_id(e->path,&id)&&!card_source_known(v,id))card_record_source(v,id,plz_card_ns_source(v->ns,id));
  else{PlzMenuLayout l;if(plz_menu_layout_config(v->appearance.style,v->count,v->selected,&v->layout,&l))for(unsigned i=0;i<l.visible;i++){e=v->entry[l.start+i];if(e&&e->kind==PLZ_INSTALLED_TITLE&&plz_installed_id(e->path,&id)&&!card_source_known(v,id)){card_record_source(v,id,plz_card_ns_source(v->ns,id));break;}}}
 }
 if(dir_ok&&v->cartridge.dirty)(void)plz_card_save(CONFIG_DIR,&v->cartridge);
}
static void diagnostic_counts(View*v,PlzSession*s){
 PlzLibrary*l=plz_session_library(s);plz_diagnostics_library(&v->diagnostics,l);size_t recognized=0,validated=0,routes=0;bool brerun=false;const char*backend=plz_update_handoff_path(PLZ_UPDATE_BRERUN);
 for(size_t i=0;i<plz_entry_count(l);i++){const PlzEntry*e=plz_entry_at(l,i);bool fresh=plz_session_index_fresh(s,i);
  if(e->kind==PLZ_NUP_INVENTORY&&fresh){recognized++;if(plz_session_index_metadata_fresh(s,i))validated++;}
  if(e->kind==PLZ_HOME_BREW&&fresh){if(envHasNextLoad())routes++;if(backend&&!strcmp(e->path,backend))brerun=true;}
  if(e->kind==PLZ_INSTALLED_TITLE&&plz_installed_fresh(&v->installed,e->path))routes++;
 }
 PlzScanStats x=plz_session_scan_stats(s);plz_diagnostics_set(&v->diagnostics,PLZ_DIAG_NUP_RECOGNIZED,true,recognized);plz_diagnostics_set(&v->diagnostics,PLZ_DIAG_NUP_METADATA,true,validated);plz_diagnostics_set(&v->diagnostics,PLZ_DIAG_STANDARD_LAUNCH_SUPPORTED,true,routes);plz_diagnostics_set(&v->diagnostics,PLZ_DIAG_INSTALLED_SOURCE,v->ns!=NULL,v->installed.count);plz_diagnostics_set(&v->diagnostics,PLZ_DIAG_METADATA_CACHE_HITS,true,x.metadata_cache_hits);plz_diagnostics_set(&v->diagnostics,PLZ_DIAG_SCAN_VISITED,true,x.visited);plz_diagnostics_set(&v->diagnostics,PLZ_DIAG_SCAN_CANDIDATES,true,x.candidates);
 plz_diagnostics_brerun(&v->diagnostics,brerun?PLZ_DIAG_BRERUN_FOUND:plz_session_scan_state(s)==PLZ_SCAN_ACTIVE?PLZ_DIAG_BRERUN_UNKNOWN:PLZ_DIAG_BRERUN_NOT_FOUND);
 if(v->icon_worker){IconWorker*w=v->icon_worker;mutexLock(&w->lock);PlzArtworkCacheStats stats=w->stats;bool pending=w->busy||w->repair_requested;bool done=w->repair_done,ok=w->repair_ok;if(done)w->repair_done=false;mutexUnlock(&w->lock);
  plz_diagnostics_set(&v->diagnostics,PLZ_DIAG_CACHE_RECORDS,stats.known,stats.records);plz_diagnostics_set(&v->diagnostics,PLZ_DIAG_CACHE_BYTES,stats.known,stats.bytes);v->diagnostics.cache_partial=stats.known&&!stats.complete;plz_diagnostics_set(&v->diagnostics,PLZ_DIAG_ICON_PENDING,true,pending?1:0);
  if(done){v->repairing_artwork=false;snprintf(v->notice,sizeof v->notice,"%s",ok?"Artwork cache repaired":"Artwork cache repair incomplete");}
 }
 PlzBackgroundWorkerStatus bg=plz_background_worker_status(v->background_worker);plz_diagnostics_theme(&v->diagnostics,bg.state==PLZ_BG_WORKER_READY?PLZ_DIAG_THEME_VALID:bg.state==PLZ_BG_WORKER_MISSING?PLZ_DIAG_THEME_MISSING:bg.state==PLZ_BG_WORKER_INVALID?PLZ_DIAG_THEME_INVALID:PLZ_DIAG_THEME_UNKNOWN);
 PlzAudioDeviceStatus audio=plz_audio_device_status(v->audio);plz_diagnostics_audio(&v->diagnostics,!v->audio_pref.enabled?PLZ_DIAG_AUDIO_OFF:audio.state==PLZ_DEVICE_ERROR?PLZ_DIAG_AUDIO_ERROR:audio.state==PLZ_DEVICE_UNAVAILABLE?PLZ_DIAG_AUDIO_UNAVAILABLE:audio.state==PLZ_DEVICE_STARTING?PLZ_DIAG_AUDIO_STARTING:audio.music_active?PLZ_DIAG_AUDIO_PLAYING:PLZ_DIAG_AUDIO_UNKNOWN);
}
/* Capture the workload before opening the diagnostic modal. The existing
 * optional performance overlay owns CPU/thermal/GPU sampling; no new
 * services or worker startup is triggered by diagnostics itself. */
_Static_assert(PLZ_DIAG_CPU_CORES==PLZ_CPU_METRIC_CORES,"CPU diagnostics scope mismatch");
_Static_assert(PLZ_DIAG_CPU_WINDOW==PLZ_CPU_HISTORY,"CPU diagnostics window mismatch");
_Static_assert(PLZ_DIAG_TEMP_COUNT==PLZ_TEMP_COUNT,"Temperature diagnostics scope mismatch");
static void diagnostic_capture(View*v){
 if(!v||v->recovery)return;
 PlzCpuMetrics cpu=v->show_profile?plz_cpu_meter_read(v->cpu_meter):(PlzCpuMetrics){0};
 for(unsigned i=0;i<PLZ_DIAG_CPU_CORES;i++){PlzDiagCore c={.permission_known=cpu.mask_known,.permitted=cpu.permitted[i],.latest_known=cpu.valid[i],.samples=cpu.samples[i],.latest_tenths=cpu.percent_tenths[i],.average_tenths=cpu.average_tenths[i],.peak_tenths=cpu.peak_tenths[i]};(void)plz_diagnostics_core(&v->diagnostics,i,c);}
 uint64_t now=armTicksToNs(armGetSystemTick());bool thermal_fresh=v->show_profile&&v->system_device.thermal_polled&&now>=v->system_device.thermal_ns&&now-v->system_device.thermal_ns<=UINT64_C(5000000000);bool battery_fresh=v->system_device.polled&&now>=v->system_device.last_ns&&now-v->system_device.last_ns<=UINT64_C(2000000000);
 for(unsigned i=0;i<PLZ_DIAG_TEMP_COUNT;i++){PlzTemperature t=v->system_status.temperature[i];bool known=t.known&&(i==PLZ_TEMP_BATTERY?battery_fresh:thermal_fresh);(void)plz_diagnostics_temperature(&v->diagnostics,i,known,t.milli_celsius);}
 PlzDiagGpu sample={0};
#ifdef PLZ_GPU_RENDERER
 if(v->show_profile){PlzGpuTiming timing=plz_gpu_window_timing(v->gpu);sample=(PlzDiagGpu){timing.supported,timing.valid,timing.elapsed_ns,timing.frames_ago};}
#endif
 (void)plz_diagnostics_gpu(&v->diagnostics,sample);plz_diagnostics_capture(&v->diagnostics);
}
static void repair_artwork(View*v){
 if(!v->icon_worker||!v->icons)return;
 plz_icon_cache_clear(v->icons);v->repairing_artwork=true;
 mutexLock(&v->icon_worker->lock);v->icon_worker->repair_requested=true;v->icon_worker->repair_done=false;plz_worker_signal_notify(&v->icon_worker->wake);mutexUnlock(&v->icon_worker->lock);
}
static const char*save_status(PlzAppearanceResult r){
 switch(r){case PLZ_APPEAR_OK:return "Appearance saved";case PLZ_APPEAR_BACKUP:return "Appearance backup";case PLZ_APPEAR_MISSING:return "No appearance settings";case PLZ_APPEAR_INVALID:return "Appearance invalid: not overwritten";case PLZ_APPEAR_IO:return "Appearance I/O unavailable";case PLZ_APPEAR_EXISTS:return "Preset already exists";}return "Appearance unknown";
}
static bool loader_available(void*ctx){(void)ctx;return envHasNextLoad();}
static bool loader_set_next(void*ctx,const char*path,const char*argv){(void)ctx;return R_SUCCEEDED(envSetNextLoad(path,argv));}
static void release_stop(View*v){
 if(v->release_check){plz_release_transport_free(v->release_check);v->release_check=NULL;}
#ifdef PLZ_RELEASE_CURL
 if(v->update_network)socketExit();
#endif
 v->update_network=false;
}
static void release_begin(View*v){
#ifdef PLZ_FTP_NATIVE
 if(v->transfer_worker){snprintf(v->notice,sizeof v->notice,"Stop FTP before release checks");return;}
#endif
 if(v->release_check)return;
#ifdef PLZ_RELEASE_CURL
 if(R_SUCCEEDED(socketInitializeDefault())){
  v->update_network=true;v->release_check=plz_release_transport_start();
 }
#endif
 if(v->release_check){
  for(unsigned i=0;i<PLZ_UPDATE_COUNT;i++){v->updates.row[i].latest[0]=0;v->updates.row[i].status=PLZ_UPDATE_CHECKING;}
  snprintf(v->notice,sizeof v->notice,"Checking the official public release sources");
 }else{
  release_stop(v);for(unsigned i=0;i<PLZ_UPDATE_COUNT;i++)plz_update_error(&v->updates,(PlzUpdateComponent)i);
  snprintf(v->notice,sizeof v->notice,"Verified HTTPS transport unavailable");
 }
}
static void favourite_feedback(View*v,const char*identity,bool play_sound){
 if(!v||!identity||!*identity)return;
 snprintf(v->feedback_identity,sizeof v->feedback_identity,"%s",identity);
 v->feedback_tick=armTicksToNs(armGetSystemTick());
 if(play_sound&&v->accessibility.navigation_sfx)plz_audio_device_event(v->audio,v->appearance.style,PLZ_AUDIO_CONFIRM);
}
static void open_org(View*v,PlzLibrary*l){plz_org_open(&v->organization,&v->library_view,l);plz_org_brerun_remove_option(&v->organization,plz_brerun_association_lookup(v->brerun_links,v->organization.identity)!=NULL);}
static void brerun_link_action(View*v,PlzSession*s,PlzBreRunLinkOutcome r){if(r!=PLZ_BR_VIEW_CHANGED)return;bool linked=plz_brerun_association_lookup(v->brerun_links,v->brerun_link_view.inventory)!=NULL;bool saved=v->brerun_links_writable&&plz_brerun_associations_save(v->brerun_links,CONFIG_DIR)==PLZ_CONFIG_OK;snprintf(v->notice,sizeof v->notice,"%s%s",linked?"BreRun link created; A opens":"BreRun link removed",saved?"":" - not saved");entries(v,s);}
static void artwork_audit_request(View*v,const PlzEntry*entry,bool reload){
 if(!v||!entry||entry->kind==PLZ_ROM_SHORTCUT||v->recovery)return;
 IconWorker*w=v->icon_worker;
 if(reload)(void)plz_icon_cache_reload_entry(v->icons,entry);
 strcpy(v->artwork_audit_identity,entry->path);v->artwork_report=(PlzArtworkReport){.state=w?PLZ_ARTWORK_CHECKING:PLZ_ARTWORK_UNKNOWN};
 if(!w)return;
 mutexLock(&w->lock);if(++w->audit_request==0)w->audit_request=1;
 v->artwork_audit=w->audit_request;w->audit_entry=*entry;w->audit_pending=true;plz_worker_signal_notify(&w->wake);mutexUnlock(&w->lock);
}
static void artwork_audit_tick(View*v,PlzSession*s){
 if(v->organization.stage!=PLZ_ORG_INFO){v->artwork_audit_identity[0]=0;v->artwork_report=(PlzArtworkReport){0};return;}
 const PlzEntry*e=plz_entry_find(plz_session_library(s),v->organization.identity);if(!e||e->kind==PLZ_ROM_SHORTCUT||v->recovery)return;
 if(strcmp(v->artwork_audit_identity,e->path))artwork_audit_request(v,e,false);
 IconWorker*w=v->icon_worker;if(w){mutexLock(&w->lock);if(w->audit_complete==v->artwork_audit&&v->artwork_audit)v->artwork_report=w->audit_report;mutexUnlock(&w->lock);}
}
static const char*artwork_cache_status(View*v,const PlzEntry*e){
 switch(plz_icon_cache_state(v->icons,e)){
  case PLZ_ICON_READY:return "Current artwork cache: ready";
  case PLZ_ICON_FAILED:return "Current artwork cache: failed";
  case PLZ_ICON_QUEUED:case PLZ_ICON_LOADING:return "Current artwork cache: queued/loading";
  default:return "Current artwork cache: not loaded; returns to Home to display";
 }
}
static bool virtual_org_write(View*v,bool dir_ok){
 PlzVirtualOrganization next=plz_library_view_virtual_state(&v->library_view);
 bool saved=v->virtual_pin_writable&&dir_ok&&!v->recovery&&plz_virtual_org_save(CONFIG_DIR,&next)==PLZ_CONFIG_OK;
 if(saved)v->virtual_org=next;
 return saved;
}
static bool virtual_org_commit(View*v,PlzSession*s,PlzVirtualAppId id,unsigned action,bool dir_ok){
 bool saved=virtual_org_write(v,dir_ok);
 entries(v,s);
 if(saved&&action==PLZ_VIRTUAL_FAVOURITE){if(v->accessibility.navigation_sfx)plz_audio_device_event(v->audio,v->appearance.style,PLZ_AUDIO_CONFIRM);snprintf(v->notice,sizeof v->notice,"%s",plz_virtual_org_favourite(&v->virtual_org,id)?"Added to favourites":"Removed from favourites");}
 else snprintf(v->notice,sizeof v->notice,"%s",saved?"Plaza app organization saved":"Could not save Plaza app organization; previous values kept");
 return saved;
}
static void organization_result(View*v,PlzSession*s,PlzOrgOutcome r,bool dir_ok){
 if(r==PLZ_ORG_VIRTUAL_CHANGED){unsigned action=v->organization.pending==PLZ_ORG_FAVOURITE?PLZ_VIRTUAL_FAVOURITE:v->organization.pending==PLZ_ORG_MOVE||v->organization.pending==PLZ_ORG_REMOVE?PLZ_VIRTUAL_MOVE:PLZ_VIRTUAL_PIN;(void)virtual_org_commit(v,s,v->organization.virtual_id,action,dir_ok);return;}

 if(r==PLZ_ORG_BRERUN_LINK_REQUESTED||r==PLZ_ORG_BRERUN_UNLINK_REQUESTED){if(v->recovery||!v->brerun_links_writable)snprintf(v->notice,sizeof v->notice,"BreRun link configuration unavailable");else if(!plz_brerun_link_view_open(&v->brerun_link_view,s,v->brerun_links,v->organization.identity,r==PLZ_ORG_BRERUN_UNLINK_REQUESTED))snprintf(v->notice,sizeof v->notice,"Inventory entry unavailable");return;}
 if(r==PLZ_ORG_PLACEMENT_REQUESTED){v->show_placement=true;plz_home_placement_view_open(&v->placement_view,plz_home_placement_mode(v->placement,v->appearance.style),(v->direct_drag.undo_valid||plz_home_placement_can_undo(v->placement,v->appearance.style)),v->selected);return;}
 if(r==PLZ_ORG_RELOAD_ARTWORK_REQUESTED){const PlzEntry*e=plz_entry_find(plz_session_library(s),v->organization.identity);if(e&&plz_icon_cache_reload_entry(v->icons,e))snprintf(v->notice,sizeof v->notice,"Reloading selected artwork");return;}
 if(r==PLZ_ORG_MULTI_REQUESTED){v->multi_active=true;v->multi_count=0;v->dock_focus=false;snprintf(v->notice,sizeof v->notice,"Select multiple: A toggle, Y move, B cancel");return;}
 if(r==PLZ_ORG_CHANGED){
  PlzConfigResult saved=dir_ok?plz_session_save(s):PLZ_CONFIG_IO;
  if(saved==PLZ_CONFIG_OK&&v->organization.pending==PLZ_ORG_DELETE_FOLDER&&v->virtual_pin_writable){PlzVirtualOrganization next=v->virtual_org;if(plz_virtual_org_folder_deleted(&next,v->organization.folder)&&plz_virtual_org_save(CONFIG_DIR,&next)==PLZ_CONFIG_OK)v->virtual_org=next;}
  snprintf(v->notice,sizeof v->notice,"%s",saved==PLZ_CONFIG_OK?"Library changes saved":"Library changed in memory - not saved");
  if(v->organization.pending==PLZ_ORG_FAVOURITE){const PlzEntry*e=plz_entry_find(plz_session_library(s),v->organization.identity);if(e){favourite_feedback(v,e->path,false);snprintf(v->notice,sizeof v->notice,"%s%s",e->favourite?"Added to favourites":"Removed from favourites",saved==PLZ_CONFIG_OK?"":" - not saved");}}
  entries(v,s);
 }else if(r==PLZ_ORG_IMPORT_REQUESTED){size_t n=plz_session_import_hbmenu_favourites(s);PlzConfigResult saved=n&&dir_ok?plz_session_save(s):PLZ_CONFIG_IO;entries(v,s);snprintf(v->notice,sizeof v->notice,"Imported %zu favourite(s)%s",n,n&&saved!=PLZ_CONFIG_OK?" - not saved":"");
 }else if(r==PLZ_ORG_VIEW_CHANGED){PlzConfigResult saved=dir_ok?plz_session_save(s):PLZ_CONFIG_IO;entries(v,s);snprintf(v->notice,sizeof v->notice,"%s",saved==PLZ_CONFIG_OK?"Sort saved":"Sort changed in memory - not saved");}
}
static void album_forget(View*v){
 if(v->album_thumb){
#ifdef PLZ_GPU_RENDERER
  if(v->gpu&&v->album_thumb->w)plz_gpu_image_forget(plz_gpu_window_paint(v->gpu),v->album_thumb->rgba);
#endif
  free(v->album_thumb);v->album_thumb=NULL;
 }
}
static void album_cancel(View*v){plz_album_worker_cancel(v->album_worker);album_forget(v);v->album_relative[0]=0;v->album_state=PLZ_ART_NONE;v->album_catalog_generation=0;if(++v->album_generation==0)++v->album_generation;}
static void audio_suspend(View*v){album_cancel(v);plz_audio_device_close(v->audio);v->audio=NULL;}
static void audio_resume(View*v){if(!v->recovery&&!v->audio)v->audio=plz_audio_device_open(v->appearance.style,v->audio_pref);}
static void stream_close(View*v){plz_stream_worker_close(v->stream_worker);v->stream_worker=NULL;v->show_stream=false;}
static void reload_suspend(View*v,PlzSession*s){
#ifdef PLZ_FTP_NATIVE
 if(v->transfer_worker){plz_native_ftp_free(v->transfer_worker);v->transfer_worker=NULL;}v->transfer_reveal=v->transfer_leave=v->show_transfer=false;
#endif
 plz_steam_view_close(&v->steam_library);plz_runtime_worker_close(v->runtime_worker);v->runtime_worker=NULL;v->runtime_view.stage=PLZ_RTV_CLOSED;
 plz_rom_screen_close(v->rom_screen);v->rom_screen=NULL;v->show_rom=false;
 stream_close(v);
 plz_cpu_meter_close(v->cpu_meter);v->cpu_meter=NULL;
 audio_suspend(v);release_stop(v);plz_session_stop_scan(s);if(v->fileops&&plz_fileops_panel_free(v->fileops))v->fileops=NULL;plz_file_browser_close(v->browser);v->browser=NULL;background_stop(v);icon_worker_close(v->icon_worker);v->icon_worker=NULL;plz_icon_cache_clear(v->icons);
 plz_pointer_device_close(&v->pointer);v->pointer_event=(PlzPointerEvent){0};plz_installed_ns_close(v->ns);v->ns=NULL;plz_installed_init(&v->installed,NULL);
 plz_system_close(&v->system_device);
}
static void reload_resume(View*v,PlzSession*s){
 if(v->show_profile){v->cpu_meter=plz_cpu_meter_open();plz_cpu_meter_enable(v->cpu_meter,true);}
 PlzInstalledProvider provider={0};v->ns=plz_installed_ns_open(&provider);plz_installed_init(&v->installed,v->ns?&provider:NULL);
 plz_system_open(&v->system_device);plz_pointer_device_open(&v->pointer,frame_width,frame_height);
 audio_resume(v);background_reload(v);if(!v->icon_worker)v->icon_worker=icon_worker_open();(void)plz_session_quick_refresh(s);entries(v,s);
}
extern u32 __nx_applet_exit_mode;
static bool activate_dock(View*v,PlzSession*s,unsigned index);
static const PlzViewKind picker_views[]={PLZ_VIEW_HOME,PLZ_VIEW_ALL,PLZ_VIEW_HOMEBREW,PLZ_VIEW_GAMES,PLZ_VIEW_SWITCH1,PLZ_VIEW_SWITCH2,PLZ_VIEW_UNKNOWN_GAMES,PLZ_VIEW_FAVOURITES,PLZ_VIEW_FOLDERS,PLZ_VIEW_HIDDEN};
#define PICKER_STANDARD (sizeof picker_views/sizeof picker_views[0])
#define PICKER_COUNT (PICKER_STANDARD+2)
static void rom_open(View*v,bool from_library){
 if(v->recovery){snprintf(v->notice,sizeof v->notice,"Emulators unavailable in recovery");return;}
 if(!v->rom_screen)v->rom_screen=plz_rom_screen_open("sdmc:/",CONFIG_DIR,v->config_writable);
 if(!v->rom_screen){snprintf(v->notice,sizeof v->notice,"Could not open ROM library");return;}
 plz_rom_screen_reopen(v->rom_screen,NULL);v->rom_from_library=from_library;v->show_library_picker=false;v->show_rom=true;v->dock_focus=false;
}
static void rom_outcome(View*v,PlzRomScreenResult r){
 if(r==PLZ_ROM_SCREEN_BACK){v->show_rom=false;if(v->rom_from_library)v->show_library_picker=true;}
}

static void open_themes(View*v,bool from_settings){v->theme_virtual=false;v->show_themes=true;v->theme_from_settings=from_settings;v->theme_selected=v->layout.enabled&&!plz_layout_is_original_grid(&v->layout)?7:v->appearance.style==PLZ_SWITCH_2?(plz_layout_is_original_grid(&v->layout)?1:0):(unsigned)v->appearance.style+2;}
static void apply_theme(View*v,bool dir_ok,PlzSession*s){
 unsigned i=v->theme_selected;PlzStyle st=i<2?PLZ_SWITCH_2:i==7?v->appearance.style:(PlzStyle)(i-2);
 PlzAppearance next=v->appearance;PlzLayoutSpec layout=v->layout;plz_appearance_style(&next,st);
 bool custom_missing=false;
 if(i==0){layout.enabled=false;}else if(i==1){plz_layout_original_grid(&layout);}else if(i==7){
  PlzLayoutSpec loaded;PlzLayoutResult r=plz_layout_read(CONFIG_ROOT "/themes/Custom/layout.cfg",&loaded);
  v->theme_geometry_checked=true;v->theme_geometry_result=r;
  if(r==PLZ_LAYOUT_OK){layout=loaded;layout.enabled=true;}
  else{custom_missing=true;if(plz_layout_is_original_grid(&layout)||!layout.enabled)plz_layout_defaults(&layout);layout.enabled=true;}
 }else layout.enabled=false;
 bool saved=dir_ok&&plz_appearance_save(&next,CONFIG_DIR)==PLZ_APPEAR_OK&&plz_layout_save(CONFIG_DIR,&layout)==PLZ_LAYOUT_OK;
 v->appearance=next;v->layout=layout;v->toolbar_dirty=true;plz_direct_drag_clear_undo(&v->direct_drag);v->show_themes=false;v->theme_virtual=false;v->show_settings=v->theme_from_settings;v->dock_focus=false;v->dock_selected=0;
 plz_audio_device_music(v->audio,v->appearance.style,v->audio_pref);background_reload(v);entries(v,s);snprintf(v->notice,sizeof v->notice,"%s",custom_missing?"Custom file absent/invalid - local layout used":saved?"Theme saved":"Theme applied - not saved");
}
static void navigation_save(View*v,PlzSession*s,bool dir_ok){
 if(!dir_ok||v->recovery)return;
 PlzNavigationState st;if(plz_navigation_capture(&v->library_view,plz_session_library(s),&st))(void)plz_navigation_save(CONFIG_DIR,&st);
}
static bool audio_save(View*v,bool dir_ok){
 PlzAudioPrefResult r=dir_ok?plz_audio_pref_save(CONFIG_DIR,v->audio_pref):PLZ_AUDIO_PREF_IO;
 if(r==PLZ_AUDIO_PREF_OK){v->audio_saved=v->audio_pref;snprintf(v->notice,sizeof v->notice,"Audio preferences saved");return true;}
 snprintf(v->notice,sizeof v->notice,"Audio settings not saved - check SD/config");return false;
}
/* Scoped resets commit only the selected preferences; no game/folder/layout-position writes. */
static bool reset_category(View*v,PlzSession*s,unsigned category,bool dir_ok){
 if(!dir_ok||v->recovery||!plz_settings_can_reset(category))return false;
 switch(category){
 case 0:case 1:{PlzAppearance next=v->appearance,defaults;plz_appearance_defaults(&defaults);if(category==0)next.style=defaults.style;else memcpy(next.palettes,defaults.palettes,sizeof next.palettes);if(plz_appearance_save(&next,CONFIG_DIR)!=PLZ_APPEAR_OK)return false;v->appearance=next;if(category==0){plz_audio_device_music(v->audio,v->appearance.style,v->audio_pref);background_reload(v);entries(v,s);}break;}
 case 2:{PlzLayoutSpec next;plz_layout_defaults(&next);if(plz_layout_save(CONFIG_DIR,&next)!=PLZ_LAYOUT_OK)return false;v->layout=next;background_reload(v);entries(v,s);break;}
 case 4:{PlzAudioPreferences next=plz_audio_pref_defaults();if(plz_audio_pref_save(CONFIG_DIR,next)!=PLZ_AUDIO_PREF_OK)return false;v->audio_pref=v->audio_saved=next;plz_audio_device_music(v->audio,v->appearance.style,next);plz_audio_device_gains(v->audio,v->appearance.style,next);break;}
 case 5:{PlzAccessibility next=plz_accessibility_defaults();if(plz_accessibility_save(CONFIG_DIR,&next)!=PLZ_ACCESS_OK)return false;v->accessibility=next;break;}
 case 6:{PlzControls next=plz_controls_defaults();if(plz_controls_save(CONFIG_DIR,&next)!=PLZ_CONTROLS_OK)return false;v->controls=next;break;}
 default:return false;
 }
 return true;
}
static unsigned current_style_choice(const View*v){return v->layout.enabled&&!plz_layout_is_original_grid(&v->layout)?7:v->appearance.style==PLZ_SWITCH_2?(plz_layout_is_original_grid(&v->layout)?1:0):(unsigned)v->appearance.style+2;}
/* A sidebar remains present during the regular category views. Only deeper
 * operations (file browser, color picker, update/diagnostic details) use their
 * own screens and return to the same category. */
static int settings_category(const View*v){
 if(v->show_settings)return (int)v->settings_selected;
 if(v->show_themes&&v->theme_from_settings)return 0;
 if(v->show_theme_assets&&v->theme_assets_from_settings)return 1;
 if(v->show_layout&&!v->layout_from_themes)return 2;
 if(v->show_library_picker&&v->library_from_settings)return 3;
 if(v->show_audio&&v->audio_from_settings)return 4;
 if(v->show_access)return 5;
 if(v->show_controls)return 6;
 if(v->show_system)return 7;
 if(v->show_advanced)return 8;
 if(v->show_about)return 9;
 if(v->show_kaihen&&!v->show_updates)return PLZ_SETTINGS_KAIHEN;
 if(v->show_diag_category)return PLZ_SETTINGS_DIAGNOSTICS;
 return -1;
}
static void settings_enter_category(View*v,unsigned category){
 v->settings_selected=category;v->show_settings=false;
 switch(category){
 case 0:open_themes(v,true);break;
 case 1:v->theme_virtual=false;v->show_theme_assets=true;v->theme_assets_from_settings=true;v->theme_asset_selected=0;break;
 case 2:v->layout_from_themes=false;v->layout_editing=v->layout;v->show_layout=true;v->layout_selected=0;v->layout_invalid=false;break;
 case 3:v->show_library_picker=true;v->library_from_settings=true;v->picker_selected=0;break;
 case 4:v->show_audio=true;v->audio_from_settings=true;v->audio_selected=0;v->notice[0]=0;break;
 case 5:v->access_editing=v->accessibility;v->access_selected=0;v->show_access=true;v->notice[0]=0;break;
 case 6:v->show_controls=true;v->controls_editing=v->controls;v->controls_selected=0;v->notice[0]=0;break;
 case 7:v->show_system=true;v->storage_selected=0;plz_system_storage(&v->system_device,&v->system_status);break;
 case 8:v->show_advanced=true;v->advanced_selected=0;break;
 case 9:v->show_about=true;v->about_selected=0;break;
 case PLZ_SETTINGS_KAIHEN:v->show_kaihen=true;v->kaihen_selected=0;v->notice[0]=0;if(!v->plugins)v->plugins=plz_plugins_new("sdmc:/kaihen/plugins");if(v->plugins)(void)plz_plugins_refresh(v->plugins);break;
 case PLZ_SETTINGS_TOOLBAR:plz_toolbar_editor_open(&v->toolbar_editor,v->appearance.style);break;
 case PLZ_SETTINGS_DIAGNOSTICS:v->show_diag_category=true;v->diag_selected=0;break;
 default:v->show_settings=true;break;
 }
}
static void settings_row(PlzSettingsPanel*q,const char*name,const char*value,const char*detail,bool adjust){
 if(q->count>=PLZ_SETTINGS_PANEL_MAX)return;
 PlzSettingsRow*r=&q->row[q->count++];
 snprintf(r->name,sizeof r->name,"%s",name?name:"");snprintf(r->value,sizeof r->value,"%s",value?value:"");snprintf(r->detail,sizeof r->detail,"%s",detail?detail:"");r->adjustable=adjust;
}
static void settings_panel_prepare(const View*v,PlzSettingsPanel*q,int category){
 memset(q,0,sizeof *q);q->category=(unsigned)category;q->active=!v->show_settings;
 char value[96];const char*a="A Open",*x="",*y="",*b=q->active?"B Categories":"B Back";
 switch(category){
 case 0:{static const char*const names[]={"Original +","Original Grid +","Wii-inspired","DS-inspired","3DS-inspired","Wii U-inspired","Switch-inspired","Custom theme"};unsigned chosen=current_style_choice(v);q->preview=true;q->selected=q->active?v->theme_selected:chosen;for(unsigned i=0;i<8;i++)settings_row(q,names[i],i==chosen?"Active":"",i==7?"Reads the local custom layout on Apply":"Preview before applying; no library rescan",false);a="A Apply";x="X Colors";y="Y Layout";break;}
 case 1:{q->preview=true;const char*names[]={"Apply Custom theme","Reload local assets","Light palette","Dark palette"};const char*detail[]={"Use the local custom geometry and assets","Reload local wallpaper and music","Apply a light color palette","Apply a dark color palette"};q->selected=q->active?v->theme_asset_selected:0;for(unsigned i=0;i<4;i++)settings_row(q,names[i],"",detail[i],false);a="A Apply";break;}
 case 2:{const PlzLayoutSpec*l=q->active?&v->layout_editing:&v->layout;q->selected=q->active?v->layout_selected:0;for(size_t i=0;i<plz_layout_field_count();i++){if(i==0)snprintf(value,sizeof value,"%s",l->enabled?"Custom":"Stock");else snprintf(value,sizeof value,"%d",plz_layout_field_value(l,i));settings_row(q,plz_layout_field_name(i),value,"Left/Right adjust geometry; A saves, B cancels",true);}a="A Save";x="X Load custom";y="Y Defaults";break;}
 case 3:{size_t n=sizeof picker_views/sizeof picker_views[0];q->selected=q->active?v->picker_selected:0;for(size_t i=0;i<n;i++)settings_row(q,view_name(picker_views[i]),"","Open this library view",false);settings_row(q,"Import HBMenu favourites","","Import existing markers, no source changes",false);a="A Open";break;}
 case 4:{q->selected=q->active?v->audio_selected:0;settings_row(q,"Background music",v->audio_pref.enabled?"On":"Off","Enable or mute the local background music",true);snprintf(value,sizeof value,"%u%%",v->audio_pref.music);settings_row(q,"Music volume",value,"Change music gain independently",true);snprintf(value,sizeof value,"%u%%",v->audio_pref.sfx);settings_row(q,"Sound effects volume",value,"Change navigation sound gain independently",true);settings_row(q,"Music source",v->audio_pref.homebrew_channel?"HBC-style / original":"Default / theme","Cloud Lantern fallback; your local audio takes priority",true);settings_row(q,"Manage local music","","System audio files and playlist; independent of Spotify",false);a=q->selected==4?"A Open":"A Toggle";x="X Reload music";PlzAudioDeviceStatus status=plz_audio_device_status(v->audio);snprintf(q->notice,sizeof q->notice,"%s",status.state==PLZ_DEVICE_ERROR?"Audio output error":status.music_active?"Audio stream active":status.state==PLZ_DEVICE_UNAVAILABLE?"Audio output unavailable":"No active music stream");break;}
 case 5:{const PlzAccessibility*p=q->active?&v->access_editing:&v->accessibility;q->selected=q->active?v->access_selected:0;for(size_t i=0;i<plz_accessibility_field_count();i++){plz_accessibility_field_value_text(p,i,value,sizeof value);settings_row(q,plz_accessibility_field_name(i),value,"Left/Right adjust; A saves, B cancels",true);}a="A Save";x="X Defaults";break;}
 case 6:{const PlzControls*c=q->active?&v->controls_editing:&v->controls;q->selected=q->active?v->controls_selected:0;for(unsigned i=0;i<PLZ_CONTROL_ACTION_COUNT;i++)settings_row(q,plz_controls_action_name((PlzControlAction)i),plz_controls_action_button_name(c,(PlzControlAction)i),"Left/Right assigns without conflicts; A saves",true);a="A Save";x="X Defaults";break;}
 case 7:{char time[32],date[32],battery[64],internal[100],sd[100];plz_status_time(&v->system_status,time,sizeof time);plz_status_date(&v->system_status,date,sizeof date);plz_status_battery_text(&v->system_status,battery,sizeof battery);plz_status_space(&v->system_status.internal,internal,sizeof internal);plz_status_space(&v->system_status.sd,sd,sizeof sd);q->selected=q->active?v->storage_selected:0;settings_row(q,"Local time",time,"Read-only system information",false);settings_row(q,"Date",date,"Read-only system information",false);settings_row(q,"Battery",battery,"Read-only system information",false);settings_row(q,"Console storage",internal,"Read-only system information",false);settings_row(q,"microSD",sd,"Read-only system information",false);settings_row(q,"Refresh storage","","Read the current storage status",false);a="A Refresh";x="X Refresh";break;}
 case 8:{const char*names[]={"Refresh library","Reload kaiHEN","Developer performance overlay","Restore visual/audio defaults","Diagnostics & recovery","Exit Plaza"};const char*details[]={"Perform an explicit library refresh","Requires supported running kaiHEN","Measured frame/CPU/scan intervals","Restore supported preference categories","Inspect actual status and export redacted log","Return from Plaza normally"};q->selected=q->active?v->advanced_selected:0;for(unsigned i=0;i<PLZ_ADVANCED_ROWS;i++)settings_row(q,names[i],i==2?(v->show_profile?"On":"Off"):"",details[i],false);a="A Open / apply";break;}
 case PLZ_SETTINGS_KAIHEN:{
  const PlzPluginSnapshot*ps=&v->plugin_snapshot;q->selected=q->active?v->kaihen_selected:0;
  settings_row(q,"Reload kaiHEN","","Use the supported running kaiHEN interface",false);
  settings_row(q,"Check official updates","","Inspect release metadata",false);
  settings_row(q,"Refresh plugin list",ps->busy?"Working":"", "Read installed plugins and actual service status",false);
  for(size_t i=0;i<ps->count;i++){const PlzPluginRow*r=&ps->rows[i];const char*state=r->state==PLZ_PLUGIN_RUNNING?"Running":r->state==PLZ_PLUGIN_STOPPED?"Stopped":r->state==PLZ_PLUGIN_CLOSING?"Closing":"Unknown";settings_row(q,r->name,state,r->install_conflict?"Loose replacement exists - start/restart blocked":r->installed?"Installed; service does not expose a version":"Service-reported plugin",false);}
  const char*status=ps->busy?"Reading kaiHEN / waiting for result":ps->status==PLZ_PLUGINS_READY?"Verified plugin snapshot":ps->status==PLZ_PLUGINS_COMPLETE?"Action confirmed by service":ps->status==PLZ_PLUGINS_WARNING?"Action completed with warning":ps->status==PLZ_PLUGINS_TIMEOUT?"Timed out; refresh before retry":ps->status==PLZ_PLUGINS_PARTIAL?"Partial results - actions blocked":ps->status==PLZ_PLUGINS_UNAVAILABLE?"kaiHEN interface unavailable":ps->status==PLZ_PLUGINS_IDLE?"Open to read plugin status":"Action or service not verified; refresh";
  if(v->plugin_confirm){snprintf(q->notice,sizeof q->notice,"Confirm %s %.45s? This can interrupt active tools.",v->plugin_action==PLZ_PLUGIN_START?"start":v->plugin_action==PLZ_PLUGIN_STOP?"stop":"restart",v->plugin_target);a="A Confirm";b="B Cancel";}
  else{snprintf(q->notice,sizeof q->notice,"%s",status);a=q->selected>=3?"A Start / Stop":"A Open";if(q->selected>=3)x="X Restart";y="Y Refresh";}
  break;}
 case PLZ_SETTINGS_TOOLBAR:settings_row(q,"Customize this style","","Assign apps, features, icons and positions",false);a="A Customize";break;
 case PLZ_SETTINGS_DIAGNOSTICS:q->selected=q->active?v->diag_selected:0;settings_row(q,"Performance & recovery","","Measured status and artwork repair",false);settings_row(q,"Discovery audit","","Recent accepted, hidden, protected and rejected candidates",false);a="A Open";break;
 case 9:q->selected=q->active?v->about_selected:0;settings_row(q,"Reopen tutorial","","Learn controls, folders, search and settings",false);snprintf(q->notice,sizeof q->notice,"Plaza-NX2 V1 development | github.com/JULEKYO/PlazaNX2");a="A Tutorial";break;
 default:break;
 }
 if(q->count&&q->selected>=q->count)q->selected=0;
 if(!q->active){a="A / Right Open";x=plz_settings_can_reset(q->category)?"X Restore category":"";y="";}
 snprintf(q->hint_a,sizeof q->hint_a,"%s",a);snprintf(q->hint_x,sizeof q->hint_x,"%s",x);snprintf(q->hint_y,sizeof q->hint_y,"%s",y);snprintf(q->hint_b,sizeof q->hint_b,"%s",b);
 if(v->notice[0]&&!v->plugin_confirm)snprintf(q->notice,sizeof q->notice,"%s",v->notice);
}
static void settings_set_row(View*v,unsigned category,size_t row){
 switch(category){case 0:v->theme_selected=(unsigned)row;break;case 1:v->theme_asset_selected=(unsigned)row;break;case 2:v->layout_selected=row;break;case 3:v->picker_selected=(unsigned)row;break;case 4:v->audio_selected=(unsigned)row;break;case 5:v->access_selected=row;break;case 6:v->controls_selected=row;break;case 7:v->storage_selected=(unsigned)row;break;case 8:v->advanced_selected=(unsigned)row;break;case 9:v->about_selected=(unsigned)row;break;case PLZ_SETTINGS_KAIHEN:v->kaihen_selected=(unsigned)row;break;case PLZ_SETTINGS_DIAGNOSTICS:v->diag_selected=(unsigned)row;break;default:break;}
}
static void player_snapshot(View*v,PlzLocalDeviceSnapshot*s){
 size_t page=plz_local_view_page(&v->player_view);
 plz_audio_device_local_browse(v->audio,&v->player_view.browse,page,s);plz_local_view_sync(&v->player_view,s);
 if(page!=plz_local_view_page(&v->player_view))plz_audio_device_local_browse(v->audio,&v->player_view.browse,plz_local_view_page(&v->player_view),s);
}
static void album_tick(View*v,const PlzLocalDeviceSnapshot*s){
 const char*path="";
 if(!s->busy){
  if(s->active)path=s->current_relative;
  else if(v->player_view.selected>=s->first&&v->player_view.selected-s->first<s->count&&!s->row_missing[v->player_view.selected-s->first])path=s->row[v->player_view.selected-s->first].relative;
 }
 if(!*path||!plz_album_relative_allowed(path)){if(v->album_relative[0]||v->album_thumb)album_cancel(v);return;}
 if(strcmp(path,v->album_relative)||s->generation!=v->album_catalog_generation){
  album_cancel(v);strcpy(v->album_relative,path);v->album_catalog_generation=s->generation;
  if(!v->album_worker)v->album_worker=plz_album_worker_open("sdmc:/");
  v->album_state=plz_album_worker_request(v->album_worker,path,v->album_generation)?PLZ_ART_LOADING:PLZ_ART_UNSUPPORTED;
 }
 if(v->album_state!=PLZ_ART_LOADING)return;
 PlzAlbumThumb*t=plz_album_worker_take(v->album_worker);
 if(t){
  if(t->generation==v->album_generation&&!strcmp(t->relative,v->album_relative)){
   album_forget(v);v->album_state=t->state;
   if(t->state==PLZ_ART_READY){v->album_thumb=t;t=NULL;
#ifdef PLZ_GPU_RENDERER
    if(v->gpu)(void)plz_gpu_image_register(plz_gpu_window_paint(v->gpu),v->album_thumb->rgba,v->album_thumb->w,v->album_thumb->h,v->album_generation);
#endif
   }
  }
  free(t);
 }else if(plz_album_worker_failed(v->album_worker,v->album_generation))v->album_state=PLZ_ART_UNSUPPORTED;
}
static void player_open(View*v){
 album_cancel(v);v->show_player=true;plz_local_view_open(&v->player_view);v->notice[0]=0;
 PlzLocalDeviceSnapshot s;player_snapshot(v,&s);
 if(s.catalog.state==PLZ_CATALOG_IDLE)(void)plz_audio_device_local_refresh(v->audio);
}
static bool store_open(View*v,bool catalog_only,bool addons_only);
static void stream_open(View*v,PlzSession*s);
typedef struct {View*v;PlzSession*s;} VirtualContext;
static bool virtual_route(void*ctx,PlzVirtualAppRoute route){
 VirtualContext*c=ctx;View*v=c->v;
 if(route==PLZ_VAPP_ROUTE_SPOTIFY){plz_service_open(&v->service,PLZ_SERVICE_SPOTIFY);return true;}
 if(route==PLZ_VAPP_ROUTE_DISCORD){plz_service_open(&v->service,PLZ_SERVICE_DISCORD);return true;}
 if(route==PLZ_VAPP_ROUTE_MOONLIGHT){stream_open(v,c->s);return v->show_stream;}
 if(route==PLZ_VAPP_ROUTE_TRANSFER){
#ifdef PLZ_FTP_NATIVE
  v->show_transfer=true;v->transfer_virtual=true;v->transfer_reveal=v->transfer_leave=false;v->notice[0]=0;
#else
  plz_service_open(&v->service,PLZ_SERVICE_TRANSFER);
#endif
  return true;
 }
 if(route==PLZ_VAPP_ROUTE_PLAYER){player_open(v);return v->show_player;}
 if(route==PLZ_VAPP_ROUTE_HISTORY){if(!plz_history_view_open(&v->history)){snprintf(v->notice,sizeof v->notice,"History unavailable");return false;}history_media_setup(v);v->history_virtual=true;return true;}
 if(route==PLZ_VAPP_ROUTE_FILE_BROWSER){v->browser=plz_file_browser_open("sdmc:/");v->browser_virtual=v->browser!=NULL;return v->browser_virtual;}
 if(route==PLZ_VAPP_ROUTE_DIAGNOSTICS){v->diagnostics_virtual=true;v->show_diagnostics=true;v->diagnostics_from_settings=false;plz_diagnostics_view_monitor(&v->diagnostics_view);diagnostic_counts(v,c->s);diagnostic_capture(v);return true;}
 if(route==PLZ_VAPP_ROUTE_STORE_CATALOG){bool ok=store_open(v,false,false);v->store_home_origin=ok;return ok;}
 if(route==PLZ_VAPP_ROUTE_ADDONS)return store_open(v,false,true);
 if(route==PLZ_VAPP_ROUTE_STEAM_LIBRARY)return plz_steam_view_open(&v->steam_library,plz_session_sd_root(c->s));
 if(route==PLZ_VAPP_ROUTE_RUNTIME){if(!v->runtime_worker)v->runtime_worker=plz_runtime_worker_open(plz_session_sd_root(c->s));plz_runtime_view_open(&v->runtime_view);v->runtime_home_origin=true;v->runtime_virtual=false;return true;}
 if(route==PLZ_VAPP_ROUTE_PC_CENTER){if(!v->runtime_worker)v->runtime_worker=plz_runtime_worker_open(plz_session_sd_root(c->s));plz_runtime_view_open_catalog(&v->runtime_view);v->runtime_virtual=true;return true;}
 if(route==PLZ_VAPP_ROUTE_UPDATE_INFO){v->show_updates=true;v->update_virtual=false;v->update_home_origin=true;return true;}
 if(route==PLZ_VAPP_ROUTE_CONTROLLER){v->controller_virtual=true;v->show_controller_status=true;v->controller_view=(PlzControllerStatusView){0};plz_controller_status_tick(&v->controllers,armTicksToNs(armGetSystemTick()),true);return true;}
 if(route==PLZ_VAPP_ROUTE_THEME_ASSETS){open_themes(v,false);v->theme_virtual=true;return true;}
 return false;
}
static bool virtual_open(View*v,PlzSession*s,const PlzVirtualApp*app){if(!app)return false;VirtualContext c={v,s};bool ok=plz_virtual_app_activate(app->id,v->recovery,virtual_route,&c);if(!ok)snprintf(v->notice,sizeof v->notice,"Local app unavailable");v->dock_focus=false;return ok;}
static void player_action(View*v,PlzPlayerAction a,bool dir_ok){
 switch(a.kind){
 case PLZ_PLAYER_BACK:album_cancel(v);v->show_player=false;break;
 case PLZ_PLAYER_REFRESH:if(!plz_audio_device_local_refresh(v->audio))snprintf(v->notice,sizeof v->notice,"Stop track first or wait for scan");else v->notice[0]=0;break;
 case PLZ_PLAYER_COMMAND:if(!plz_audio_device_local_command(v->audio,a.command))snprintf(v->notice,sizeof v->notice,"Audio command not accepted - wait or refresh");else v->notice[0]=0;break;
 case PLZ_PLAYER_VOLUME:{int n=(int)v->audio_pref.music+a.volume_delta;v->audio_pref.music=(unsigned)(n<0?0:n>100?100:n);plz_audio_device_gains(v->audio,v->appearance.style,v->audio_pref);(void)audio_save(v,dir_ok);break;}
 default:break;
 }
}
static bool audio_dirty(View*v){return v->audio_pref.music!=v->audio_saved.music||v->audio_pref.sfx!=v->audio_saved.sfx||v->audio_pref.enabled!=v->audio_saved.enabled||v->audio_pref.homebrew_channel!=v->audio_saved.homebrew_channel;}
static bool multi_contains(const View*v,const char*path){for(size_t i=0;i<v->multi_count;i++)if(!strcmp(v->multi_ids[i],path))return true;return false;}
static void multi_toggle(View*v,const PlzEntry*e){
 if(!e||e->content_only||e->hidden)return;
 for(size_t i=0;i<v->multi_count;i++)if(!strcmp(v->multi_ids[i],e->path)){--v->multi_count;if(i<v->multi_count)memmove(v->multi_ids[i],v->multi_ids[i+1],(v->multi_count-i)*PLZ_PATH_CAP);return;}
 if(v->multi_count<128)strcpy(v->multi_ids[v->multi_count++],e->path);
}
static const uint64_t native_buttons[PLZ_BUTTON_COUNT]={HidNpadButton_A,HidNpadButton_B,HidNpadButton_X,HidNpadButton_Y,HidNpadButton_L,HidNpadButton_R,HidNpadButton_ZL,HidNpadButton_ZR,HidNpadButton_Plus,HidNpadButton_Minus};
static bool main_screen(const View*v){return v->service.kind==PLZ_SERVICE_CLOSED&&!v->inventory_notice[0]&&!v->show_transfer&&!v->history.active&&!v->steam_library.active&&v->runtime_view.stage==PLZ_RTV_CLOSED&&!v->show_profile_editor&&!v->show_rom&&!v->store.active&&!v->show_stream&&!v->show_player&&!v->show_controller_status&&!v->show_discovery&&!v->show_diag_category&&!v->show_kaihen&&v->toolbar_editor.stage==PLZ_TOOLBAR_CLOSED&&v->brerun_link_view.stage==PLZ_BR_VIEW_CLOSED&&!v->show_placement&&!v->show_diagnostics&&!v->browser&&!v->show_card_dialog&&!v->multi_pick&&!v->show_access&&!v->show_advanced&&!v->show_about&&!v->show_theme_assets&&!v->show_controls&&!v->restore_confirm&&!v->category_reset_confirm&&!v->show_themes&&!v->show_library_picker&&!v->show_settings&&!v->show_audio&&!v->show_layout&&!v->show_updates&&!v->show_system&&!v->show_editor&&!v->tutorial.active&&!v->search.active&&!v->reload_confirm&&!v->hot_reload&&v->organization.stage==PLZ_ORG_CLOSED;}
static u64 canonical_main(View*v,u64 raw){
 PlzControlAction a=plz_controls_action(&v->controls,plz_controls_normalize(raw,native_buttons));
 if(a!=PLZ_CONTROL_NONE){uint32_t mask=plz_controls_canonical_mask(a);for(unsigned i=0;i<PLZ_BUTTON_COUNT;i++)if(mask&(1u<<i))return native_buttons[i];}
 /* Exactly one directional move when multiple directions arrive. */
 if(raw&HidNpadButton_AnyUp)return HidNpadButton_Up;
 if(raw&HidNpadButton_AnyDown)return HidNpadButton_Down;
 if(raw&HidNpadButton_AnyLeft)return HidNpadButton_Left;
 if(raw&HidNpadButton_AnyRight)return HidNpadButton_Right;
 return 0;
}
static u64 canonical_modal(u64 raw){
 /* Fixed editor/modal bindings remain escapable after remapping. Accept
    at most one action, with Back winning over any simultaneous press. */
 const u64 order[]={HidNpadButton_B,HidNpadButton_Plus,HidNpadButton_Minus,HidNpadButton_X,HidNpadButton_Y,HidNpadButton_L,HidNpadButton_R,HidNpadButton_ZL,HidNpadButton_ZR,HidNpadButton_A};
 for(size_t i=0;i<sizeof order/sizeof order[0];i++)if(raw&order[i])return order[i];
 if(raw&HidNpadButton_AnyUp)return HidNpadButton_Up;
 if(raw&HidNpadButton_AnyDown)return HidNpadButton_Down;
 if(raw&HidNpadButton_AnyLeft)return HidNpadButton_Left;
 if(raw&HidNpadButton_AnyRight)return HidNpadButton_Right;
 return 0;
}
static u64 navigation_repeat(View*v,u64 pressed,u64 held,uint64_t now){
 u64 d=held&(HidNpadButton_AnyUp|HidNpadButton_AnyDown|HidNpadButton_AnyLeft|HidNpadButton_AnyRight);
 if(!d){v->held_direction=0;return pressed;}
 if(d!=v->held_direction){v->held_direction=d;v->repeat_next=now+UINT64_C(350000000);return pressed;}
 if(!pressed&&now>=v->repeat_next){v->repeat_next=now+(uint64_t)plz_accessibility_repeat_delay_ms(&v->accessibility)*1000000;return d;}
 return pressed;
}
static void diagnostics_action(View*v,PlzSession*s,PlzDiagAction a,bool dir_ok){
 if(v->diagnostics_view.monitor){if(a==PLZ_DIAG_ACTION_BACK){v->show_diagnostics=false;v->diagnostics_view.monitor=false;return;}if(a!=PLZ_DIAG_ACTION_EXPORT)return;}
 switch(a){
 case PLZ_DIAG_ACTION_BACK:v->show_diagnostics=false;if(v->diagnostics_from_settings){v->show_settings=true;v->settings_selected=PLZ_SETTINGS_DIAGNOSTICS;}else v->show_advanced=!v->diagnostics_virtual;v->diagnostics_from_settings=false;v->diagnostics_virtual=false;break;
 case PLZ_DIAG_ACTION_EXPORT:{char name[32];v->diagnostics_view.export_attempted=true;v->diagnostics_view.export_status=dir_ok&&!v->recovery?plz_diagnostics_export(&v->diagnostics,CONFIG_DIR,name,sizeof name):PLZ_DIAG_EXPORT_IO;if(v->diagnostics_view.export_status!=PLZ_DIAG_EXPORT_OK)plz_diagnostics_error(&v->diagnostics,PLZ_DIAG_ERR_EXPORT_FAILED);break;}
 case PLZ_DIAG_ACTION_REFRESH_LIBRARY:(void)plz_session_rescan(s);plz_icon_cache_clear(v->icons);{PlzInstalledProvider provider=v->installed.provider;plz_installed_init(&v->installed,&provider);}entries(v,s);break;
 case PLZ_DIAG_ACTION_REPAIR_ARTWORK:repair_artwork(v);break;
 case PLZ_DIAG_ACTION_THEME_SETTINGS:v->show_diagnostics=false;v->show_theme_assets=true;v->theme_assets_from_settings=true;v->theme_asset_selected=0;break;
 case PLZ_DIAG_ACTION_AUDIO_SETTINGS:v->show_diagnostics=false;v->show_audio=true;v->audio_from_settings=true;v->audio_selected=0;break;
 default:break;
 }
}
static void placement_action(View*v,PlzSession*s,PlzPlacementAction a){
 PlzLibrary*l=plz_session_library(s);PlzStyle st=v->appearance.style;bool changed=false;
 switch(a.kind){
 case PLZ_PLACE_CLOSE:v->show_placement=false;v->placement_edit=false;entries(v,s);return;
 case PLZ_PLACE_MODE:if(plz_home_placement_set_mode(v->placement,st,a.mode,&v->library_view,l)==PLZ_OK)changed=true;break;
 case PLZ_PLACE_BEGIN_EDIT:if(plz_home_placement_set_mode(v->placement,st,a.mode,&v->library_view,l)==PLZ_OK){v->placement_edit=true;plz_home_placement_view_begin_edit(&v->placement_view,v->selected);changed=true;}break;
 case PLZ_PLACE_MOVE:if(plz_home_placement_move(v->placement,st,&v->library_view,l,a.from,a.to)==PLZ_OK){v->selected=a.to;changed=true;}break;
 case PLZ_PLACE_UNDO:if(v->direct_drag.undo_valid){bool typed=v->direct_drag.undo_folder&&v->direct_drag.undo_picked.virtual_id;
  changed=plz_direct_drag_undo(&v->direct_drag,v->placement,st,&v->library_view,l,v->display_rows,v->count)==PLZ_OK;
  if(changed&&typed&&!virtual_org_write(v,true)){v->direct_drag.undo_valid=true;entries(v,s);snprintf(v->notice,sizeof v->notice,"Could not save Plaza app organization; previous values kept");return;}
  if(changed&&!typed&&v->config_writable)(void)plz_session_save(s);}else changed=plz_home_placement_undo(v->placement,st);break;
 case PLZ_PLACE_RESET:changed=plz_home_placement_reset(v->placement,st)==PLZ_OK;break;
 case PLZ_PLACE_SELECT:display_choose(v,a.slot);return;
 case PLZ_PLACE_PAGE:{size_t to=plz_menu_move_config(st,v->count,v->selected,0,0,a.page,&v->layout);display_choose(v,to);plz_home_placement_view_choose(&v->placement_view,to);return;}
 default:break;
 }
 bool editing=v->placement_view.stage==PLZ_PLACE_EDIT||v->placement_view.stage==PLZ_PLACE_CONFIRM;
 if(v->placement_edit!=editing){v->placement_edit=editing;entries(v,s);}
 if(changed){if(a.kind!=PLZ_PLACE_UNDO)plz_direct_drag_clear_undo(&v->direct_drag);v->placement_dirty=true;entries(v,s);bool saved=placement_save(v);plz_home_placement_view_sync(&v->placement_view,plz_home_placement_mode(v->placement,st),plz_home_placement_can_undo(v->placement,st));plz_home_placement_view_choose(&v->placement_view,v->selected);snprintf(v->notice,sizeof v->notice,"%s",saved?"Home arrangement saved":"Arrangement changed - not saved");}
}
static bool inventory_block(View*v,const char*reason){
 snprintf(v->inventory_notice,sizeof v->inventory_notice,"%s",reason);
 return false;
}
static bool launch_entry(View*v,PlzSession*s,const PlzEntry*e,bool dir_ok){
 PlzLibrary*l=plz_session_library(s);
 bool nup=e&&e->kind==PLZ_NUP_INVENTORY;
 if(nup&&e->content_only)return inventory_block(v,"Content-only entry; no launchable game is verified.");
 if(!e||e->content_only){snprintf(v->notice,sizeof v->notice,"Inventory only - launch unavailable");return false;}
  if(e->kind==PLZ_ROM_SHORTCUT){rom_open(v,false);if(v->show_rom)plz_rom_screen_reopen(v->rom_screen,e->path);return false;}
  if(e&&e->kind==PLZ_INSTALLED_TITLE){
   uint64_t id=0;if(!plz_installed_id(e->path,&id))return false;
   PlzCardStatus cs=plz_card_recheck(&v->cartridge,id,plz_card_ns_snapshot,plz_card_ns_source,v->ns);
   if(dir_ok&&v->cartridge.dirty)(void)plz_card_save(CONFIG_DIR,&v->cartridge);
   if(cs.block_launch){v->card_target=id;v->card_dialog_status=cs;v->show_card_dialog=true;return false;}
   bool scanning=plz_session_scan_state(s)==PLZ_SCAN_ACTIVE;plz_session_stop_scan(s);audio_suspend(v);
   PlzSystemLaunchResult r=plz_installed_launch(&v->installed,l,e->path);
   if(r==PLZ_SYSTEM_LAUNCH_REQUESTED){(void)plz_entry_record_launch(l,e->path);if(dir_ok)(void)plz_session_save(s);navigation_save(v,s,dir_ok);return true;}
   audio_resume(v);if(scanning)(void)plz_session_quick_refresh(s);
   snprintf(v->notice,sizeof v->notice,"%s",r==PLZ_SYSTEM_LAUNCH_NOT_FRESH?"System record no longer verified":r==PLZ_SYSTEM_LAUNCH_UNAVAILABLE?"System launch unavailable":"System rejected launch");
   return false;
  }
  if(!e||e->kind!=PLZ_HOME_BREW){
   const PlzBreRunShortcut*bound=e?plz_brerun_association_lookup(v->brerun_links,e->path):NULL;
   if(v->recovery||!e||e->content_only){if(nup)return inventory_block(v,"Inventory launches unavailable in recovery.");snprintf(v->notice,sizeof v->notice,"Inventory only - launch unavailable");return false;}
   if(!bound){if(nup)return inventory_block(v,"No verified existing game association.");snprintf(v->notice,sizeof v->notice,"Y Options: Link existing BreRun shortcut");return false;}
   const PlzLoader loader={loader_available,loader_set_next,NULL};bool scanning=plz_session_scan_state(s)==PLZ_SCAN_ACTIVE;plz_session_stop_scan(s);audio_suspend(v);PlzLaunchResult out=PLZ_LAUNCH_UNAVAILABLE;
   PlzBreRunResult br=plz_brerun_association_launch(v->brerun_links,s,e->path,&loader,&out);
   if(br==PLZ_BR_OK&&out==PLZ_LAUNCH_READY){(void)plz_entry_record_launch(l,bound->path);if(dir_ok)(void)plz_session_save(s);navigation_save(v,s,dir_ok);return true;}
   audio_resume(v);if(scanning)(void)plz_session_quick_refresh(s);
   if(nup){
    const char*reason=br==PLZ_BR_NOT_FRESH?"Current game or association could not be verified.":br==PLZ_BR_INVALID_SOURCE?"Inventory entry is not eligible.":br==PLZ_BR_INVALID_SHORTCUT?"Existing association is invalid or unavailable.":br==PLZ_BR_CHANGED?"Game or existing association changed.":br==PLZ_BR_UNLINKED?"No verified existing game association.":br!=PLZ_BR_OK?"Existing association could not be verified.":out==PLZ_LAUNCH_UNAVAILABLE?"Existing loader unavailable.":"Existing loader did not accept the request.";
    return inventory_block(v,reason);
   }
   snprintf(v->notice,sizeof v->notice,"%s",br!=PLZ_BR_OK?plz_brerun_result_text(br):out==PLZ_LAUNCH_UNAVAILABLE?"Loader ABI unavailable":"Shortcut launch rejected");return false;
  }
  const PlzLoader loader={loader_available,loader_set_next,NULL};
  bool scanning=plz_session_scan_state(s)==PLZ_SCAN_ACTIVE;plz_session_stop_scan(s);audio_suspend(v);
  PlzLaunchResult r=plz_launch_homebrew(s,e->path,&loader);
  if(r==PLZ_LAUNCH_READY){(void)plz_entry_record_launch(l,e->path);if(dir_ok)(void)plz_session_save(s);navigation_save(v,s,dir_ok);return true;}
  audio_resume(v);if(scanning)(void)plz_session_quick_refresh(s);
  snprintf(v->notice,sizeof v->notice,"%s",r==PLZ_LAUNCH_NOT_HOME_BREW?"Not a fresh ordinary NRO":r==PLZ_LAUNCH_UNAVAILABLE?"Loader ABI unavailable":"Loader request rejected");
 return false;
}
static void stream_open(View*v,PlzSession*s){
 v->show_stream=true;plz_stream_view_open(&v->stream_view);v->notice[0]=0;
 if(!v->stream_worker)v->stream_worker=plz_stream_worker_open(plz_session_sd_root(s));
 if(!plz_stream_worker_refresh(v->stream_worker))snprintf(v->notice,sizeof v->notice,"Streaming check worker unavailable");
 plz_stream_worker_poll(v->stream_worker,&v->stream_snapshot);
}
static void stream_action(View*v,PlzStreamAction a){
 switch(a.kind){
 case PLZ_STREAM_ACT_BACK:plz_stream_worker_cancel(v->stream_worker);v->show_stream=false;break;
 case PLZ_STREAM_ACT_CANCEL_VERIFY:plz_stream_worker_cancel(v->stream_worker);(void)plz_stream_worker_refresh(v->stream_worker);snprintf(v->notice,sizeof v->notice,"Verification canceled");break;
 case PLZ_STREAM_ACT_REFRESH:if(plz_stream_worker_refresh(v->stream_worker))v->notice[0]=0;else snprintf(v->notice,sizeof v->notice,"Check already running or unavailable");break;
 case PLZ_STREAM_ACT_CONFIRM:if(!plz_stream_worker_confirm(v->stream_worker,a.generation,a.index,true)){v->stream_view.verifying=false;snprintf(v->notice,sizeof v->notice,"Candidate no longer current - refresh");}else v->notice[0]=0;break;
 default:break;
 }
 plz_stream_worker_poll(v->stream_worker,&v->stream_snapshot);
}
typedef struct {const char*root;const PlzStreamHandoff*prepared;} StreamLaunch;
static bool stream_set_next(void*context,const char*path,const char*argv){
 const StreamLaunch*c=context;
 /* Final ordinary loader callback rechecks the verified source's stamp and
    exact canonical path/argv after all audio/scan suspensions have completed. */
 return c&&c->prepared&&!strcmp(path,c->prepared->path)&&!strcmp(argv,c->prepared->argv)&&
   plz_stream_handoff_fresh(c->root,c->prepared)&&loader_set_next(NULL,path,argv);
}
static bool stream_handle(View*v,PlzSession*s,u64 keys,bool dir_ok){
 plz_stream_worker_poll(v->stream_worker,&v->stream_snapshot);
 PlzStreamAction a=plz_stream_view_key(&v->stream_view,&v->stream_snapshot,!!(keys&HidNpadButton_Down)-!!(keys&HidNpadButton_Up),!!(keys&HidNpadButton_A),!!(keys&HidNpadButton_B),!!(keys&HidNpadButton_X));
 stream_action(v,a);
 /* Process cancel before consuming any prepared result. No launch on select,
    failed hash, background completion after leaving, or repeated polling. */
 if(!v->show_stream||!v->stream_view.verifying||v->stream_snapshot.state!=PLZ_STREAM_WORK_PREPARED)return false;
 PlzStreamHandoff prepared;
 if(!plz_stream_worker_take(v->stream_worker,v->stream_view.generation,&prepared))return false;
 v->stream_view.verifying=false;
 StreamLaunch context={plz_session_sd_root(s),&prepared};const PlzLoader loader={loader_available,stream_set_next,&context};
 char ordinary[512];
 if(!plz_stream_handoff_fresh(context.root,&prepared)||!plz_session_homebrew_path(s,prepared.path,ordinary,sizeof ordinary)||strcmp(ordinary,prepared.path)){
  snprintf(v->notice,sizeof v->notice,"Candidate changed or not in fresh library - refresh library and retry");return false;
 }
 bool scanning=plz_session_scan_state(s)==PLZ_SCAN_ACTIVE;plz_session_stop_scan(s);audio_suspend(v);
 PlzLaunchResult r=plz_launch_homebrew(s,prepared.path,&loader);
 if(r==PLZ_LAUNCH_READY){(void)plz_entry_record_launch(plz_session_library(s),prepared.path);if(dir_ok)(void)plz_session_save(s);navigation_save(v,s,dir_ok);return true;}
 audio_resume(v);if(scanning)(void)plz_session_quick_refresh(s);
 snprintf(v->notice,sizeof v->notice,"%s",r==PLZ_LAUNCH_UNAVAILABLE?"Normal loader unavailable":"Launch rejected or confirmed NRO changed");return false;
}
static void toolbar_edit(View*v,PlzSession*s,u64 keys,bool touch,int x,int y){
 PlzHomeToolbar*before=malloc(sizeof *before);if(!before){snprintf(v->notice,sizeof v->notice,"Toolbar edit unavailable");return;}*before=v->toolbar;
 PlzLibrary*l=plz_session_library(s);PlzToolbarOutcome out=touch?plz_toolbar_editor_touch(&v->toolbar_editor,&v->toolbar,l,x,y):plz_toolbar_editor_command(&v->toolbar_editor,&v->toolbar,l,!!(keys&HidNpadButton_Right)-!!(keys&HidNpadButton_Left),!!(keys&HidNpadButton_Down)-!!(keys&HidNpadButton_Up),!!(keys&HidNpadButton_R)-!!(keys&HidNpadButton_L),!!(keys&HidNpadButton_A),!!(keys&HidNpadButton_B));
 if(out==PLZ_TOOLBAR_CHANGED){
  bool saved=v->toolbar_writable&&plz_home_toolbar_save(&v->toolbar,CONFIG_DIR)==PLZ_CONFIG_OK;
  if(!saved){v->toolbar=*before;snprintf(v->notice,sizeof v->notice,"Toolbar not saved; previous shortcuts kept");}
  else snprintf(v->notice,sizeof v->notice,"Toolbar saved");
  v->toolbar_dirty=true;v->dock_focus=false;v->dock_selected=0;
 }
 if(out==PLZ_TOOLBAR_CLOSE){v->show_settings=true;v->settings_selected=PLZ_SETTINGS_TOOLBAR;}
 free(before);
}
static void direct_restore_folder_selection(View*v){
 if(!v->direct_prior_valid)return;
 if(v->library_view.kind==PLZ_VIEW_FOLDER&&v->library_view.folder==v->direct_prior_folder){
  bool found=false;for(size_t i=0;i<v->count;i++)if(v->entry[i]&&v->direct_prior_path[0]&&!strcmp(v->entry[i]->path,v->direct_prior_path)){display_choose(v,i);found=true;break;}
  if(!found&&v->count)display_choose(v,v->direct_prior_slot<v->count?v->direct_prior_slot:v->count-1);
 }
 v->direct_prior_valid=false;
}
static void direct_finish(View*v,PlzSession*s,u64 keys,bool dir_ok){
 if(v->direct_drag.stage!=PLZ_DRAG_CONFIRM)return;
 if(!(keys&(HidNpadButton_A|HidNpadButton_B|HidNpadButton_X)))return;
 bool out=v->direct_drag.scope_folder!=0,changed=false,failed=false;size_t to=v->direct_drag.to;bool folder=!!(keys&HidNpadButton_X);
 PlzVirtualAppId moved_virtual=v->direct_drag.picked.virtual_id;bool typed=moved_virtual&&(folder||out);PlzDirectDrag before=v->direct_drag;
 char moved[PLZ_PATH_CAP];snprintf(moved,sizeof moved,"%s",v->direct_drag.picked.path);
 if(keys&HidNpadButton_B)plz_direct_drag_cancel(&v->direct_drag);
 else if(folder&&(!v->direct_drag.can_folder_drop||out))return;
 else if(plz_direct_drag_confirm(&v->direct_drag,out?PLZ_DROP_TO_HOME:folder?PLZ_DROP_IN_FOLDER:PLZ_DROP_SWAP_OR_MOVE,v->placement,v->appearance.style,&v->library_view,plz_session_library(s),v->display_rows,v->count)==PLZ_OK)changed=true;
 if(changed&&typed&&!virtual_org_write(v,dir_ok)){v->direct_drag=before;plz_direct_drag_cancel(&v->direct_drag);changed=false;failed=true;}
 v->direct_extended=false;
 if(changed&&out){(void)plz_library_view_select(&v->library_view,plz_session_library(s),PLZ_VIEW_HOME,0);v->folder_return_valid=false;v->direct_prior_valid=false;}
 entries(v,s);
 if(changed){
  v->placement_dirty=true;bool saved=placement_save(v);if(!typed){if((folder||out)&&dir_ok)saved=plz_session_save(s)==PLZ_CONFIG_OK&&saved;else if(folder||out)saved=false;}
  if(out){for(size_t i=0;i<v->count;i++){const PlzVirtualApp*app=plz_library_view_virtual(&v->library_view,display_row(v,i));if((moved_virtual&&app&&app->id==moved_virtual)||(!moved_virtual&&v->entry[i]&&!strcmp(v->entry[i]->path,moved))){display_choose(v,i);break;}}}
  else if(to<v->count)display_choose(v,to);
  snprintf(v->notice,sizeof v->notice,"%s",saved?(out?"Moved to Home - Y Options for Undo":"Arrangement saved - Y Options for Undo"):"Arrangement changed - not saved");
 }else{direct_restore_folder_selection(v);snprintf(v->notice,sizeof v->notice,"%s",failed?"Could not save Plaza app organization; previous values kept":"Placement canceled");}
}
static bool store_open(View*v,bool catalog_only,bool addons_only){
 char root[PLZ_STORE_PATH_CAP];
#ifdef PLZ_HOST_RECORDING
 char cwd[512];if(!getcwd(cwd,sizeof cwd)){snprintf(v->notice,sizeof v->notice,"Store root unavailable");return false;}
 int n=snprintf(root,sizeof root,"%s/" CONFIG_ROOT "/addons",cwd);
 if(n<0||(size_t)n>=sizeof root){snprintf(v->notice,sizeof v->notice,"Store root unavailable");return false;}
#else
 snprintf(root,sizeof root,CONFIG_ROOT "/addons");
#endif
 bool ok=addons_only?plz_store_view_open_addons(&v->store,CONFIG_ROOT,root,"sdmc:"):catalog_only?plz_store_view_open_catalog(&v->store,CONFIG_ROOT,root,"sdmc:"):plz_store_view_open(&v->store,CONFIG_ROOT,root,"sdmc:");
 if(ok){v->show_advanced=false;v->store_virtual=catalog_only||addons_only;}return ok;
}
static void store_return(View*v){if(!v->store.active){if(!v->store_virtual&&!v->store_home_origin){v->show_advanced=true;v->advanced_selected=0;}v->store_virtual=false;v->store_home_origin=false;}}
typedef struct {const char*path;const PlzStoreHandoffStamp*stamp;} StoreLaunch;
static bool store_set_next(void*context,const char*path,const char*argv){
 const StoreLaunch*c=context;char expected[PLZ_STORE_PATH_CAP+4];
 int n=snprintf(expected,sizeof expected,"\"%s\"",path);
 return c&&c->path&&c->stamp&&n>0&&(size_t)n<sizeof expected&&!strcmp(c->path,path)&&!strcmp(expected,argv)&&
    plz_store_handoff_fresh("sdmc:",path,c->stamp)&&loader_set_next(NULL,path,argv);
}
static bool store_handle(View*v,PlzSession*s,u64 keys,bool dir_ok){
 bool was_busy=v->store.busy;plz_store_view_tick(&v->store);
 if(*v->store.handoff){
  if(v->store_virtual){v->store.handoff[0]=0;return false;}
  char path[PLZ_STORE_PATH_CAP];strcpy(path,v->store.handoff);v->store.handoff[0]=0;
  const PlzEntry*e=plz_entry_find(plz_session_library(s),path);
  if(!e||e->kind!=PLZ_HOME_BREW){snprintf(v->store.notice,sizeof v->store.notice,"Verified HPAK is not indexed; refresh the library first");return false;}
  StoreLaunch context={path,&v->store.handoff_stamp};const PlzLoader loader={loader_available,store_set_next,&context};
  if(!plz_store_handoff_fresh("sdmc:",path,context.stamp)){snprintf(v->store.notice,sizeof v->store.notice,"HPAK changed since verification; retry");return false;}
  bool scanning=plz_session_scan_state(s)==PLZ_SCAN_ACTIVE;plz_session_stop_scan(s);audio_suspend(v);
  PlzLaunchResult r=plz_launch_homebrew(s,e->path,&loader);
  if(r==PLZ_LAUNCH_READY){(void)plz_entry_record_launch(plz_session_library(s),e->path);if(dir_ok)(void)plz_session_save(s);navigation_save(v,s,dir_ok);return true;}
  audio_resume(v);if(scanning)(void)plz_session_quick_refresh(s);
  snprintf(v->store.notice,sizeof v->store.notice,"HPAK changed or ordinary loader rejected request");return false;
 }
 /* A newly published preview must be visible for at least one frame. */
 if(was_busy)return false;
 PlzStoreCommand cmd=PLZ_STORE_CMD_NONE;
 if(keys&HidNpadButton_B)cmd=PLZ_STORE_CMD_BACK;
 else if(keys&HidNpadButton_A)cmd=PLZ_STORE_CMD_ACCEPT;
 else if(keys&HidNpadButton_X)cmd=PLZ_STORE_CMD_REFRESH;
 else if(keys&HidNpadButton_Y)cmd=PLZ_STORE_CMD_Y;
 else if(keys&HidNpadButton_Plus)cmd=PLZ_STORE_CMD_PLUS;
 else if(keys&HidNpadButton_Minus)cmd=PLZ_STORE_CMD_MINUS;
 else if(keys&HidNpadButton_L)cmd=PLZ_STORE_CMD_PREV;
 else if(keys&HidNpadButton_R)cmd=PLZ_STORE_CMD_NEXT;
 else if(keys&HidNpadButton_ZL)cmd=PLZ_STORE_CMD_PAGE_PREV;
 else if(keys&HidNpadButton_ZR)cmd=PLZ_STORE_CMD_PAGE_NEXT;
 else if(keys&HidNpadButton_Up)cmd=PLZ_STORE_CMD_UP;
 else if(keys&HidNpadButton_Down)cmd=PLZ_STORE_CMD_DOWN;
 else if(keys&HidNpadButton_Left)cmd=PLZ_STORE_CMD_LEFT;
 else if(keys&HidNpadButton_Right)cmd=PLZ_STORE_CMD_RIGHT;
 plz_store_view_command(&v->store,cmd);
 store_return(v);
 return false;
}
static bool rom_tick(View*v,PlzSession*s,bool dir_ok){
 if(!v->rom_screen)return false;
 PlzRomLaunchPlan plan;PlzRomScreenResult r=plz_rom_screen_tick(v->rom_screen,&plan);
 if(v->show_rom&&plz_rom_screen_reconcile(v->rom_screen,plz_session_library(s))){if(dir_ok)(void)plz_session_save(s);entries(v,s);}
 if(r!=PLZ_ROM_SCREEN_LAUNCH||!v->show_rom)return false;
 if(!loader_available(NULL)){plz_rom_screen_loader_failed(v->rom_screen);return false;}
 bool scanning=plz_session_scan_state(s)==PLZ_SCAN_ACTIVE;plz_session_stop_scan(s);audio_suspend(v);
 if(loader_set_next(NULL,plan.nro,plan.argv)){navigation_save(v,s,dir_ok);return true;}
 audio_resume(v);if(scanning)(void)plz_session_quick_refresh(s);plz_rom_screen_loader_failed(v->rom_screen);return false;
}
static bool handle(View*v,PlzSession*s,u64 keys,bool dir_ok){
 if(v->inventory_notice[0]){if(keys&HidNpadButton_B)v->inventory_notice[0]=0;return false;}
 if(v->direct_drag.stage==PLZ_DRAG_CONFIRM){direct_finish(v,s,keys,dir_ok);return false;}
 if(v->toolbar_launch[0]){char path[PLZ_PATH_CAP];snprintf(path,sizeof path,"%s",v->toolbar_launch);v->toolbar_launch[0]=0;return launch_entry(v,s,plz_entry_find(plz_session_library(s),path),dir_ok);}
 /* Analog stick directional presses behave exactly like the D-pad on
    every screen, not only the main library. */
 if(keys&HidNpadButton_AnyUp)keys|=HidNpadButton_Up;
 if(keys&HidNpadButton_AnyDown)keys|=HidNpadButton_Down;
 if(keys&HidNpadButton_AnyLeft)keys|=HidNpadButton_Left;
 if(keys&HidNpadButton_AnyRight)keys|=HidNpadButton_Right;
 if(v->service.kind!=PLZ_SERVICE_CLOSED){
  int d=!!(keys&(HidNpadButton_Right|HidNpadButton_Down))-!!(keys&(HidNpadButton_Left|HidNpadButton_Up));
  plz_service_command(&v->service,d,!!(keys&HidNpadButton_A),!!(keys&HidNpadButton_B));return false;
 }
 if(v->show_rom){
  if(keys){PlzRomScreenCommand c=PLZ_ROM_SCREEN_A;bool valid=true;
   if(keys&HidNpadButton_B)c=PLZ_ROM_SCREEN_B;else if(keys&HidNpadButton_Up)c=PLZ_ROM_SCREEN_UP;else if(keys&HidNpadButton_Down)c=PLZ_ROM_SCREEN_DOWN;else if(keys&HidNpadButton_Left)c=PLZ_ROM_SCREEN_LEFT;else if(keys&HidNpadButton_Right)c=PLZ_ROM_SCREEN_RIGHT;else if(keys&HidNpadButton_L)c=PLZ_ROM_SCREEN_L;else if(keys&HidNpadButton_R)c=PLZ_ROM_SCREEN_R;else if(keys&HidNpadButton_X)c=PLZ_ROM_SCREEN_X;else if(keys&HidNpadButton_Y)c=PLZ_ROM_SCREEN_Y;else if(keys&HidNpadButton_ZR)c=PLZ_ROM_SCREEN_ZR;else if(keys&HidNpadButton_ZL)c=PLZ_ROM_SCREEN_ZL;else if(keys&HidNpadButton_StickR)c=PLZ_ROM_SCREEN_STICK_R;else if(keys&HidNpadButton_Minus)c=PLZ_ROM_SCREEN_MINUS;else if(keys&HidNpadButton_Plus)c=PLZ_ROM_SCREEN_PLUS;else if(!(keys&HidNpadButton_A))valid=false;
   if(valid)rom_outcome(v,plz_rom_screen_command(v->rom_screen,c));
  }return false;
 }
 if(v->store.active)return store_handle(v,s,keys,dir_ok);
 if(v->brerun_link_view.stage!=PLZ_BR_VIEW_CLOSED){if(keys&HidNpadButton_B)brerun_link_action(v,s,plz_brerun_link_view_cancel(&v->brerun_link_view));else if(keys&HidNpadButton_A)brerun_link_action(v,s,plz_brerun_link_view_accept(&v->brerun_link_view,s,v->brerun_links));else if(keys&HidNpadButton_L)plz_brerun_link_view_move(&v->brerun_link_view,s,-1,true);else if(keys&HidNpadButton_R)plz_brerun_link_view_move(&v->brerun_link_view,s,1,true);else if(keys&HidNpadButton_Up)plz_brerun_link_view_move(&v->brerun_link_view,s,-1,false);else if(keys&HidNpadButton_Down)plz_brerun_link_view_move(&v->brerun_link_view,s,1,false);return false;}
 if(v->hot_reload){
  PlzHotReloadStatus h=plz_hot_reload_poll(v->hot_reload);
  if(h.state==PLZ_HOT_RUNNING)return false;
  if(keys&(HidNpadButton_A|HidNpadButton_B|HidNpadButton_Plus)){
   bool exit_home=plz_hot_reload_must_exit(h);plz_hot_reload_close(v->hot_reload);v->hot_reload=NULL;
   if(exit_home){__nx_applet_exit_mode=1;return true;}
   reload_resume(v,s);snprintf(v->notice,sizeof v->notice,"Hot Reload not completed; old HEN retained");
  }
  return false;
 }
 if(v->reload_confirm){
  if(keys&HidNpadButton_B){v->reload_confirm=false;return false;}
  if(keys&HidNpadButton_A){
   if(v->plugins&&!plz_plugins_invalidate(v->plugins)){v->reload_confirm=false;snprintf(v->notice,sizeof v->notice,"Plugin action unresolved; refresh plugin status before reload");return false;}
   v->reload_confirm=false;reload_suspend(v,s);v->hot_reload=plz_hot_reload_start();
   if(!v->hot_reload){reload_resume(v,s);snprintf(v->notice,sizeof v->notice,"Could not start Hot Reload");}
  }
  return false;
 }
 if(v->recovery){
  if(keys&(HidNpadButton_B|HidNpadButton_Plus))return true;
  keys&=HidNpadButton_A|HidNpadButton_AnyRight|HidNpadButton_AnyLeft|HidNpadButton_AnyUp|HidNpadButton_AnyDown|HidNpadButton_L|HidNpadButton_R;
 }
#ifdef PLZ_FTP_NATIVE
 if(v->show_transfer){
  PlzNativeTransferSnapshot snap=plz_native_ftp_snapshot(v->transfer_worker,false);
  if(v->transfer_leave&&snap.finished){if(v->transfer_worker)plz_native_ftp_free(v->transfer_worker);v->transfer_worker=NULL;v->transfer_leave=v->transfer_reveal=v->show_transfer=false;v->show_advanced=!v->transfer_virtual;v->transfer_virtual=false;return false;}
  if(keys&(HidNpadButton_B|HidNpadButton_Plus)){v->transfer_reveal=false;if(v->transfer_worker&&!snap.finished){plz_native_ftp_stop(v->transfer_worker);v->transfer_leave=true;}else{if(v->transfer_worker)plz_native_ftp_free(v->transfer_worker);v->transfer_worker=NULL;v->show_transfer=false;v->show_advanced=!v->transfer_virtual;v->transfer_virtual=false;v->transfer_leave=false;}return false;}
  if(keys&HidNpadButton_X){v->transfer_reveal=snap.state==PLZ_TRANSFER_ACTIVE&&!v->transfer_reveal;return false;}
  if(keys&HidNpadButton_A){
   v->transfer_reveal=false;
   if(v->transfer_worker&&!snap.finished){plz_native_ftp_stop(v->transfer_worker);return false;}
   if(v->transfer_worker){plz_native_ftp_free(v->transfer_worker);v->transfer_worker=NULL;}
   if(v->recovery){snprintf(v->notice,sizeof v->notice,"FTP is disabled in recovery");return false;}
   if(v->release_check||v->update_network){snprintf(v->notice,sizeof v->notice,"Network is busy; stop release checks first");return false;}
   v->notice[0]=0;v->transfer_worker=plz_native_ftp_start(true,true);if(!v->transfer_worker)snprintf(v->notice,sizeof v->notice,"Could not start transfer worker");
  }
  return false;
 }
#endif
 if(v->show_stream)return stream_handle(v,s,keys,dir_ok);
 if(v->show_player){if(keys){PlzLocalDeviceSnapshot snap;player_snapshot(v,&snap);player_action(v,plz_local_view_command(&v->player_view,&snap,!!(keys&HidNpadButton_Right)-!!(keys&HidNpadButton_Left),!!(keys&HidNpadButton_Down)-!!(keys&HidNpadButton_Up),!!(keys&HidNpadButton_R)-!!(keys&HidNpadButton_L),!!(keys&HidNpadButton_A),!!(keys&HidNpadButton_B)),dir_ok);}return false;}
 if(v->steam_library.active){
  plz_steam_view_tick(&v->steam_library);if(!v->steam_library.active)return false;
  PlzSteamCommand c=keys&HidNpadButton_B?PLZ_STEAM_BACK:keys&HidNpadButton_A?PLZ_STEAM_ACCEPT:keys&HidNpadButton_X?PLZ_STEAM_REFRESH:keys&HidNpadButton_Y?PLZ_STEAM_SEARCH:keys&HidNpadButton_Plus?PLZ_STEAM_LINK_HELP:keys&HidNpadButton_Minus?PLZ_STEAM_CATEGORY:keys&HidNpadButton_L?PLZ_STEAM_PREV:keys&HidNpadButton_R?PLZ_STEAM_NEXT:keys&HidNpadButton_Up?PLZ_STEAM_UP:keys&HidNpadButton_Down?PLZ_STEAM_DOWN:keys&HidNpadButton_Left?PLZ_STEAM_LEFT:keys&HidNpadButton_Right?PLZ_STEAM_RIGHT:PLZ_STEAM_NONE;
  plz_steam_view_command(&v->steam_library,c);return false;
 }
 if(v->runtime_view.stage!=PLZ_RTV_CLOSED){
  if(v->runtime_view.steam_requested||((keys&HidNpadButton_X)&&plz_runtime_view_desktop_info(&v->runtime_view))){v->runtime_view.steam_requested=false;(void)plz_steam_view_open(&v->steam_library,plz_session_sd_root(s));return false;}
  if(v->runtime_view.catalog_only)plz_runtime_catalog_command(&v->runtime_view,v->runtime_worker,!!(keys&HidNpadButton_Right)-!!(keys&HidNpadButton_Left),!!(keys&HidNpadButton_Down)-!!(keys&HidNpadButton_Up),!!(keys&HidNpadButton_R)-!!(keys&HidNpadButton_L),!!(keys&HidNpadButton_A),!!(keys&HidNpadButton_B));
  else if(v->runtime_view.stage==PLZ_RTV_LIST&&(keys&HidNpadButton_X))plz_runtime_view_open_catalog(&v->runtime_view);
  else plz_runtime_view_command(&v->runtime_view,v->runtime_worker,!!(keys&HidNpadButton_Down)-!!(keys&HidNpadButton_Up),!!(keys&HidNpadButton_A),!!(keys&HidNpadButton_B));
  if(v->runtime_view.stage==PLZ_RTV_CLOSED){v->show_advanced=!v->runtime_virtual&&!v->runtime_home_origin;v->runtime_virtual=false;v->runtime_home_origin=false;return false;}
  PlzRuntimeReview reviewed;if(plz_runtime_view_tick(&v->runtime_view,v->runtime_worker,&reviewed)){
   if(v->runtime_virtual||v->runtime_view.catalog_only){plz_runtime_view_failure(&v->runtime_view,"Read-only catalog: no handoff");return false;}
   const PlzEntry*entry=plz_entry_find(plz_session_library(s),reviewed.nro);
   if(v->recovery||!entry||entry->hidden||entry->kind!=PLZ_HOME_BREW){plz_runtime_view_failure(&v->runtime_view,"Refresh library; selected ordinary NRO is unavailable");return false;}
   /* The worker performed bounded digest and asset recheck. The existing
      ordinary loader additionally checks the current path/header on handoff. */
   if(launch_entry(v,s,entry,dir_ok))return true;
   plz_runtime_view_failure(&v->runtime_view,v->notice[0]?v->notice:"Ordinary loader rejected Open");
  }
  return false;
 }
 if(v->toolbar_editor.stage!=PLZ_TOOLBAR_CLOSED){if(keys)toolbar_edit(v,s,keys,false,0,0);return false;}
 if(v->history.active){
  PlzHistoryViewCommand c;
  if(keys&HidNpadButton_B)c=PLZ_HVIEW_BACK;else if(keys&HidNpadButton_A)c=PLZ_HVIEW_ACCEPT;else if(keys&HidNpadButton_StickR)c=PLZ_HVIEW_TIMELINE;
  else if(keys&HidNpadButton_X)c=PLZ_HVIEW_ORDER_TOGGLE;else if(keys&HidNpadButton_Y)c=PLZ_HVIEW_PLATFORM_NEXT;else if(keys&HidNpadButton_Right)c=PLZ_HVIEW_RIGHT;else if(keys&HidNpadButton_Left)c=PLZ_HVIEW_LEFT;
  else if(keys&HidNpadButton_Plus)c=PLZ_HVIEW_MONTH_NEXT;else if(keys&HidNpadButton_Minus)c=PLZ_HVIEW_MONTH_PREV;
  else if(keys&HidNpadButton_ZL)c=PLZ_HVIEW_SOURCE_PREV;else if(keys&HidNpadButton_ZR)c=PLZ_HVIEW_SOURCE_NEXT;
  else if(keys&HidNpadButton_L)c=PLZ_HVIEW_PAGE_PREV;else if(keys&HidNpadButton_R)c=PLZ_HVIEW_PAGE_NEXT;
  else if(keys&HidNpadButton_Up)c=PLZ_HVIEW_UP;else if(keys&HidNpadButton_Down)c=PLZ_HVIEW_DOWN;else return false;
  if(plz_history_view_command(&v->history,c)==PLZ_HVIEW_CLOSE){v->show_about=!v->history_virtual;v->history_virtual=false;}
  return false;
 }
 int cat=settings_category(v);
 if(cat>=0&&!v->show_settings&&!v->plugin_confirm){
  if((keys&HidNpadButton_Left)&&(cat==0||cat==1||cat==3||cat==7||cat==8||cat==9)){keys=HidNpadButton_B;}
  if(keys&(HidNpadButton_L|HidNpadButton_R)){PlzSettingsPanel panel;settings_panel_prepare(v,&panel,cat);if(panel.count>PLZ_SETTINGS_PANEL_PAGE){size_t to=panel.selected;if(keys&HidNpadButton_L)to=to>=PLZ_SETTINGS_PANEL_PAGE?to-PLZ_SETTINGS_PANEL_PAGE:0;else{to+=PLZ_SETTINGS_PANEL_PAGE;if(to>=panel.count)to=panel.count-1;}settings_set_row(v,(unsigned)cat,to);return false;}}
 }
 if(v->show_placement){
  PlzPlacementAction act={0};
  if(keys&HidNpadButton_B)act=plz_home_placement_view_command(&v->placement_view,PLZ_PLACE_BACK,v->display_rows,v->count);
  else if(keys&HidNpadButton_A)act=plz_home_placement_view_command(&v->placement_view,PLZ_PLACE_ACCEPT,v->display_rows,v->count);
  else if(v->placement_view.stage==PLZ_PLACE_MENU){if(keys&HidNpadButton_Up)act=plz_home_placement_view_command(&v->placement_view,PLZ_PLACE_PREVIOUS,v->display_rows,v->count);else if(keys&HidNpadButton_Down)act=plz_home_placement_view_command(&v->placement_view,PLZ_PLACE_NEXT,v->display_rows,v->count);}
  else if(v->placement_view.stage==PLZ_PLACE_EDIT){int dx=!!(keys&HidNpadButton_Right)-!!(keys&HidNpadButton_Left),dy=!!(keys&HidNpadButton_Down)-!!(keys&HidNpadButton_Up),page=!!(keys&HidNpadButton_R)-!!(keys&HidNpadButton_L);if(dx||dy||page){size_t to=plz_menu_move_config(v->appearance.style,v->count,v->selected,dx,dy,page,&v->layout);display_choose(v,to);plz_home_placement_view_choose(&v->placement_view,to);}}
  placement_action(v,s,act);return false;
 }
 if(v->show_discovery){
  if(keys&HidNpadButton_B){v->show_discovery=false;v->discovery_show_names=false;v->show_diag_category=true;return false;}
  if(keys&HidNpadButton_X)v->discovery_show_names=!v->discovery_show_names;
  size_t pages=(plz_session_scan_diagnostics(s).recent+7)/8;if(!pages)pages=1;
  if((keys&(HidNpadButton_L|HidNpadButton_Up))&&v->discovery_page)v->discovery_page--;
  if((keys&(HidNpadButton_R|HidNpadButton_Down))&&v->discovery_page+1<pages)v->discovery_page++;
  return false;
 }
 if(v->show_controller_status){
  if(v->controller_view.testing){if(keys&HidNpadButton_B)plz_controller_view_test(&v->controller_view,false);return false;}
  if(keys&HidNpadButton_B){v->show_controller_status=false;v->show_diag_category=!v->controller_virtual;v->controller_virtual=false;return false;}
  if(keys&HidNpadButton_A)plz_controller_view_test(&v->controller_view,true);
  else if(keys&HidNpadButton_X)plz_controller_status_tick(&v->controllers,armTicksToNs(armGetSystemTick()),true);
  else if(keys&HidNpadButton_L)plz_controller_view_page(&v->controller_view,-1);
  else if(keys&HidNpadButton_R)plz_controller_view_page(&v->controller_view,1);
  else if(keys&HidNpadButton_Up)plz_controller_view_move(&v->controller_view,-1);
  else if(keys&HidNpadButton_Down)plz_controller_view_move(&v->controller_view,1);
  return false;
 }
 if(v->show_diag_category){
  if(keys&(HidNpadButton_B|HidNpadButton_Left)){v->show_diag_category=false;v->show_settings=true;return false;}
  if(keys&HidNpadButton_Up)v->diag_selected=(v->diag_selected+1)%2;else if(keys&HidNpadButton_Down)v->diag_selected=(v->diag_selected+1)%2;
  if(keys&HidNpadButton_A){v->show_diag_category=false;if(v->diag_selected==1){v->show_discovery=true;v->discovery_page=0;v->discovery_show_names=false;}else{v->show_diagnostics=true;v->diagnostics_from_settings=true;plz_diagnostics_view_init(&v->diagnostics_view);diagnostic_counts(v,s);diagnostic_capture(v);}}
  return false;
 }
 if(v->show_diagnostics){
  if(keys&HidNpadButton_B)diagnostics_action(v,s,PLZ_DIAG_ACTION_BACK,dir_ok);
  else if(keys&HidNpadButton_X)diagnostics_action(v,s,PLZ_DIAG_ACTION_EXPORT,dir_ok);
  else if(keys&HidNpadButton_A)diagnostics_action(v,s,plz_diagnostics_view_accept(&v->diagnostics_view),dir_ok);
  else if(keys&HidNpadButton_L)plz_diagnostics_view_page(&v->diagnostics_view,-1);
  else if(keys&HidNpadButton_R)plz_diagnostics_view_page(&v->diagnostics_view,1);
  else if(keys&HidNpadButton_Up)plz_diagnostics_view_move(&v->diagnostics_view,-1);
  else if(keys&HidNpadButton_Down)plz_diagnostics_view_move(&v->diagnostics_view,1);
  return false;
 }
 if(v->show_card_dialog){
  if(keys&HidNpadButton_B){v->show_card_dialog=false;return false;}
  if(keys&HidNpadButton_A){v->card_dialog_status=plz_card_recheck(&v->cartridge,v->card_target,plz_card_ns_snapshot,plz_card_ns_source,v->ns);
   if(dir_ok&&v->cartridge.dirty)(void)plz_card_save(CONFIG_DIR,&v->cartridge);
   if(!v->card_dialog_status.block_launch){v->show_card_dialog=false;snprintf(v->notice,sizeof v->notice,"Game card checked; press Open to play");}
  }return false;
 }
 if(v->browser){
  if(v->fileops&&plz_fileops_panel_stage(v->fileops)!=PLZ_FOP_CLOSED){
   PlzFileOpsCommand c=PLZ_FOP_NONE;
   if(keys&HidNpadButton_B)c=PLZ_FOP_BACK;
   else if(keys&HidNpadButton_A)c=PLZ_FOP_ACCEPT;
   else if(keys&(HidNpadButton_X|HidNpadButton_Y))c=PLZ_FOP_EXTRA;
   else if(keys&HidNpadButton_Plus)c=PLZ_FOP_FINISH;
   else if(keys&HidNpadButton_Up)c=PLZ_FOP_UP;
   else if(keys&HidNpadButton_Down)c=PLZ_FOP_DOWN;
   else if(keys&HidNpadButton_Left)c=PLZ_FOP_LEFT;
   else if(keys&HidNpadButton_Right)c=PLZ_FOP_RIGHT;
   else if(keys&(HidNpadButton_L|HidNpadButton_ZL))c=PLZ_FOP_PREV_PAGE;
   else if(keys&(HidNpadButton_R|HidNpadButton_ZR))c=PLZ_FOP_NEXT_PAGE;
   plz_fileops_panel_command(v->fileops,c);
   if(plz_fileops_panel_stage(v->fileops)==PLZ_FOP_CLOSED)(void)plz_file_browser_refresh(v->browser);
   return false;
  }
  if(v->browser_virtual&&plz_file_browser_workspace_pending(v->browser))return false;
  if(v->browser_virtual&&plz_file_browser_search_active(v->browser)){
   if(keys&HidNpadButton_B)plz_file_browser_search_done(v->browser,false);
   else if(keys&HidNpadButton_Plus)plz_file_browser_search_done(v->browser,true);
   else if(keys&HidNpadButton_X)plz_file_browser_search_backspace(v->browser);
   else if(keys&HidNpadButton_A)plz_file_browser_search_press(v->browser,plz_file_browser_search_key(v->browser));
   else plz_file_browser_search_move(v->browser,!!(keys&HidNpadButton_Right)-!!(keys&HidNpadButton_Left),!!(keys&HidNpadButton_Down)-!!(keys&HidNpadButton_Up));
   return false;
  }
  if(v->browser_virtual&&!plz_file_browser_info(v->browser)){
   if(keys&HidNpadButton_StickR){(void)plz_file_browser_rename_open(v->browser);return false;}
   if(keys&HidNpadButton_Plus){(void)plz_file_browser_workspace_open(v->browser);return false;}
   if(keys&HidNpadButton_Y){(void)plz_file_browser_search_open(v->browser);return false;}
   if(keys&HidNpadButton_Minus){(void)plz_file_browser_root(v->browser);return false;}
   if(keys&(HidNpadButton_Left|HidNpadButton_Right)){plz_file_browser_filter_step(v->browser,keys&HidNpadButton_Left?-1:1);return false;}
   if(keys&(HidNpadButton_ZL|HidNpadButton_ZR)){plz_file_browser_sort_step(v->browser,keys&HidNpadButton_ZL?-1:1);return false;}
  }
  if(!v->browser_virtual&&!v->recovery&&(keys&(HidNpadButton_Y|HidNpadButton_Plus))){
   if(!v->fileops)v->fileops=plz_fileops_panel_new("sdmc:/");
   if(v->fileops){if(keys&HidNpadButton_Plus)(void)plz_fileops_panel_open_trash(v->fileops);else (void)plz_fileops_panel_open(v->fileops,v->browser);}
   return false;
  }
  if(keys&HidNpadButton_B){if(!plz_file_browser_back(v->browser)){plz_file_browser_close(v->browser);v->browser=NULL;if(!v->browser_virtual)v->show_settings=true;v->browser_virtual=false;}return false;}
  if(keys&HidNpadButton_Up)plz_file_browser_move(v->browser,-1);
  if(keys&HidNpadButton_Down)plz_file_browser_move(v->browser,1);
  if(keys&HidNpadButton_L)plz_file_browser_page(v->browser,-1);
  if(keys&HidNpadButton_R)plz_file_browser_page(v->browser,1);
  if(keys&HidNpadButton_X){
   if(!v->browser_virtual&&plz_file_browser_discovery_action(v->browser)){char path[PLZ_PATH_CAP];
    if(plz_file_browser_info_path(v->browser,path,sizeof path)){
     if(plz_session_refresh_selected_nro(s,path))plz_file_browser_discovery(v->browser,"Checking selected NRO on scan worker...",false);
     else plz_file_browser_discovery(v->browser,"Scan busy or unavailable. Wait before retrying.",false);
    }
   }else if(!plz_file_browser_info(v->browser))(void)plz_file_browser_refresh(v->browser);
  }
  if(keys&HidNpadButton_A)(void)plz_file_browser_accept(v->browser);
  return false;
 }
 if(v->multi_pick){
  PlzLibrary*l=plz_session_library(s);size_t n=plz_folder_count(l)+1;
  if(keys&HidNpadButton_B){v->multi_pick=false;return false;}
  if(keys&HidNpadButton_Up)v->multi_target=(v->multi_target+n-1)%n;
  if(keys&HidNpadButton_Down)v->multi_target=(v->multi_target+1)%n;
  if(keys&HidNpadButton_A){
   const PlzFolder*f=v->multi_target?plz_folder_at(l,v->multi_target-1):NULL;const char*ids[128];for(size_t i=0;i<v->multi_count;i++)ids[i]=v->multi_ids[i];
   PlzResult r=plz_entries_move_to_folder(l,ids,v->multi_count,f?f->id:0);
   if(r==PLZ_OK){PlzConfigResult saved=dir_ok?plz_session_save(s):PLZ_CONFIG_IO;snprintf(v->notice,sizeof v->notice,saved==PLZ_CONFIG_OK?"Moved %zu apps":"Moved %zu apps - not saved",v->multi_count);v->multi_count=0;v->multi_pick=v->multi_active=false;entries(v,s);}
   else snprintf(v->notice,sizeof v->notice,"Move rejected; no entries changed");
  }return false;
 }
 if(v->multi_active){
  if(keys&HidNpadButton_B){v->multi_active=false;v->multi_count=0;return false;}
  if(keys&HidNpadButton_A){multi_toggle(v,v->count?v->entry[v->selected]:NULL);return false;}
  if(keys&HidNpadButton_Y){if(v->multi_count){v->multi_pick=true;v->multi_target=0;}return false;}
  int dx=!!(keys&HidNpadButton_Right)-!!(keys&HidNpadButton_Left),dy=!!(keys&HidNpadButton_Down)-!!(keys&HidNpadButton_Up),pg=!!(keys&HidNpadButton_R)-!!(keys&HidNpadButton_L);
  if(dx||dy||pg){v->selected=plz_menu_move_config(v->appearance.style,v->count,v->selected,dx,dy,pg,&v->layout);display_choose(v,v->selected);}
  return false;
 }
 if(v->tutorial.active){
  PlzTutorialOutcome out=PLZ_TUTORIAL_STAY;
  if(keys&HidNpadButton_B)out=plz_tutorial_command(&v->tutorial,&v->tutorial_pref,PLZ_TUTORIAL_BACK);
  else if(keys&HidNpadButton_A)out=plz_tutorial_command(&v->tutorial,&v->tutorial_pref,PLZ_TUTORIAL_ACCEPT);
  else if(keys&HidNpadButton_X)out=plz_tutorial_command(&v->tutorial,&v->tutorial_pref,PLZ_TUTORIAL_SKIP);
  else if(keys&HidNpadButton_Left)out=plz_tutorial_command(&v->tutorial,&v->tutorial_pref,PLZ_TUTORIAL_PREVIOUS);
  else if(keys&HidNpadButton_Right)out=plz_tutorial_command(&v->tutorial,&v->tutorial_pref,PLZ_TUTORIAL_NEXT);
  if(out==PLZ_TUTORIAL_DONE&&dir_ok)(void)plz_tutorial_save(CONFIG_DIR,&v->tutorial_pref);
  return false;
 }
 if(v->show_controls){
  if(keys&HidNpadButton_B){v->show_controls=false;v->show_settings=true;return false;}
  if(keys&HidNpadButton_Up)v->controls_selected=(v->controls_selected+PLZ_CONTROL_ACTION_COUNT-1)%PLZ_CONTROL_ACTION_COUNT;
  if(keys&HidNpadButton_Down)v->controls_selected=(v->controls_selected+1)%PLZ_CONTROL_ACTION_COUNT;
  if(keys&HidNpadButton_Left)(void)plz_controls_cycle(&v->controls_editing,(PlzControlAction)v->controls_selected,-1);
  if(keys&HidNpadButton_Right)(void)plz_controls_cycle(&v->controls_editing,(PlzControlAction)v->controls_selected,1);
  if(keys&HidNpadButton_X)v->controls_editing=plz_controls_defaults();
  if(keys&HidNpadButton_A){PlzControlsResult r=dir_ok?plz_controls_save(CONFIG_DIR,&v->controls_editing):PLZ_CONTROLS_IO;if(r==PLZ_CONTROLS_OK){v->controls=v->controls_editing;v->show_controls=false;v->show_settings=true;snprintf(v->notice,sizeof v->notice,"Controls saved");}else snprintf(v->notice,sizeof v->notice,"Controls not saved");}
  return false;
 }
 if(v->search.active){
  PlzLibrary*l=plz_session_library(s);int dx=!!(keys&HidNpadButton_Right)-!!(keys&HidNpadButton_Left),dy=!!(keys&HidNpadButton_Down)-!!(keys&HidNpadButton_Up);
  if(dx||dy)plz_search_panel_move(&v->search,&v->library_view,dx,dy);
  PlzSearchAction act=PLZ_SEARCH_STAY;
  if(keys&HidNpadButton_B)act=plz_search_panel_command(&v->search,&v->library_view,l,PLZ_SEARCH_CANCEL);
  else if(keys&HidNpadButton_A)act=plz_search_panel_command(&v->search,&v->library_view,l,PLZ_SEARCH_ACCEPT);
  else if(keys&HidNpadButton_X)act=plz_search_panel_command(&v->search,&v->library_view,l,PLZ_SEARCH_BACKSPACE);
  else if(keys&HidNpadButton_Plus)act=plz_search_panel_command(&v->search,&v->library_view,l,PLZ_SEARCH_CLEAR);
  else if(keys&HidNpadButton_Y)act=plz_search_panel_command(&v->search,&v->library_view,l,PLZ_SEARCH_FOCUS_NEXT);
  else if(keys&HidNpadButton_L)act=plz_search_panel_command(&v->search,&v->library_view,l,PLZ_SEARCH_PAGE_PREV);
  else if(keys&HidNpadButton_R)act=plz_search_panel_command(&v->search,&v->library_view,l,PLZ_SEARCH_PAGE_NEXT);
  else if(keys&HidNpadButton_ZL)act=plz_search_panel_command(&v->search,&v->library_view,l,PLZ_SEARCH_FILTER_PREV);
  else if(keys&HidNpadButton_ZR)act=plz_search_panel_command(&v->search,&v->library_view,l,PLZ_SEARCH_FILTER_NEXT);
  if(act==PLZ_SEARCH_STAY)return false;
  entries(v,s);
  if(act==PLZ_SEARCH_CANCELLED)return false;
  keys=HidNpadButton_A; /* explicit accept after choosing a result */
 }
 if(v->show_access){
  if(keys&HidNpadButton_B){v->show_access=false;v->show_settings=true;return false;}
  if(keys&HidNpadButton_Up)v->access_selected=plz_accessibility_move(v->access_selected,-1);
  if(keys&HidNpadButton_Down)v->access_selected=plz_accessibility_move(v->access_selected,1);
  if(keys&HidNpadButton_Left)(void)plz_accessibility_adjust(&v->access_editing,v->access_selected,-1);
  if(keys&HidNpadButton_Right)(void)plz_accessibility_adjust(&v->access_editing,v->access_selected,1);
  if(keys&HidNpadButton_X)v->access_editing=plz_accessibility_defaults();
  if(keys&HidNpadButton_A){
   PlzAccessResult r=dir_ok?plz_accessibility_save(CONFIG_DIR,&v->access_editing):PLZ_ACCESS_IO;
   if(r==PLZ_ACCESS_OK){v->accessibility=v->access_editing;v->show_access=false;v->show_settings=true;snprintf(v->notice,sizeof v->notice,"Accessibility saved");}
   else snprintf(v->notice,sizeof v->notice,"Accessibility settings not saved");
  }
  return false;
 }
 if(v->show_layout){
  if(keys&HidNpadButton_B){v->show_layout=false;v->show_themes=v->layout_from_themes;v->show_settings=!v->layout_from_themes;return false;}
  size_t fields=plz_layout_field_count();
  if(keys&HidNpadButton_Up)v->layout_selected=(v->layout_selected+fields-1)%fields;
  if(keys&HidNpadButton_Down)v->layout_selected=(v->layout_selected+1)%fields;
  if(keys&(HidNpadButton_Left|HidNpadButton_Right))v->layout_invalid=!plz_layout_adjust(&v->layout_editing,v->layout_selected,(keys&HidNpadButton_Right)?1:-1);
  if(keys&HidNpadButton_Y){plz_layout_defaults(&v->layout_editing);v->layout_invalid=false;}
  if(keys&HidNpadButton_X){PlzLayoutResult r=plz_layout_read(CONFIG_ROOT "/themes/Custom/layout.cfg",&v->layout_editing);v->layout_invalid=r!=PLZ_LAYOUT_OK;snprintf(v->notice,sizeof v->notice,"%s",r==PLZ_LAYOUT_OK?"Custom layout read":"Custom layout missing or invalid");}
  if(keys&HidNpadButton_A){PlzLayoutResult r=dir_ok?plz_layout_save(CONFIG_DIR,&v->layout_editing):PLZ_LAYOUT_IO;if(r==PLZ_LAYOUT_OK){v->layout=v->layout_editing;background_reload(v);v->show_layout=false;v->show_themes=v->layout_from_themes;v->show_settings=!v->layout_from_themes;snprintf(v->notice,sizeof v->notice,"Layout saved");}else snprintf(v->notice,sizeof v->notice,"Layout not saved");}
  return false;
 }
 if(v->show_audio){
  if(keys&HidNpadButton_B){if(audio_dirty(v))(void)audio_save(v,dir_ok);v->show_audio=false;v->show_settings=v->audio_from_settings;return false;}
  if(keys&HidNpadButton_Up)v->audio_selected=(v->audio_selected+4)%5;
  if(keys&HidNpadButton_Down)v->audio_selected=(v->audio_selected+1)%5;
  if(v->audio_selected==4){if(keys&HidNpadButton_A)player_open(v);return false;}
  if((keys&(HidNpadButton_Left|HidNpadButton_Right))||((keys&HidNpadButton_A)&&(v->audio_selected==0||v->audio_selected==3))){
   if(v->audio_selected==0)v->audio_pref.enabled=!v->audio_pref.enabled;
   else if(v->audio_selected==3)v->audio_pref.homebrew_channel=!v->audio_pref.homebrew_channel;
   else{unsigned*gain=v->audio_selected==1?&v->audio_pref.music:&v->audio_pref.sfx;int n=(int)*gain+(keys&HidNpadButton_Right?5:-5);*gain=(unsigned)(n<0?0:n>100?100:n);}
   plz_audio_device_gains(v->audio,v->appearance.style,v->audio_pref);
   if(audio_dirty(v))(void)audio_save(v,dir_ok);
  }
  if(keys&HidNpadButton_X)plz_audio_device_music(v->audio,v->appearance.style,v->audio_pref);
  if((keys&HidNpadButton_A)&&(v->audio_selected==1||v->audio_selected==2)&&audio_dirty(v))(void)audio_save(v,dir_ok);
  return false;
 }
 if(v->accessibility.navigation_sfx&&(keys&HidNpadButton_B)){bool folder=main_screen(v)&&!v->dock_focus&&(v->library_view.kind==PLZ_VIEW_FOLDER||v->library_view.generated_folder);plz_audio_device_event(v->audio,v->appearance.style,folder?PLZ_AUDIO_FOLDER_CLOSE:PLZ_AUDIO_BACK);}
 else if(v->accessibility.navigation_sfx&&(keys&HidNpadButton_A)){bool folder=main_screen(v)&&!v->dock_focus&&!v->multi_active&&display_folder(v,plz_session_library(s),v->selected)!=NULL;plz_audio_device_event(v->audio,v->appearance.style,folder?PLZ_AUDIO_FOLDER_OPEN:PLZ_AUDIO_CONFIRM);}
 else if(v->accessibility.navigation_sfx&&(keys&(HidNpadButton_L|HidNpadButton_R)))plz_audio_device_event(v->audio,v->appearance.style,PLZ_AUDIO_PAGE);
 else if(v->accessibility.navigation_sfx&&(keys&(HidNpadButton_AnyLeft|HidNpadButton_AnyRight|HidNpadButton_AnyUp|HidNpadButton_AnyDown)))plz_audio_device_event(v->audio,v->appearance.style,PLZ_AUDIO_SELECT);

 if(v->show_system){
  if(keys&HidNpadButton_B){v->show_system=false;v->show_settings=true;return false;}
  if(keys&HidNpadButton_Up)v->storage_selected=(v->storage_selected+5)%6;
  if(keys&HidNpadButton_Down)v->storage_selected=(v->storage_selected+1)%6;
  if((keys&HidNpadButton_X)||((keys&HidNpadButton_A)&&v->storage_selected==5))plz_system_storage(&v->system_device,&v->system_status);

  return false;
 }
 if(v->organization.stage!=PLZ_ORG_CLOSED){
  PlzLibrary*l=plz_session_library(s);
  if(keys&HidNpadButton_B){plz_org_cancel(&v->organization);return false;}
  if(keys&HidNpadButton_X){if(v->organization.stage==PLZ_ORG_INFO){const PlzEntry*e=plz_entry_find(l,v->organization.identity);if(e&&v->icon_worker)artwork_audit_request(v,e,true);return false;}plz_org_backspace(&v->organization);}
  if(keys&HidNpadButton_Plus){organization_result(v,s,plz_org_finish_name(&v->organization,&v->library_view,l),dir_ok);return false;}
  int dx=!!(keys&HidNpadButton_AnyRight)-!!(keys&HidNpadButton_AnyLeft);
  int dy=!!(keys&HidNpadButton_AnyDown)-!!(keys&HidNpadButton_AnyUp);
  if(dx||dy)plz_org_move(&v->organization,l,dx,dy);
  if(keys&HidNpadButton_A)organization_result(v,s,plz_org_accept(&v->organization,&v->library_view,l),dir_ok);
  return false;
 }
 if(v->show_updates){
  if(v->update_virtual){
   if(v->local_update.stage!=PLZ_LUV_CLOSED&&v->local_update.read_only){
    bool busy=v->local_update.stage==PLZ_LUV_PROBING;plz_local_update_poll(&v->local_update);plz_local_update_command(&v->local_update,!busy&&!!(keys&HidNpadButton_A),!!(keys&HidNpadButton_B));
   }
   if(v->local_update.stage==PLZ_LUV_CLOSED||!v->local_update.read_only){plz_local_update_close(&v->local_update);v->show_updates=false;v->update_virtual=false;}
   return false;
  }
  if(v->local_update.stage!=PLZ_LUV_CLOSED){bool busy=v->local_update.stage==PLZ_LUV_PROBING||v->local_update.stage==PLZ_LUV_STAGING;plz_local_update_poll(&v->local_update);plz_local_update_command(&v->local_update,!busy&&!!(keys&HidNpadButton_A),!!(keys&HidNpadButton_B));return false;}
  if(keys&HidNpadButton_B){if(v->release_check){release_stop(v);for(unsigned i=0;i<PLZ_UPDATE_COUNT;i++)if(v->updates.row[i].status==PLZ_UPDATE_CHECKING)plz_update_error(&v->updates,(PlzUpdateComponent)i);}v->show_updates=false;if(!v->show_kaihen&&!v->update_home_origin)v->show_advanced=true;v->update_home_origin=false;return false;}
  if(keys&HidNpadButton_X){release_begin(v);return false;}
  if(keys&HidNpadButton_Up)plz_update_move(&v->updates,-1);
  if(keys&HidNpadButton_Down)plz_update_move(&v->updates,1);
  if(keys&HidNpadButton_A){
   if(v->updates.selected==PLZ_UPDATE_PLAZA){plz_local_update_open(&v->local_update);return false;}
   if(v->updates.selected==PLZ_UPDATE_KAIHEN){v->reload_confirm=true;return false;}
   const char*path=plz_update_handoff_path((PlzUpdateComponent)v->updates.selected);
   if(path){
    /* Delegate only to an existing, freshly recognized ordinary NRO.
       No special arguments, firmware writes, force-reload or auto update. */
    const PlzLoader loader={loader_available,loader_set_next,NULL};
    bool scanning=plz_session_scan_state(s)==PLZ_SCAN_ACTIVE;plz_session_stop_scan(s);audio_suspend(v);
    PlzLaunchResult r=plz_launch_homebrew(s,path,&loader);
    if(r==PLZ_LAUNCH_READY){(void)plz_entry_record_launch(plz_session_library(s),path);if(dir_ok)(void)plz_session_save(s);navigation_save(v,s,dir_ok);return true;}
    audio_resume(v);if(scanning)(void)plz_session_quick_refresh(s);
    snprintf(v->notice,sizeof v->notice,"Existing BreRun unavailable; use its official updater");
   }else snprintf(v->notice,sizeof v->notice,"Official release source shown; automatic installation unavailable");
  }
  return false;
 }
 if(v->show_library_picker){
  if(keys&HidNpadButton_B){v->show_library_picker=false;v->show_settings=v->library_from_settings;return false;}
  unsigned n=v->library_from_settings?PICKER_COUNT-1:PICKER_COUNT;
  if(keys&HidNpadButton_Up)v->picker_selected=(v->picker_selected+n-1)%n;
  if(keys&HidNpadButton_Down)v->picker_selected=(v->picker_selected+1)%n;
  if(keys&HidNpadButton_A){if(v->picker_selected==PICKER_COUNT-1){rom_open(v,true);return false;}v->show_library_picker=false;v->dock_focus=false;if(v->picker_selected==PICKER_STANDARD){size_t imported=plz_session_import_hbmenu_favourites(s);if(imported&&dir_ok)(void)plz_session_save(s);snprintf(v->notice,sizeof v->notice,"Imported %zu HBMenu favourites",imported);plz_library_view_select(&v->library_view,plz_session_library(s),PLZ_VIEW_FAVOURITES,0);}else plz_library_view_select(&v->library_view,plz_session_library(s),picker_views[v->picker_selected],0);entries_current(v,s);}
  return false;
 }
 if(v->show_themes){
  if(v->theme_virtual&&(keys&HidNpadButton_R)){v->show_themes=false;v->show_theme_assets=true;v->theme_assets_from_settings=false;v->theme_asset_selected=0;v->palette_preset_result=dir_ok?plz_palette_preset_read(CONFIG_DIR,v->appearance.style,&v->palette_preset):PLZ_APPEAR_IO;return false;}
  if(keys&HidNpadButton_B){v->show_themes=false;v->theme_virtual=false;v->show_settings=v->theme_from_settings;return false;}
  if(keys&HidNpadButton_Up)v->theme_selected=(v->theme_selected+7)%8;
  if(keys&HidNpadButton_Down)v->theme_selected=(v->theme_selected+1)%8;
  if(keys&HidNpadButton_A){apply_theme(v,dir_ok,s);return false;}
  if(keys&HidNpadButton_X){v->show_themes=false;v->editor_from_themes=true;v->editing=v->appearance;plz_color_editor_start(&v->editor);v->show_editor=true;}
  if(keys&HidNpadButton_Y){v->show_themes=false;v->layout_from_themes=true;v->layout_editing=v->layout;v->show_layout=true;v->layout_selected=0;v->layout_invalid=false;}
  return false;
 }
 if(v->restore_confirm){
  if(keys&HidNpadButton_B){v->restore_confirm=false;v->show_advanced=true;return false;}
  if(keys&HidNpadButton_A){
   unsigned saved=0;const unsigned cats[]={0,1,2,4,5};for(unsigned i=0;i<sizeof cats/sizeof cats[0];i++)if(reset_category(v,s,cats[i],dir_ok))saved++;
   v->restore_confirm=false;v->show_advanced=true;
   if(saved==5)snprintf(v->notice,sizeof v->notice,"Visual/audio defaults restored");
   else snprintf(v->notice,sizeof v->notice,"Saved %u/5 categories; failed categories kept previous settings",saved);
  }return false;
 }
 if(v->show_kaihen&&!v->show_updates){
  if(v->plugins)(void)plz_plugins_poll(v->plugins,&v->plugin_snapshot);
  if(v->plugin_confirm){if(keys&HidNpadButton_B)v->plugin_confirm=false;else if(keys&HidNpadButton_A){v->plugin_confirm=false;if(!plz_plugins_action(v->plugins,v->plugin_generation,v->plugin_target,v->plugin_action,true))snprintf(v->notice,sizeof v->notice,"Action refused - refresh plugin status");}return false;}
  if(keys&(HidNpadButton_B|HidNpadButton_Left)){v->show_kaihen=false;v->show_settings=true;return false;}
  size_t n=v->plugin_snapshot.count+3;if(v->kaihen_selected>=n)v->kaihen_selected=2;
  if(keys&HidNpadButton_Up)v->kaihen_selected=(unsigned)((v->kaihen_selected+n-1)%n);
  if(keys&HidNpadButton_Down)v->kaihen_selected=(unsigned)((v->kaihen_selected+1)%n);
  if((keys&HidNpadButton_Y)||((keys&HidNpadButton_A)&&v->kaihen_selected==2)){v->notice[0]=0;if(v->plugins)(void)plz_plugins_refresh(v->plugins);return false;}
  if((keys&HidNpadButton_A)&&v->kaihen_selected==0){v->reload_confirm=true;return false;}
  if((keys&HidNpadButton_A)&&v->kaihen_selected==1){v->show_updates=true;return false;}
  if((keys&(HidNpadButton_A|HidNpadButton_X))&&v->kaihen_selected>=3){
   const PlzPluginRow*r=&v->plugin_snapshot.rows[v->kaihen_selected-3];PlzPluginAction action=keys&HidNpadButton_X?PLZ_PLUGIN_RESTART:r->state==PLZ_PLUGIN_STOPPED?PLZ_PLUGIN_START:PLZ_PLUGIN_STOP;
   if(plz_plugins_action_allowed(&v->plugin_snapshot,r->name,action)){v->plugin_action=action;v->plugin_generation=v->plugin_snapshot.generation;snprintf(v->plugin_target,sizeof v->plugin_target,"%s",r->name);v->plugin_confirm=true;v->notice[0]=0;}
   else snprintf(v->notice,sizeof v->notice,"Action unavailable - check verified plugin status");
  }
  return false;
 }
 if(v->show_profile_editor){
  if(keys&HidNpadButton_B){v->show_profile_editor=false;v->show_advanced=true;v->notice[0]=0;return false;}
  if(keys&HidNpadButton_Up)v->profile_selected=(v->profile_selected+PLZ_OVERLAY_FIELDS-1)%PLZ_OVERLAY_FIELDS;
  if(keys&HidNpadButton_Down)v->profile_selected=(v->profile_selected+1)%PLZ_OVERLAY_FIELDS;
  if(keys&HidNpadButton_Left)(void)plz_overlay_adjust(&v->profile_editing,v->profile_selected,-1);
  if(keys&HidNpadButton_Right)(void)plz_overlay_adjust(&v->profile_editing,v->profile_selected,1);
  if(keys&HidNpadButton_X)v->profile_editing=plz_overlay_defaults();
  if(keys&HidNpadButton_A){
   if(dir_ok&&!v->recovery&&plz_overlay_save(CONFIG_DIR,&v->profile_editing)==PLZ_OVERLAY_OK){
    v->profile=v->profile_editing;v->show_profile=v->profile.enabled;
    if(v->show_profile&&!v->cpu_meter)v->cpu_meter=plz_cpu_meter_open();
    plz_cpu_meter_enable(v->cpu_meter,v->show_profile);
    v->show_profile_editor=false;v->show_advanced=true;snprintf(v->notice,sizeof v->notice,"Overlay settings saved");
   }else snprintf(v->notice,sizeof v->notice,"Not saved - check SD/config; previous settings retained");
  }return false;
 }
 if(v->show_advanced){
  if(keys&HidNpadButton_B){v->show_advanced=false;v->show_settings=true;return false;}
  if(keys&HidNpadButton_Up)v->advanced_selected=(v->advanced_selected+PLZ_ADVANCED_ROWS-1)%PLZ_ADVANCED_ROWS;
  if(keys&HidNpadButton_Down)v->advanced_selected=(v->advanced_selected+1)%PLZ_ADVANCED_ROWS;
  if(keys&HidNpadButton_A){switch(v->advanced_selected){
   case 0:(void)plz_session_rescan(s);plz_icon_cache_clear(v->icons);{PlzInstalledProvider provider=v->installed.provider;plz_installed_init(&v->installed,&provider);}entries(v,s);snprintf(v->notice,sizeof v->notice,"Refreshing library");break;
   case 1:v->reload_confirm=true;break;
   case 2:v->show_advanced=false;v->show_profile_editor=true;v->profile_editing=v->profile;v->profile_selected=0;v->notice[0]=0;break;
   case 3:v->show_advanced=false;v->restore_confirm=true;break;
   case 4:v->show_advanced=false;v->diagnostics_from_settings=false;v->show_diagnostics=true;plz_diagnostics_view_init(&v->diagnostics_view);diagnostic_counts(v,s);diagnostic_capture(v);break;
   case 5:__nx_applet_exit_mode=0;return true;
  }}
  return false;
 }
 if(v->show_about){if(keys&HidNpadButton_B){v->show_about=false;v->show_settings=true;}else if(keys&HidNpadButton_A){v->show_about=false;plz_tutorial_open(&v->tutorial,false);}return false;}
 if(v->show_theme_assets){
  if(v->theme_virtual&&!v->theme_assets_from_settings){
   if(v->wallpaper_open){
    if(keys&(HidNpadButton_B|HidNpadButton_L)){v->wallpaper_open=false;wallpaper_preview_clear(v);v->notice[0]=0;return false;}
    if(keys&HidNpadButton_Up)wallpaper_preview_request(v,(v->wallpaper_selected+PLZ_WALLPAPER_SLOTS)%(PLZ_WALLPAPER_SLOTS+1));
    if(keys&HidNpadButton_Down)wallpaper_preview_request(v,(v->wallpaper_selected+1)%(PLZ_WALLPAPER_SLOTS+1));
    if(keys&HidNpadButton_X)wallpaper_preview_request(v,v->wallpaper_selected);
    if(keys&HidNpadButton_A){
     PlzBackgroundWorkerStatus status=plz_background_worker_status(v->wallpaper_worker);
     if(v->wallpaper_selected&&(status.state!=PLZ_BG_WORKER_READY||status.source!=PLZ_BG_SOURCE_EXPLICIT))snprintf(v->notice,sizeof v->notice,"Select a valid local image before applying");
     else{PlzWallpaperChoices candidate=v->wallpaper_choices;candidate.slots[v->appearance.style]=(unsigned char)v->wallpaper_selected;
      if(dir_ok&&plz_wallpaper_choices_save(CONFIG_DIR,&candidate)==PLZ_APPEAR_OK){v->wallpaper_choices=candidate;background_request(v,true);snprintf(v->notice,sizeof v->notice,"Wallpaper applied and saved");}
      else snprintf(v->notice,sizeof v->notice,"Wallpaper selection not saved");
     }
    }
    return false;
   }
   if(keys&HidNpadButton_Y){v->wallpaper_open=true;v->notice[0]=0;wallpaper_preview_request(v,v->wallpaper_choices.slots[v->appearance.style]);return false;}
   if(keys&(HidNpadButton_B|HidNpadButton_L)){v->show_theme_assets=false;v->show_themes=true;return false;}
   if(keys&HidNpadButton_Up)v->theme_asset_selected=(v->theme_asset_selected+5)%6;
   if(keys&HidNpadButton_Down)v->theme_asset_selected=(v->theme_asset_selected+1)%6;
   if(keys&HidNpadButton_X){
    PlzAppearanceResult result=dir_ok?plz_palette_preset_save(CONFIG_DIR,&v->appearance):PLZ_APPEAR_IO;
    v->palette_preset_result=dir_ok?plz_palette_preset_read(CONFIG_DIR,v->appearance.style,&v->palette_preset):PLZ_APPEAR_IO;
    snprintf(v->notice,sizeof v->notice,"%s",result==PLZ_APPEAR_OK?"Current palette saved as local preset":result==PLZ_APPEAR_EXISTS?"Preset already exists; not overwritten":"Preset not saved; existing files untouched");
    return false;
   }
   if(keys&HidNpadButton_A){
    if(v->theme_asset_selected==4){background_request(v,true);plz_audio_device_music(v->audio,v->appearance.style,v->audio_pref);snprintf(v->notice,sizeof v->notice,"Wallpaper and music reload requested");}
    else if(v->theme_asset_selected){PlzAppearance candidate;
     bool preview_ok=plz_appearance_palette_preview(&v->appearance,v->theme_asset_selected,&candidate);
     if(v->theme_asset_selected==5){
      preview_ok=v->palette_preset_result==PLZ_APPEAR_OK;
      if(preview_ok){candidate=v->appearance;candidate.palettes[candidate.style]=v->palette_preset;}
      else snprintf(v->notice,sizeof v->notice,"No valid local preset to apply");
     }
     if(preview_ok){
      PlzAppearanceResult r=dir_ok?plz_appearance_save(&candidate,CONFIG_DIR):PLZ_APPEAR_IO;
      if(r==PLZ_APPEAR_OK){v->appearance=candidate;v->theme_asset_selected=0;snprintf(v->notice,sizeof v->notice,"Palette saved");}
      else snprintf(v->notice,sizeof v->notice,"Palette not saved; current theme kept");
     }
    }
   }
   return false;
  }
  if(keys&HidNpadButton_B){v->show_theme_assets=false;v->show_settings=v->theme_assets_from_settings;return false;}
  if(keys&HidNpadButton_Up)v->theme_asset_selected=(v->theme_asset_selected+3)%4;
  if(keys&HidNpadButton_Down)v->theme_asset_selected=(v->theme_asset_selected+1)%4;
  if(keys&HidNpadButton_A){
   if(v->theme_asset_selected==0){v->show_theme_assets=false;v->show_themes=true;v->theme_selected=7;v->theme_from_settings=v->theme_assets_from_settings;apply_theme(v,dir_ok,s);}
   else if(v->theme_asset_selected==1){background_request(v,true);plz_audio_device_music(v->audio,v->appearance.style,v->audio_pref);snprintf(v->notice,sizeof v->notice,"Wallpaper and music reload requested");}
   else{PlzCustomColors*c=&v->appearance.palettes[v->appearance.style];const char*pal[2][5]={{"#F4F5F7","#FFFFFF","#252C39","#337CE5","#647287"},{"#242528","#34363B","#F5F6F7","#19D0C3","#A8AAB1"}};for(unsigned i=0;i<5;i++)plz_custom_color_set(c,(PlzColorSlot)i,pal[v->theme_asset_selected-2][i]);snprintf(v->notice,sizeof v->notice,"%s",save_status(dir_ok?plz_appearance_save(&v->appearance,CONFIG_DIR):PLZ_APPEAR_IO));}
  }return false;
 }
 if(v->category_reset_confirm){
  if(keys&HidNpadButton_B){v->category_reset_confirm=false;v->show_settings=true;return false;}
  if(keys&HidNpadButton_A){bool ok=reset_category(v,s,v->settings_selected,dir_ok);v->category_reset_confirm=false;v->show_settings=true;snprintf(v->notice,sizeof v->notice,"%s",ok?"Category defaults saved":"Category reset not saved; previous values kept");}
  return false;
 }
 if(v->show_settings){
  if(keys&HidNpadButton_B){v->show_settings=false;return false;}
  if(keys&HidNpadButton_Up)v->settings_selected=plz_settings_move(v->settings_selected,-1);
  if(keys&HidNpadButton_Down)v->settings_selected=plz_settings_move(v->settings_selected,1);
  if((keys&HidNpadButton_X)&&plz_settings_can_reset(v->settings_selected)){v->category_reset_confirm=true;v->show_settings=false;return false;}
  if(keys&(HidNpadButton_A|HidNpadButton_Right))settings_enter_category(v,v->settings_selected);
  return false;
 }
 if(v->show_editor){
  if(keys&HidNpadButton_B){v->show_editor=false;v->show_themes=v->editor_from_themes;v->show_settings=!v->editor_from_themes;return false;}
  if(keys&HidNpadButton_A){
   PlzAppearanceResult r=dir_ok?plz_appearance_save(&v->editing,CONFIG_DIR):PLZ_APPEAR_IO;
   snprintf(v->notice,sizeof v->notice,"%s",save_status(r));
   if(r==PLZ_APPEAR_OK){v->appearance=v->editing;v->show_editor=false;v->show_themes=v->editor_from_themes;v->show_settings=!v->editor_from_themes;}
   return false;
  }
  if(keys&HidNpadButton_Up)plz_color_editor_slot(&v->editor,-1);
  if(keys&HidNpadButton_Down)plz_color_editor_slot(&v->editor,1);
  if(keys&HidNpadButton_L)plz_color_editor_channel(&v->editor,-1);
  if(keys&HidNpadButton_R)plz_color_editor_channel(&v->editor,1);
  if(keys&HidNpadButton_Left)plz_color_editor_adjust(&v->editing,&v->editor,-5);
  if(keys&HidNpadButton_Right)plz_color_editor_adjust(&v->editing,&v->editor,5);
  if(keys&HidNpadButton_X)plz_color_editor_reset(&v->editing,&v->editor);
  return false;
 }
 PlzLibrary*l=plz_session_library(s);
 if(v->pointer_options){if(keys&HidNpadButton_B){v->pointer_options=false;return false;}if(keys&HidNpadButton_A){v->pointer_options=false;keys=HidNpadButton_Y;}else if(keys&HidNpadButton_Y)v->pointer_options=false;}
 if(keys&HidNpadButton_B){
  if(v->dock_focus){v->dock_focus=false;return false;}
  if((v->library_view.kind==PLZ_VIEW_FOLDER||v->library_view.generated_folder)&&v->folder_return_valid){v->library_view=v->folder_return;v->folder_return_valid=false;entries(v,s);return false;}
  if(v->library_view.kind==PLZ_VIEW_SEARCH&&v->search.prior.kind!=PLZ_VIEW_SEARCH){v->library_view=v->search.prior;entries(v,s);return false;}
  if(v->library_view.kind!=PLZ_VIEW_HOME){PlzViewKind back=(v->library_view.kind==PLZ_VIEW_FOLDER||v->library_view.generated_folder)&&!v->library_view.home_origin?PLZ_VIEW_FOLDERS:PLZ_VIEW_HOME;plz_library_view_select(&v->library_view,l,back,0);entries_current(v,s);}
  return false;
 }
 if((keys&HidNpadButton_X)&&v->count){const PlzVirtualApp*app=plz_library_view_virtual(&v->library_view,display_row(v,v->selected));if(app){if(plz_library_view_virtual_action(&v->library_view,l,app->id,PLZ_VIRTUAL_FAVOURITE,0)==PLZ_OK)(void)virtual_org_commit(v,s,app->id,PLZ_VIRTUAL_FAVOURITE,dir_ok);return false;}}
 if((keys&HidNpadButton_X)&&v->count&&v->entry[v->selected]){
  char identity[PLZ_PATH_CAP];snprintf(identity,sizeof identity,"%s",v->entry[v->selected]->path);
  PlzResult r=plz_library_view_toggle_favourite(&v->library_view,l);
  if(r==PLZ_OK){
   PlzConfigResult saved=dir_ok?plz_session_save(s):PLZ_CONFIG_IO;
   const PlzEntry*e=plz_entry_find(l,identity);favourite_feedback(v,identity,true);snprintf(v->notice,sizeof v->notice,"%s%s",e&&e->favourite?"Added to favourites":"Removed from favourites",saved==PLZ_CONFIG_OK?"":" - not saved");
  }
  entries(v,s);return false;
 }
 if(keys&HidNpadButton_Plus){v->show_settings=true;v->settings_selected=0;v->notice[0]=0;return false;}
 if(keys&HidNpadButton_Minus){(void)plz_search_panel_open(&v->search,&v->library_view,l);v->dock_focus=false;return false;}
 if((keys&HidNpadButton_Y)&&v->count){const PlzVirtualApp*app=plz_library_view_virtual(&v->library_view,display_row(v,v->selected));if(app){open_org(v,l);return false;}}
 if(keys&HidNpadButton_Y){if(v->library_view.kind==PLZ_VIEW_HOME&&(display_row(v,v->selected)==PLZ_HOME_EMPTY||v->direct_drag.undo_valid)){v->show_placement=true;plz_home_placement_view_open(&v->placement_view,plz_home_placement_mode(v->placement,v->appearance.style),(v->direct_drag.undo_valid||plz_home_placement_can_undo(v->placement,v->appearance.style)),v->selected);}else open_org(v,l);return false;}
  int dx=!!(keys&HidNpadButton_AnyRight)-!!(keys&HidNpadButton_AnyLeft);
 int dy=!!(keys&HidNpadButton_AnyDown)-!!(keys&HidNpadButton_AnyUp);
 int p=!!(keys&HidNpadButton_R)-!!(keys&HidNpadButton_L);
 if(!v->recovery&&plz_home_toolbar_count(&v->toolbar,v->appearance.style)){
  PlzMenuLayout menu;bool have=plz_menu_layout_config(v->appearance.style,v->count,v->selected,&v->layout,&menu);
  if(have){
   if(v->dock_focus){
    bool back=false;v->dock_selected=plz_home_toolbar_step_layout(&v->toolbar,&menu,v->dock_selected,dx,dy,&back);
    if(back){v->dock_focus=false;return false;}
    if(keys&HidNpadButton_A){(void)activate_dock(v,s,v->dock_selected);return false;}
    if(dx||dy)return false;
   }else if(plz_menu_enter_dock(&menu,dx,dy)){v->dock_focus=true;v->dock_selected=0;return false;}
  }else v->dock_focus=false;
 }

 if(dx||dy||p){v->previous_selected=v->selected;v->selection_tick=armTicksToNs(armGetSystemTick());v->selected=plz_menu_move_config(v->appearance.style,v->count,v->selected,dx,dy,p,&v->layout);display_choose(v,v->selected);return false;}
 if((keys&HidNpadButton_A)&&v->count&&display_row(v,v->selected)!=PLZ_HOME_EMPTY){
  const PlzVirtualApp*app=plz_library_view_virtual(&v->library_view,display_row(v,v->selected));if(app){if(virtual_open(v,s,app))navigation_save(v,s,dir_ok);return false;}
  const PlzFolder*f=display_folder(v,l,v->selected);
  if(f){if(plz_library_view_is_emulator_folder(f)){rom_open(v,false);if(v->show_rom)plz_rom_screen_show_apps(v->rom_screen);return false;}PlzLibraryView prior=v->library_view;if(plz_library_view_open_folder(&v->library_view,l,f->id)){v->folder_return=prior;v->folder_return_valid=true;entries_current(v,s);}return false;}
  return launch_entry(v,s,v->entry[v->selected],dir_ok);
 }
 return false;
}
static void label(const PlzPaint*p,int x,int y,int w,int h,int size,uint32_t c,const char*s){
 p->text(p->ctx,(PlzRect){x,y,w,h},size,c,PLZ_TEXT_LEFT,s);
}
/* Text remains high contrast at every panel opacity, including transparent. */
static void profile_line(const PlzPaint*p,const PlzDeveloperOverlay*pref,unsigned line,const char*text){
 PlzRect box=plz_overlay_line(pref,line),shadow=box;shadow.x++;shadow.y++;
 int font=(int)plz_overlay_text_size(pref,line);
 p->text(p->ctx,shadow,font,0x000000,PLZ_TEXT_LEFT,text);
 p->text(p->ctx,box,font,0xffffff,PLZ_TEXT_LEFT,text);
}
static bool in_rect(int x,int y,int rx,int ry,int w,int h){return x>=rx&&y>=ry&&x<rx+w&&y<ry+h;}
/* Hit targets mirror the original drawn dock geometry, not external apps. */
static bool activate_dock(View*v,PlzSession*s,unsigned index){
 PlzRect box;const PlzToolbarSlot*slot;if(!plz_home_toolbar_item(&v->toolbar,v->appearance.style,index,&box,&slot))return false;PlzDockAction action=slot->action;
 PlzLibrary*l=plz_session_library(s);plz_pointer_reset(&v->pointer_click);v->dock_focus=false;
 if(slot->app){const PlzEntry*e=plz_entry_find(l,slot->identity);if(e&&!e->hidden&&!e->content_only)snprintf(v->toolbar_launch,sizeof v->toolbar_launch,"%s",e->path);else snprintf(v->notice,sizeof v->notice,"Shortcut app unavailable");return true;}
 switch(action){
 case PLZ_DOCK_SEARCH:(void)plz_search_panel_open(&v->search,&v->library_view,l);break;
 case PLZ_DOCK_LIBRARY:v->show_library_picker=true;v->library_from_settings=false;v->picker_selected=0;break;
 case PLZ_DOCK_FOLDERS:plz_library_view_select(&v->library_view,l,PLZ_VIEW_FOLDERS,0);entries_current(v,s);break;
 case PLZ_DOCK_GAMES:plz_library_view_select(&v->library_view,l,PLZ_VIEW_GAMES,0);entries_current(v,s);break;
 case PLZ_DOCK_FAVOURITES:plz_library_view_select(&v->library_view,l,PLZ_VIEW_FAVOURITES,0);entries_current(v,s);break;
 case PLZ_DOCK_SETTINGS:v->show_settings=true;v->settings_selected=0;v->notice[0]=0;break;
 case PLZ_DOCK_THEMES:(void)virtual_open(v,s,plz_virtual_app_find(PLZ_VAPP_THEMES));break;
 case PLZ_DOCK_AUDIO:settings_enter_category(v,4);break;
 case PLZ_DOCK_PLAYER:(void)virtual_open(v,s,plz_virtual_app_find(PLZ_VAPP_SPOTIFY));break;
 case PLZ_DOCK_HISTORY:(void)virtual_open(v,s,plz_virtual_app_find(PLZ_VAPP_HISTORY));break;
 case PLZ_DOCK_FILES:(void)virtual_open(v,s,plz_virtual_app_find(PLZ_VAPP_FILES));break;
 case PLZ_DOCK_MONITOR:(void)virtual_open(v,s,plz_virtual_app_find(PLZ_VAPP_MONITOR));break;
 case PLZ_DOCK_STORE:(void)virtual_open(v,s,plz_virtual_app_find(PLZ_VAPP_STORE));break;
 case PLZ_DOCK_CONTROLLER:(void)virtual_open(v,s,plz_virtual_app_find(PLZ_VAPP_CONTROLLER));break;
 case PLZ_DOCK_STEAM_LIBRARY:(void)virtual_open(v,s,plz_virtual_app_find(PLZ_VAPP_STEAM_LIBRARY));break;
 case PLZ_DOCK_PC_CENTER:(void)virtual_open(v,s,plz_virtual_app_find(PLZ_VAPP_PC_CENTER));break;
 case PLZ_DOCK_ADDON_MANAGER:(void)virtual_open(v,s,plz_virtual_app_find(PLZ_VAPP_ADDONS));break;
 case PLZ_DOCK_UPDATE_CENTER:(void)virtual_open(v,s,plz_virtual_app_find(PLZ_VAPP_UPDATES));break;
 case PLZ_DOCK_TOOLS:open_org(v,l);break;
 case PLZ_DOCK_KAIHEN:settings_enter_category(v,PLZ_SETTINGS_KAIHEN);break;
 case PLZ_DOCK_EMULATORS:rom_open(v,false);break;
 }
 return true;
}
static bool quick_action(View*v,PlzSession*s,int x,int y){
 PlzMenuLayout menu;if(!plz_menu_layout_config(v->appearance.style,v->count,v->selected,&v->layout,&menu))return false;
 int i=plz_home_toolbar_hit_layout(&v->toolbar,&menu,x,y);if(i>=0)return activate_dock(v,s,(unsigned)i);
 return false;
}
static bool pointer_menu_layout(View*v,PlzMenuLayout*l){
 if(!plz_menu_layout_config(v->appearance.style,v->count,v->selected,&v->layout,l))return false;
 plz_menu_apply_accessibility(l,v->accessibility.text_scale,v->accessibility.ui_scale,v->accessibility.icon_scale,v->accessibility.touch_scale,v->accessibility.strong_outlines,v->accessibility.show_hints);
 if(v->last_visual_valid){const PlzMenuLayout*shown=&v->last_visual_layout;if(shown->style==l->style&&shown->count==l->count&&shown->selected==l->selected&&shown->start==l->start&&shown->capacity==l->capacity){l->motion_permille=shown->motion_permille;l->motion_direction=shown->motion_direction;l->motion_shift=shown->motion_shift;l->motion_window=shown->motion_window;l->scene_permille=shown->scene_permille;l->feedback_permille=shown->feedback_permille;l->feedback_slot=shown->feedback_slot;l->dock_focus=shown->dock_focus;}}
 return true;
}
static bool pointer_identity(View*v,const PlzLibrary*l,size_t slot,PlzDirectIdentity*out){
 *out=(PlzDirectIdentity){0};size_t row=display_row(v,slot);if(row==PLZ_HOME_EMPTY)return false;
 const PlzVirtualApp*a=plz_library_view_virtual(&v->library_view,row);if(a){out->virtual_id=a->id;return true;}
 const PlzFolder*f=display_folder(v,l,slot);if(f){out->folder=f->id;return true;}
 const PlzEntry*e=plz_library_view_entry(&v->library_view,l,row);if(!e||!e->path[0])return false;
 snprintf(out->path,sizeof out->path,"%s",e->path);return true;
}
static bool pointer_same(PlzDirectIdentity a,PlzDirectIdentity b){return a.folder==b.folder&&a.virtual_id==b.virtual_id&&!strcmp(a.path,b.path);}
/* Capture what the user actually pressed. A refreshed library or changed
 * scene may not redirect a completed tap to a different application. */
static void contact_update(View*v,PlzSession*s,u64 keys){
 PlzPointerDragEvent pd=plz_pointer_device_drag(&v->pointer);uint64_t now=armTicksToNs(armGetSystemTick())/1000000;
 /* Another captured pointer must not turn a concurrent finger release into an open. */
 if(v->pointer_event.source==PLZ_POINTER_TOUCH&&v->pointer_event.left&&pd.source!=PLZ_POINTER_TOUCH)v->pointer_event.left=false;
 if(pd.cancelled){memset(&v->contact,0,sizeof v->contact);return;}
 if(pd.source==PLZ_POINTER_NONE)return;
 int x=0,y=0;bool mapped=plz_pointer_map(pd.x,pd.y,frame_width,frame_height,&x,&y);PlzMenuLayout l;size_t slot=SIZE_MAX;
 bool main=main_screen(v)&&v->direct_drag.stage!=PLZ_DRAG_CONFIRM;
 bool hit=main&&mapped&&pointer_menu_layout(v,&l)&&plz_menu_touch(&l,pd.x,pd.y,frame_width,frame_height,&slot);
 PlzDirectIdentity id;bool occupied=hit&&pointer_identity(v,plz_session_library(s),slot,&id);
 if(pd.pressed){memset(&v->contact,0,sizeof v->contact);v->contact.source=pd.source;v->contact.down=true;v->contact.main=main;v->contact.slot=slot;v->contact.had_tile=occupied;
  if(occupied){v->contact.id=id;}v->contact.kind=v->library_view.kind;v->contact.folder=v->library_view.folder;v->contact.start_x=x;v->contact.start_y=y;v->contact.started=now;
 }
 if(v->contact.source!=pd.source)return;
 if(mapped){v->contact.x=x;v->contact.y=y;}
 if(!mapped||abs(x-v->contact.start_x)>18||abs(y-v->contact.start_y)>18||keys)v->contact.dragged=true;
 if(pd.released){
  v->contact.down=false;v->contact.released=true;v->contact.ended=now;
  v->contact.valid=v->contact.main&&main&&v->contact.had_tile&&occupied&&!v->contact.dragged&&now>=v->contact.started&&now-v->contact.started<450&&v->contact.kind==v->library_view.kind&&v->contact.folder==v->library_view.folder&&pointer_same(v->contact.id,id);
  if(v->contact.valid)v->contact.slot=slot;
  if(pd.source==PLZ_POINTER_TOUCH&&v->pointer_event.left&&((v->contact.had_tile&&!v->contact.valid)||(main&&hit&&!v->contact.valid)))v->pointer_event.left=false;
 }
}
static u64 handle_pointer(View*v,PlzSession*s,const PlzPointerEvent*e){
 if(v->show_placement){PlzMenuLayout l;PlzMenuLayout*lp=plz_menu_layout_config(v->appearance.style,v->count,v->selected,&v->layout,&l)?&l:NULL;if(lp)plz_menu_apply_accessibility(lp,v->accessibility.text_scale,v->accessibility.ui_scale,v->accessibility.icon_scale,v->accessibility.touch_scale,v->accessibility.strong_outlines,v->accessibility.show_hints);PlzPointerDragEvent d=plz_pointer_device_drag(&v->pointer);PlzPlacementAction a=plz_home_placement_view_pointer(&v->placement_view,lp,v->display_rows,v->count,&d,frame_width,frame_height,armTicksToNs(armGetSystemTick())/1000000);placement_action(v,s,a);return 0;}
 if(!e||(!e->active&&!e->left&&!e->right&&!e->wheel))return 0;
 int x=0,y=0,band=0;
 bool mapped=plz_pointer_map(e->x,e->y-band,frame_width,frame_height-2*band,&x,&y);
 if(v->service.kind!=PLZ_SERVICE_CLOSED){if(e->right)plz_service_command(&v->service,0,false,true);else if(mapped&&e->left)plz_service_touch(&v->service,x,y);return 0;}
 if(v->inventory_notice[0])return e->right||(mapped&&e->left&&plz_org_inventory_dismiss_touch(x,y))?HidNpadButton_B:0;
 if(v->history.active){PlzHistoryViewResult r=PLZ_HVIEW_STAY;if(e->right)r=plz_history_view_command(&v->history,PLZ_HVIEW_BACK);else if(e->wheel)r=plz_history_view_command(&v->history,e->wheel>0?PLZ_HVIEW_UP:PLZ_HVIEW_DOWN);else if(mapped&&e->left)r=plz_history_view_touch(&v->history,x,y);if(r==PLZ_HVIEW_CLOSE){v->show_about=!v->history_virtual;v->history_virtual=false;}return 0;}
 if(v->show_rom){if(e->right)rom_outcome(v,plz_rom_screen_command(v->rom_screen,PLZ_ROM_SCREEN_B));else if(e->wheel)rom_outcome(v,plz_rom_screen_command(v->rom_screen,e->wheel>0?PLZ_ROM_SCREEN_UP:PLZ_ROM_SCREEN_DOWN));else if(mapped&&e->left)rom_outcome(v,plz_rom_screen_touch(v->rom_screen,x,y));return 0;}
 if(v->store.active){if(e->right)return HidNpadButton_B;if(e->wheel)return e->wheel>0?HidNpadButton_Up:HidNpadButton_Down;if(mapped&&e->left)plz_store_view_touch(&v->store,x,y);store_return(v);return 0;}
 if(v->direct_drag.stage==PLZ_DRAG_CONFIRM){if(e->right)return HidNpadButton_B;if(mapped&&e->left&&y>=440&&y<512){if(x>=170&&x<470)return HidNpadButton_A;if(x>=490&&x<790&&v->direct_drag.can_folder_drop)return HidNpadButton_X;if(x>=810&&x<1110)return HidNpadButton_B;}return 0;}
 if(v->show_stream){
  plz_stream_worker_poll(v->stream_worker,&v->stream_snapshot);
  if(e->right)return HidNpadButton_B;
  if(e->wheel)return e->wheel>0?HidNpadButton_Up:HidNpadButton_Down;
  if(mapped&&e->left)stream_action(v,plz_stream_view_touch(&v->stream_view,&v->stream_snapshot,x,y));
  return 0;
 }
 if(v->show_player){
  PlzLocalDeviceSnapshot snap;player_snapshot(v,&snap);
  if(e->right)player_action(v,plz_local_view_command(&v->player_view,&snap,0,0,0,false,true),v->config_writable);
  else if(e->wheel)player_action(v,plz_local_view_command(&v->player_view,&snap,0,e->wheel>0?-1:1,0,false,false),v->config_writable);
  else if(mapped&&e->left)player_action(v,plz_local_view_touch(&v->player_view,&snap,x,y),v->config_writable);
  return 0;
 }
 if(v->steam_library.active){if(e->right)return HidNpadButton_B;if(e->wheel)return e->wheel>0?HidNpadButton_Up:HidNpadButton_Down;if(mapped&&e->left)plz_steam_view_touch(&v->steam_library,x,y);return 0;}
 if(v->runtime_view.stage!=PLZ_RTV_CLOSED){if(e->right)return HidNpadButton_B;if(e->wheel)return e->wheel>0?HidNpadButton_Up:HidNpadButton_Down;if(mapped&&e->left)plz_runtime_view_touch(&v->runtime_view,v->runtime_worker,x,y);if(v->runtime_view.stage==PLZ_RTV_CLOSED){v->show_advanced=!v->runtime_virtual&&!v->runtime_home_origin;v->runtime_virtual=false;v->runtime_home_origin=false;}return 0;}
 if(v->toolbar_editor.stage!=PLZ_TOOLBAR_CLOSED){if(e->right)return HidNpadButton_B;if(e->wheel)return e->wheel>0?HidNpadButton_Up:HidNpadButton_Down;if(mapped&&e->left)toolbar_edit(v,s,0,true,x,y);return 0;}
 if(v->brerun_link_view.stage!=PLZ_BR_VIEW_CLOSED){if(e->right)brerun_link_action(v,s,plz_brerun_link_view_cancel(&v->brerun_link_view));else if(e->wheel)plz_brerun_link_view_move(&v->brerun_link_view,s,e->wheel>0?-1:1,false);else if(mapped&&e->left)brerun_link_action(v,s,plz_brerun_link_view_touch(&v->brerun_link_view,s,v->brerun_links,x,y));return 0;}
 if(v->search.active){if(e->right)return HidNpadButton_B;if(e->wheel)return e->wheel>0?HidNpadButton_L:HidNpadButton_R;if(mapped&&e->left){
  switch(plz_search_panel_pointer_action(&v->search,&v->library_view,x,y)){case PLZ_SEARCH_POINTER_OPEN:return HidNpadButton_A;case PLZ_SEARCH_POINTER_BACK:return HidNpadButton_B;case PLZ_SEARCH_POINTER_PREV:return HidNpadButton_L;case PLZ_SEARCH_POINTER_NEXT:return HidNpadButton_R;default:break;}
  (void)plz_search_panel_touch(&v->search,&v->library_view,plz_session_library(s),x,y);}return 0;}
 if(v->show_controller_status){if(e->right)return HidNpadButton_B;if(e->wheel)return e->wheel>0?HidNpadButton_L:HidNpadButton_R;if(mapped&&e->left){PlzControllerViewAction a=plz_controller_view_touch(&v->controller_view,x,y);if(a==PLZ_CTRL_VIEW_BACK||a==PLZ_CTRL_VIEW_TEST_EXIT)return HidNpadButton_B;if(a==PLZ_CTRL_VIEW_TEST)return HidNpadButton_A;if(a==PLZ_CTRL_VIEW_REFRESH)return HidNpadButton_X;}return 0;}
 if(v->show_discovery){if(e->right)return HidNpadButton_B;if(e->wheel)return e->wheel>0?HidNpadButton_L:HidNpadButton_R;if(mapped&&e->left&&y>=642){if(x<260)return HidNpadButton_L;if(x<520)return HidNpadButton_R;if(x<965)return HidNpadButton_X;return HidNpadButton_B;}return 0;}
 if(v->show_diagnostics){if(e->right)return HidNpadButton_B;if(mapped&&e->left)diagnostics_action(v,s,plz_diagnostics_view_touch(&v->diagnostics_view,x,y),v->config_writable);return 0;}
 if(v->show_card_dialog){if(e->right)return HidNpadButton_B;if(mapped&&e->left&&y>=470)return x<640?HidNpadButton_A:HidNpadButton_B;return 0;}
 if(v->browser){
  if(v->fileops&&plz_fileops_panel_stage(v->fileops)!=PLZ_FOP_CLOSED){
   if(e->right)plz_fileops_panel_command(v->fileops,PLZ_FOP_BACK);
   else if(e->wheel)plz_fileops_panel_command(v->fileops,e->wheel>0?PLZ_FOP_UP:PLZ_FOP_DOWN);
   else if(mapped&&e->left)plz_fileops_panel_touch(v->fileops,x,y);
   if(plz_fileops_panel_stage(v->fileops)==PLZ_FOP_CLOSED)(void)plz_file_browser_refresh(v->browser);
   return 0;
  }
  if(mapped&&e->left&&y>=660&&!v->recovery&&!v->browser_virtual){if(x>=760&&x<1000)return HidNpadButton_Y;if(x>=1000)return HidNpadButton_Plus;}
  if(e->right)return HidNpadButton_B;
  if(!mapped||!e->left)return 0;
  PlzBrowserTouch a=plz_file_browser_touch_mode(v->browser,x,y,v->browser_virtual);switch(a){case PLZ_BROWSER_TOUCH_ACCEPT:return HidNpadButton_A;case PLZ_BROWSER_TOUCH_BACK:return HidNpadButton_B;case PLZ_BROWSER_TOUCH_REFRESH:return HidNpadButton_X;case PLZ_BROWSER_TOUCH_PREV:return HidNpadButton_L;case PLZ_BROWSER_TOUCH_NEXT:return HidNpadButton_R;default:return 0;}}
 if(v->multi_pick){if(e->right)return HidNpadButton_B;if(mapped&&e->left){size_t start=v->multi_target/8*8;for(size_t j=start;j<plz_folder_count(plz_session_library(s))+1&&j<start+8;j++)if(in_rect(x,y,65,98+61*(int)(j-start),1150,55)){v->multi_target=j;return HidNpadButton_A;}}return 0;}
 if(v->show_profile_editor){
  if(e->right)return HidNpadButton_B;
  if(e->wheel)return e->wheel>0?HidNpadButton_Up:HidNpadButton_Down;
  if(mapped&&e->left)switch(plz_overlay_editor_touch(x,y,&v->profile_selected)){case PLZ_OVERLAY_TOUCH_LEFT:return HidNpadButton_Left;case PLZ_OVERLAY_TOUCH_RIGHT:return HidNpadButton_Right;case PLZ_OVERLAY_TOUCH_SAVE:return HidNpadButton_A;case PLZ_OVERLAY_TOUCH_CANCEL:return HidNpadButton_B;case PLZ_OVERLAY_TOUCH_DEFAULTS:return HidNpadButton_X;default:break;}
  return 0;
 }
#ifdef PLZ_FTP_NATIVE
 if(v->show_transfer){if(e->right)return HidNpadButton_B;if(mapped&&e->left){PlzTransferViewAction t=plz_transfer_view_touch(x,y);return t==PLZ_TRANSFER_VIEW_ACT?HidNpadButton_A:t==PLZ_TRANSFER_VIEW_REVEAL?HidNpadButton_X:t==PLZ_TRANSFER_VIEW_BACK?HidNpadButton_B:0;}return 0;}
#endif
 int category=settings_category(v);
 if(category>=0){
  plz_pointer_reset(&v->pointer_click);if(e->right)return HidNpadButton_B;
  if(e->wheel)return e->wheel>0?HidNpadButton_Up:HidNpadButton_Down;
  if(!mapped||!e->left)return 0;
  PlzSettingsPanel panel;settings_panel_prepare(v,&panel,category);PlzSettingsHit hit=plz_settings_split_hit(&panel,x,y);
  if(v->plugin_confirm)return hit.kind==PLZ_SETTINGS_HIT_A?HidNpadButton_A:hit.kind==PLZ_SETTINGS_HIT_B?HidNpadButton_B:0;
  switch(hit.kind){
  case PLZ_SETTINGS_HIT_CATEGORY:v->settings_selected=(unsigned)hit.index;return panel.active?HidNpadButton_B:0;
  case PLZ_SETTINGS_HIT_ROW:if(!panel.active){settings_enter_category(v,(unsigned)category);settings_set_row(v,(unsigned)category,hit.index);return 0;}settings_set_row(v,(unsigned)category,hit.index);return panel.row[hit.index].adjustable?0:HidNpadButton_A;
  case PLZ_SETTINGS_HIT_DECREASE:settings_set_row(v,(unsigned)category,hit.index);return HidNpadButton_Left;
  case PLZ_SETTINGS_HIT_INCREASE:settings_set_row(v,(unsigned)category,hit.index);return HidNpadButton_Right;
  case PLZ_SETTINGS_HIT_A:return HidNpadButton_A;
  case PLZ_SETTINGS_HIT_X:return HidNpadButton_X;
  case PLZ_SETTINGS_HIT_Y:return HidNpadButton_Y;
  case PLZ_SETTINGS_HIT_B:return HidNpadButton_B;
  default:return 0;
  }
 }
 bool modal=v->show_transfer||v->tutorial.active||v->show_access||v->show_advanced||v->show_theme_assets||v->show_about||v->restore_confirm||v->category_reset_confirm||v->show_controls||v->show_themes||v->show_library_picker||v->show_settings||v->show_audio||v->show_layout||v->show_updates||v->show_system||v->show_editor||v->organization.stage!=PLZ_ORG_CLOSED;
 if(modal){
  plz_pointer_reset(&v->pointer_click);if(e->right)return HidNpadButton_B;
  if(v->show_audio||v->show_layout||v->show_editor){if(e->wheel)return e->wheel>0?HidNpadButton_Right:HidNpadButton_Left;}
  else if(e->wheel)return e->wheel>0?HidNpadButton_Up:HidNpadButton_Down;
  if(!mapped||!e->left)return 0;
  if(v->tutorial.active){if(y>=610)return x<640?HidNpadButton_A:HidNpadButton_B;}
  else if(v->show_access){size_t first=v->access_selected/7*7;for(size_t i=first;i<first+7&&i<plz_accessibility_field_count();i++)if(in_rect(x,y,64,86+66*(int)(i-first),1152,60)){v->access_selected=i;return x>936?HidNpadButton_Right:0;}if(y>=637)return x<640?HidNpadButton_A:HidNpadButton_B;}
  else if(v->show_controls){for(size_t i=0;i<PLZ_CONTROL_ACTION_COUNT;i++)if(in_rect(x,y,64,82+58*(int)i,1152,54)){v->controls_selected=i;return x>930?HidNpadButton_Right:0;}if(y>=638)return x<640?HidNpadButton_A:HidNpadButton_B;}
  else if(v->category_reset_confirm){if(in_rect(x,y,65,437,555,85))return HidNpadButton_A;if(in_rect(x,y,660,437,555,85))return HidNpadButton_B;}
  else if(v->show_settings){for(unsigned i=0;i<10;i++)if(in_rect(x,y,65,92+52*(int)i,1150,47)){v->settings_selected=i;return HidNpadButton_A;}if(in_rect(x,y,680,635,350,40)&&plz_settings_can_reset(v->settings_selected))return HidNpadButton_X;if(in_rect(x,y,1050,635,165,40))return HidNpadButton_B;}
  else if(v->theme_virtual&&v->show_theme_assets&&!v->theme_assets_from_settings){
   if(v->wallpaper_open){
    if(in_rect(x,y,1015,635,200,40))return HidNpadButton_B;
    if(in_rect(x,y,65,635,260,40))return HidNpadButton_A;
    if(in_rect(x,y,345,635,300,40))return HidNpadButton_X;
    for(unsigned i=0;i<=PLZ_WALLPAPER_SLOTS;i++)if(in_rect(x,y,65,100+52*(int)i,650,47)){wallpaper_preview_request(v,i);return 0;}
    return 0;
   }
   if(in_rect(x,y,665,635,320,40))return HidNpadButton_Y;
   if(in_rect(x,y,850,28,165,44)||in_rect(x,y,1015,635,200,40))return HidNpadButton_B;
   if(in_rect(x,y,65,635,260,40))return HidNpadButton_A;
   if(in_rect(x,y,345,635,300,40))return HidNpadButton_X;
   for(unsigned i=0;i<6;i++)if(in_rect(x,y,65,100+52*(int)i,650,47)){v->theme_asset_selected=i;return 0;}
  }
  else if(v->theme_virtual&&v->show_themes){
   if(in_rect(x,y,1025,28,190,44))return HidNpadButton_R;
   if(in_rect(x,y,65,635,220,40))return HidNpadButton_A;
   if(in_rect(x,y,300,635,250,40))return HidNpadButton_X;
   if(in_rect(x,y,565,635,250,40))return HidNpadButton_Y;
   if(in_rect(x,y,1015,635,200,40))return HidNpadButton_B;
   for(unsigned i=0;i<8;i++)if(in_rect(x,y,65,92+61*(int)i,530,55)){v->theme_selected=i;return 0;}
  }
  else if(v->show_advanced||v->show_theme_assets){unsigned n=v->show_theme_assets?4:PLZ_ADVANCED_ROWS;for(unsigned i=0;i<n;i++)if(in_rect(x,y,65,100+(v->show_theme_assets?64:(PLZ_ADVANCED_ROWS==11u?44:49))*(int)i,v->show_theme_assets?650:1150,v->show_theme_assets?58:(PLZ_ADVANCED_ROWS==11u?40:45))){if(v->show_theme_assets)v->theme_asset_selected=i;else v->advanced_selected=i;return HidNpadButton_A;}}
  else if(v->show_library_picker||v->show_themes){unsigned n=v->show_themes?8:(unsigned)PICKER_COUNT;for(unsigned i=0;i<n;i++)if(in_rect(x,y,65,92+(v->show_themes?61:49)*(int)i,v->show_themes?530:1150,v->show_themes?55:45)){if(v->show_themes)v->theme_selected=i;else v->picker_selected=i;return HidNpadButton_A;}}
  else if(v->show_updates){if(v->local_update.stage!=PLZ_LUV_CLOSED){if(y>=632&&y<680)return x<640?HidNpadButton_A:HidNpadButton_B;return 0;}if(y>=635&&y<675)return x<430?HidNpadButton_X:x<865?HidNpadButton_A:HidNpadButton_B;for(unsigned i=0;i<PLZ_UPDATE_COUNT;i++)if(in_rect(x,y,65,112+124*(int)i,1150,112)){v->updates.selected=i;return 0;}}
  else if(v->show_system&&y>=635){return x<430?HidNpadButton_X:x<865?HidNpadButton_Y:HidNpadButton_B;}
  else if(v->show_audio){for(unsigned i=0;i<4;i++)if(in_rect(x,y,65,105+97*(int)i,1150,88)){v->audio_selected=i;return (i==0||i==3)?HidNpadButton_A:0;}}
  else if(v->show_layout){size_t first=v->layout_selected/8*8;for(size_t i=first;i<plz_layout_field_count()&&i<first+8;i++)if(in_rect(x,y,65,90+61*(int)(i-first),1150,55)){v->layout_selected=i;return 0;}}
  else if(v->show_editor){
   switch(plz_color_editor_pointer(&v->editing,&v->editor,x,y)){case PLZ_COLOR_POINTER_SAVE:return HidNpadButton_A;case PLZ_COLOR_POINTER_RESET:return HidNpadButton_X;case PLZ_COLOR_POINTER_CANCEL:return HidNpadButton_B;default:return 0;}
  }else if(v->organization.stage!=PLZ_ORG_CLOSED){
   PlzOrganization*o=&v->organization;
   if(o->stage==PLZ_ORG_INFO){const PlzEntry*e=plz_entry_find(plz_session_library(s),o->identity);if(e&&e->kind!=PLZ_ROM_SHORTCUT&&!v->recovery&&v->icon_worker&&plz_org_artwork_reload_touch(x,y))return HidNpadButton_X;}
   switch(plz_org_pointer(o,plz_session_library(s),x,y)){case PLZ_ORG_PTR_ACCEPT:return HidNpadButton_A;case PLZ_ORG_PTR_BACK:return HidNpadButton_B;case PLZ_ORG_PTR_BACKSPACE:return HidNpadButton_X;case PLZ_ORG_PTR_SAVE:return HidNpadButton_Plus;default:return 0;}
  }
  return 0;
 }
 PlzMenuLayout l;if(!pointer_menu_layout(v,&l))return 0;
 l.pointer_options_visible=main_screen(v)&&!v->recovery&&!v->multi_active&&v->direct_drag.stage==PLZ_DRAG_IDLE;
 if(e->left&&mapped&&plz_menu_options_touch(&l,x,y)){
  plz_pointer_reset(&v->pointer_click);v->dock_focus=false;
  if(v->pointer_options){v->pointer_options=false;return 0;}
  if(!v->count){open_org(v,plz_session_library(s));return 0;}
  v->pointer_options=true;return 0;
 }
 if(!v->multi_active&&e->left&&mapped&&quick_action(v,s,x,y)){v->pointer_options=false;return 0;}
 int dir=0;if(e->left&&plz_menu_page_touch(&l,e->x,e->y,frame_width,frame_height,&dir))return dir<0?HidNpadButton_L:HidNpadButton_R;
 PlzPointerAction a=plz_pointer_action(&v->pointer_click,&l,e,frame_width,frame_height,band,armTicksToNs(armGetSystemTick())/UINT64_C(1000000));
 if(a.page)return a.page<0?HidNpadButton_L:HidNpadButton_R;
 if(a.hit&&a.index<v->count){v->dock_focus=false;
  if(v->selected!=a.index){v->previous_selected=v->selected;v->selection_tick=armTicksToNs(armGetSystemTick());if(v->accessibility.navigation_sfx)plz_audio_device_event(v->audio,v->appearance.style,PLZ_AUDIO_SELECT);}
  display_choose(v,a.index);
  if(v->pointer_options&&(e->left||a.context)){v->pointer_options=false;plz_pointer_reset(&v->pointer_click);return HidNpadButton_Y;}
  if(a.context)return HidNpadButton_Y;
  if(v->multi_active&&e->left)return HidNpadButton_A;
  if(a.activate)return HidNpadButton_A;
 }
 return 0;
}
static bool direct_input(View*v,PlzSession*s,u64 raw,u64 held,u64*keys){
 if(v->direct_drag.stage==PLZ_DRAG_CONFIRM)return false;
 if(!main_screen(v)||v->pointer_options||v->recovery||v->multi_active||v->dock_focus||!plz_direct_drag_scope(&v->library_view,plz_session_library(s))){if(v->direct_drag.stage!=PLZ_DRAG_IDLE){plz_direct_drag_cancel(&v->direct_drag);v->direct_extended=false;entries(v,s);direct_restore_folder_selection(v);}return false;}
 PlzDirectDrag*d=&v->direct_drag;bool was_idle=d->stage==PLZ_DRAG_IDLE;PlzDirectDragInput in={.slot=SIZE_MAX,.time_ms=armTicksToNs(armGetSystemTick())/1000000};
 PlzControlAction action=plz_controls_action(&v->controls,plz_controls_normalize(raw,native_buttons));
 PlzControlAction holding=plz_controls_action(&v->controls,plz_controls_normalize(held,native_buttons));
 PlzPointerDragEvent pd=plz_pointer_device_drag(&v->pointer);
 if(d->source==PLZ_DRAG_CONTROLLER||(d->stage==PLZ_DRAG_IDLE&&action==PLZ_CONTROL_OPEN&&holding==PLZ_CONTROL_OPEN)){
  in.source=PLZ_DRAG_CONTROLLER;in.pressed=action==PLZ_CONTROL_OPEN;in.down=holding==PLZ_CONTROL_OPEN||(d->source==PLZ_DRAG_CONTROLLER&&!!(held&native_buttons[v->controls.button[PLZ_CONTROL_OPEN]]));in.released=!in.down&&d->stage!=PLZ_DRAG_IDLE;in.slot=v->selected;
  if(action==PLZ_CONTROL_BACK)in.cancelled=true;
  if(d->stage==PLZ_DRAG_HELD&&d->scope_folder){
   in.slot=d->to==PLZ_DRAG_HOME_ZONE?PLZ_DRAG_HOME_ZONE:d->from;
   if(action==PLZ_CONTROL_OPTIONS&&in.down)in.slot=PLZ_DRAG_HOME_ZONE;
   if(raw&(HidNpadButton_AnyUp|HidNpadButton_AnyDown|HidNpadButton_AnyLeft|HidNpadButton_AnyRight))in.slot=d->from;
  }else if(d->stage==PLZ_DRAG_HELD&&in.down){int dx=!!(raw&HidNpadButton_AnyRight)-!!(raw&HidNpadButton_AnyLeft),dy=!!(raw&HidNpadButton_AnyDown)-!!(raw&HidNpadButton_AnyUp);if(dx||dy)in.slot=plz_menu_move_config(v->appearance.style,v->count,v->selected,dx,dy,0,&v->layout);if(action==PLZ_CONTROL_PREVIOUS||action==PLZ_CONTROL_NEXT){in.edge=action==PLZ_CONTROL_PREVIOUS?-1:1;in.page_pressed=true;}}
 }else if(d->stage!=PLZ_DRAG_IDLE||pd.pressed){
  in.source=pd.source==PLZ_POINTER_TOUCH?PLZ_DRAG_TOUCH:pd.source==PLZ_POINTER_USB?PLZ_DRAG_USB:pd.source==PLZ_POINTER_JOYCON?PLZ_DRAG_JOYCON:PLZ_DRAG_NO_SOURCE;
  in.pressed=pd.pressed;in.down=pd.down;in.released=pd.released;in.cancelled=pd.cancelled||action==PLZ_CONTROL_BACK||v->pointer_event.right;
  PlzMenuLayout menu;if(plz_pointer_map(pd.x,pd.y,frame_width,frame_height,&in.x,&in.y)&&pointer_menu_layout(v,&menu)){
   in.position_known=true;
   (void)plz_menu_touch(&menu,pd.x,pd.y,frame_width,frame_height,&in.slot);
   if(plz_direct_drag_home_hit(d,in.x,in.y))in.slot=PLZ_DRAG_HOME_ZONE;
   in.edge=d->scope_folder?0:in.x<35?-1:in.x>1245?1:0;
  }
 }else return false;
 PlzDirectDragAction a=plz_direct_drag_step(d,v->appearance.style,&v->library_view,plz_session_library(s),v->display_rows,v->count,&in);
 switch(a.kind){
 case PLZ_DRAG_IGNORE:return false;
 case PLZ_DRAG_TAP:v->direct_prior_valid=false;if(in.source==PLZ_DRAG_CONTROLLER){*keys=HidNpadButton_A;return true;}else if(in.source==PLZ_DRAG_TOUCH){/* One verified tap opens the exact pressed tile. */if(v->contact.valid){display_choose(v,a.slot);*keys=HidNpadButton_A;}else *keys=0;return true;}else{PlzPointerEvent ev=v->pointer_event;ev.left=true;ev.x=pd.x;ev.y=pd.y;ev.source=pd.source;*keys=handle_pointer(v,s,&ev);return true;}
 case PLZ_DRAG_SWIPE:v->direct_prior_valid=false;*keys=handle_pointer(v,s,&v->pointer_event);return true;
 case PLZ_DRAG_PICKUP:if(!d->scope_folder){v->direct_extended=true;entries_current(v,s);}display_choose(v,a.slot);break;
 case PLZ_DRAG_SELECT:
  if(was_idle&&d->scope_folder){
   v->direct_prior_valid=true;v->direct_prior_folder=d->scope_folder;v->direct_prior_slot=v->selected;v->direct_prior_path[0]=0;
   if(v->selected<v->count&&v->entry[v->selected])snprintf(v->direct_prior_path,sizeof v->direct_prior_path,"%s",v->entry[v->selected]->path);
  }
  display_choose(v,a.slot);break;
 case PLZ_DRAG_PAGE:display_choose(v,plz_menu_move_config(v->appearance.style,v->count,v->selected,0,0,a.page,&v->layout));break;
 case PLZ_DRAG_DROP:if(a.slot!=PLZ_DRAG_HOME_ZONE)display_choose(v,a.slot);break;
 case PLZ_DRAG_CANCEL:if(v->direct_extended){v->direct_extended=false;entries_current(v,s);}direct_restore_folder_selection(v);break;
 default:break;
 }
 *keys=0;return true;
}
static void icon_page(View*v,PlzSession*s,const PlzMenuLayout*l){
 IconWorker*w=v->icon_worker;PlzIconJob job;
 if(!v->icons)return;
 plz_icon_cache_clock(v->icons,armTicksToNs(armGetSystemTick())/1000000);
 if(!w){(void)plz_icon_cache_request(v->icons,l,v->entry,v->visual,v->count,true,NULL);return;}
 mutexLock(&w->lock);
 if(w->ready){
  /* busy remains set: worker cannot receive a replacement job until the
     render-only decoded result and texture invalidation are published. */
  mutexUnlock(&w->lock);plz_icon_cache_publish_result(v->icons,&w->finished,&w->decoded,w->retryable);mutexLock(&w->lock);w->ready=false;w->busy=false;
 }
 if(w->busy&&!w->pending&&!w->ready)plz_icon_cache_mark_loading(v->icons,&w->job);
 bool idle=!w->busy;mutexUnlock(&w->lock);
 bool request=plz_icon_cache_request(v->icons,l,v->entry,v->visual,v->count,true,idle?&job:NULL);
 if(idle&&!request&&plz_library_folder_style(plz_session_library(s))!=0){PlzLibrary*lib=plz_session_library(s);for(unsigned i=0;i<l->visible&&!request;i++){const PlzFolder*f=display_folder(v,lib,l->start+i);if(!f)continue;const PlzFolderSummary*sm=visible_folder_summary(v,lib,l->start+i,f);for(size_t j=0;j<sm->preview_count&&!request;j++)request=plz_icon_cache_request_entry(v->icons,plz_entry_at(lib,sm->preview[j]),true,&job);}}
 if(idle&&!request)request=plz_icon_cache_request_preload(v->icons,l,v->entry,v->visual,v->count,true,&job);
 if(request){
  bool allow=job.entry.kind!=PLZ_INSTALLED_TITLE||plz_installed_fresh(&v->installed,job.entry.path);
  mutexLock(&w->lock);w->job=job;w->allow_source=allow;w->busy=w->pending=true;plz_worker_signal_notify(&w->wake);mutexUnlock(&w->lock);
 }
}
static void discovery_paint(View*v,PlzSession*s,const PlzPaint*p,const PlzCustomColors*pal){
 PlzStyle st=v->appearance.style;uint32_t bg=plz_theme_color(st,pal,PLZ_BG),fg=plz_theme_color(st,pal,PLZ_TEXT),surface=plz_theme_color(st,pal,PLZ_SURFACE);
 p->rect(p->ctx,(PlzRect){0,0,1280,720},0,bg);label(p,50,18,1160,52,32,fg,"Discovery audit");
 PlzScanDiagnosticSummary d=plz_session_scan_diagnostics(s);PlzScanStats x=plz_session_scan_stats(s);char line[180];
 snprintf(line,sizeof line,"%" PRIu64 " visited  |  %" PRIu64 " candidates  |  %" PRIu64 " audit events",x.visited,x.candidates,d.total);label(p,50,72,1180,34,21,fg,line);
 snprintf(line,sizeof line,"Accepted %" PRIu64 "  |  Missing metadata %" PRIu64 "  |  Hidden %" PRIu64 "  |  Protected %" PRIu64,d.reasons[PLZ_SCAN_REASON_ACCEPTED],d.reasons[PLZ_SCAN_REASON_NO_METADATA],d.reasons[PLZ_SCAN_REASON_HIDDEN],d.reasons[PLZ_SCAN_REASON_PROTECTED]);label(p,50,110,1180,30,18,fg,line);
 size_t pages=(d.recent+7)/8;if(!pages)pages=1;if(v->discovery_page>=pages)v->discovery_page=pages-1;
 for(size_t i=0;i<8;i++){PlzScanDiagnostic r;if(!plz_session_scan_diagnostic_at(s,v->discovery_page*8+i,v->discovery_show_names,&r))break;int y=151+(int)i*58;
  p->rect(p->ctx,(PlzRect){50,y,1180,52},10,surface);if(v->discovery_show_names)snprintf(line,sizeof line,"%s",r.name);else snprintf(line,sizeof line,"Candidate %016" PRIx64,r.id);
  label(p,66,y+2,560,47,19,fg,line);label(p,635,y+2,575,47,18,fg,plz_scan_reason_name(r.reason));
 }
 snprintf(line,sizeof line,"Page %zu of %zu | newest %zu records, local session only",v->discovery_page+1,pages,d.recent);label(p,50,620,1180,28,18,fg,line);
 const char*names[]={ "L Previous","R Next",v->discovery_show_names?"X Hide filenames":"X Show local filenames","B Back"};const int starts[]={50,270,530,975}, widths[]={200,230,425,255};for(unsigned i=0;i<4;i++){p->rect(p->ctx,(PlzRect){starts[i],652,widths[i],46},8,surface);label(p,starts[i]+10,652,widths[i]-20,46,19,fg,names[i]);}
}
static void hot_reload_paint(View*v,const PlzPaint*p){
 uint32_t bg=plz_theme_color(v->appearance.style,&v->appearance.palettes[v->appearance.style],PLZ_BG);
 uint32_t surface=plz_theme_color(v->appearance.style,&v->appearance.palettes[v->appearance.style],PLZ_SURFACE);
 uint32_t text=plz_theme_color(v->appearance.style,&v->appearance.palettes[v->appearance.style],PLZ_TEXT);
 uint32_t accent=plz_theme_color(v->appearance.style,&v->appearance.palettes[v->appearance.style],PLZ_ACCENT);
 p->rect(p->ctx,(PlzRect){0,0,1280,720},0,bg);p->rect(p->ctx,(PlzRect){100,135,1080,450},24,surface);
 label(p,140,165,1000,64,34,text,"kaiHEN Hot Reload");
 if(v->reload_confirm){
  label(p,140,260,1000,45,24,text,"Reload running kaiHEN from its existing files?");
  label(p,140,316,1000,40,19,text,"Plugins restart and Plaza closes to HOME. No console reboot on success.");
  label(p,140,365,1000,40,19,text,"Close any active game first. No files are installed or replaced.");
  label(p,140,490,1000,40,24,accent,"A Confirm real reload      B Cancel");
  return;
 }
 PlzHotReloadStatus h=plz_hot_reload_poll(v->hot_reload);char details[160];
 const char*message=h.state==PLZ_HOT_RUNNING?(h.new_hen?"Starting new kaiHEN...":"Reloading kaiHEN..."):h.state==PLZ_HOT_COMPLETE?"Reload complete":h.state==PLZ_HOT_UNAVAILABLE?"Hot Reload unavailable on this HEN":h.state==PLZ_HOT_RESTART_REQUIRED?"Reload not confirmed; console restart may be required":"Reload failed before handover";
 label(p,140,260,1000,48,25,text,message);
 snprintf(details,sizeof details,"Stage %u | result 0x%08x | plugins %u started, %u failed",h.stage,h.result,h.plugins_started,h.plugins_failed);
 label(p,140,325,1000,36,19,text,details);
 if(h.state==PLZ_HOT_RUNNING){
  unsigned progress=h.new_hen?80u:(h.stage>9?72u:5u+h.stage*7u);
  p->rect(p->ctx,(PlzRect){140,405,1000,24},10,bg);p->rect(p->ctx,(PlzRect){140,405,(int)(10*progress),24},10,accent);
  label(p,140,475,1000,38,19,text,"Please wait; do not close Plaza during the transition.");
 }else label(p,140,475,1000,38,22,accent,plz_hot_reload_must_exit(h)?"A / B / + Return to HOME":"A / B / + Back to Plaza");
}
/* Only already-resolved active assets are shown. Browsing another style must
 * never reload the currently applied wallpaper or music behind the user's back. */
static const char*theme_music_text(PlzAudioDeviceStatus a,PlzAudioPreferences pref){
 if(!pref.enabled)return "Music: off";
 if(!pref.music)return "Music: muted (0%)";
 if(a.state==PLZ_DEVICE_UNAVAILABLE)return "Music output unavailable";
 if(a.state==PLZ_DEVICE_ERROR)return "Music output error";
 if(a.state==PLZ_DEVICE_STARTING)return "Music output starting";
 switch(a.music.state){
 case PLZ_MUSIC_LOADED:return "Last music lookup: local file";
 case PLZ_MUSIC_ORIGINAL:return "Last music lookup: original";
 case PLZ_MUSIC_MISSING:return "Last music lookup: missing";
 case PLZ_MUSIC_BAD_FILE:return "Last music lookup: invalid";
 case PLZ_MUSIC_NO_OPUS_DECODER:return "Last music lookup: no decoder";
 case PLZ_MUSIC_IO_ERROR:return "Last music lookup: read error";
 case PLZ_MUSIC_OFF:return "Last music lookup: off";
 default:return "Music: not checked";
 }
}
static const char*theme_geometry_text(const View*v,bool custom){
 if(!custom)return plz_layout_is_original_grid(&v->layout)?"Geometry: Original Grid":"Geometry: stock";
 if(!plz_layout_valid(&v->layout))return "Geometry: invalid";
 if(!v->theme_geometry_checked)return "Geometry: valid; file unchecked";
 switch(v->theme_geometry_result){
 case PLZ_LAYOUT_OK:return "Geometry: valid on last Apply";
 case PLZ_LAYOUT_MISSING:return "Geometry: local fallback (missing)";
 case PLZ_LAYOUT_INVALID:return "Geometry: local fallback (invalid)";
 default:return "Geometry: local fallback (read error)";
 }
}
static void theme_asset_preview(const View*v,const PlzPaint*p,const PlzCustomColors*pal,PlzRect r,bool active,bool custom){
 PlzStyle st=v->appearance.style;uint32_t text=plz_theme_color(st,pal,PLZ_TEXT),bg=plz_theme_color(st,pal,PLZ_BG);
 PlzBackgroundWorkerStatus b=plz_background_worker_status(v->background_worker);
 const char*wall="Wallpaper: not checked";
 if(active)switch(b.state){
 case PLZ_BG_WORKER_LOADING:wall="Wallpaper: loading";break;
 case PLZ_BG_WORKER_MISSING:wall="Wallpaper: missing (palette)";break;
 case PLZ_BG_WORKER_INVALID:wall="Wallpaper: invalid (palette)";break;
 case PLZ_BG_WORKER_READY:switch(b.source){
 case PLZ_BG_SOURCE_EXPLICIT:wall="Wallpaper: ready (inbox)";break;
 case PLZ_BG_SOURCE_CUSTOM:wall="Wallpaper: ready (Custom)";break;
 case PLZ_BG_SOURCE_STYLE:wall="Wallpaper: ready (style)";break;
 case PLZ_BG_SOURCE_GLOBAL:wall="Wallpaper: ready (global)";break;
 case PLZ_BG_SOURCE_LEGACY:wall="Wallpaper: ready (legacy)";break;
 default:wall="Wallpaper: ready";break;}break;
 default:break;
 }
 label(p,r.x,r.y,r.w,30,15,text,active?"Active theme assets":"Apply style to check assets");
 PlzRect box={r.x,r.y+35,r.w,120};p->rect(p->ctx,box,8,bg);
 const PlzBackground*i=&v->background;
 if(active&&b.state==PLZ_BG_WORKER_READY&&i->rgba&&i->w&&i->h&&p->image){
  int w=box.w,h=box.h;if((uint64_t)w*i->h>(uint64_t)h*i->w)w=(int)((uint64_t)h*i->w/i->h);else h=(int)((uint64_t)w*i->h/i->w);
  if(w>0&&h>0)p->image(p->ctx,(PlzRect){box.x+(box.w-w)/2,box.y+(box.h-h)/2,w,h},0,i->rgba,i->w,i->h);
 }else label(p,box.x,box.y,box.w,box.h,14,text,active&&b.state==PLZ_BG_WORKER_READY?"Preview pending":"Palette / no image preview");
 label(p,r.x,r.y+160,r.w,26,13,text,wall);
 label(p,r.x,r.y+188,r.w,25,12,text,active&&b.rejected_candidate?"Unreadable image skipped":active?"Local assets; no network":"Inactive style not checked");
 PlzAudioDeviceStatus audio=plz_audio_device_status(v->audio);
 label(p,r.x,r.y+215,r.w,26,13,text,active?theme_music_text(audio,v->audio_pref):"Music: apply to check");
 label(p,r.x,r.y+243,r.w,24,12,text,active?(audio.music_active?"Audio stream reported active":"No active theme stream reported"):"Music unchanged until Apply");
 label(p,r.x,r.y+269,r.w,26,12,text,active?theme_geometry_text(v,custom):custom?"Custom file checked on Apply":"Geometry: stock preview");
 for(unsigned k=0;k<5;k++){int x=r.x+(int)k*r.w/5,w=r.w/5-4;p->rect(p->ctx,(PlzRect){x,r.y+301,w,24},4,text);p->rect(p->ctx,(PlzRect){x+1,r.y+302,w-2,22},3,plz_theme_color(st,pal,(PlzColorSlot)k));}
}
static void settings_shell_paint(View*v,const PlzPaint*p,const PlzCustomColors*pal,int category){
 PlzSettingsPanel panel;settings_panel_prepare(v,&panel,category);plz_settings_split_paint(&panel,p,v->appearance.style,pal);
 if(category==0){unsigned selected=(unsigned)panel.selected;PlzStyle st=v->appearance.style,candidate=selected<2?PLZ_SWITCH_2:selected==7?st:(PlzStyle)(selected-2);PlzLayoutSpec spec=v->layout;
  if(selected==1)plz_layout_original_grid(&spec);else if(selected==7){if(!spec.enabled)plz_layout_defaults(&spec);spec.enabled=true;}else spec.enabled=false;
  PlzCustomColors colors;plz_accessibility_effective_palette(candidate,&v->appearance.palettes[candidate],&v->accessibility,&colors);
  uint32_t text=plz_theme_color(st,pal,PLZ_TEXT);
  label(p,865,146,330,28,16,text,"Layout preview (covers omitted)");
  plz_settings_style_preview(p,(PlzRect){865,178,330,185},candidate,&colors,&spec,v->visual,v->count);
  label(p,865,367,330,25,13,text,selected==7?"Custom file checked on Apply":"No library rescan");
  bool active=selected==current_style_choice(v);
  PlzBackgroundWorkerStatus b=plz_background_worker_status(v->background_worker);
  label(p,865,399,330,28,14,text,!active?"Wallpaper: apply to check":b.state==PLZ_BG_WORKER_READY?"Wallpaper: ready":b.state==PLZ_BG_WORKER_LOADING?"Wallpaper: loading":b.state==PLZ_BG_WORKER_INVALID?"Wallpaper: invalid (palette)":b.state==PLZ_BG_WORKER_MISSING?"Wallpaper: missing (palette)":"Wallpaper: not checked");
  label(p,865,431,330,28,13,text,active?theme_music_text(plz_audio_device_status(v->audio),v->audio_pref):"Music: apply to check");
  label(p,865,463,330,28,12,text,active?theme_geometry_text(v,selected==7):"Geometry: preview only");
 }else if(category==1)theme_asset_preview(v,p,pal,(PlzRect){865,146,330,420},true,v->layout.enabled&&!plz_layout_is_original_grid(&v->layout));
}
static void picker_paint(View*v,const PlzPaint*p,bool themes){
 PlzStyle st=v->appearance.style;const PlzCustomColors*c=&v->appearance.palettes[st];
 uint32_t bg=plz_theme_color(st,c,PLZ_BG),card=plz_theme_color(st,c,PLZ_SURFACE),txt=plz_theme_color(st,c,PLZ_TEXT),accent=plz_theme_color(st,c,PLZ_ACCENT);
 bool studio=themes&&v->theme_virtual;
 p->rect(p->ctx,(PlzRect){0,0,1280,720},0,bg);label(p,65,25,studio?700:1150,53,32,txt,themes?(studio?"Theme Studio":"Choose theme and layout"):"Library");
 if(studio){p->rect(p->ctx,(PlzRect){850,28,165,44},10,accent);label(p,860,29,150,42,19,card,"Layouts");p->rect(p->ctx,(PlzRect){1025,28,190,44},10,card);label(p,1035,29,175,42,18,txt,"R  Palettes");}
 const char*names[]={"Original +","Original Grid +","Wii-inspired","DS-inspired","3DS-inspired","Wii U-inspired","Switch-inspired","Custom theme"};
 unsigned n=themes?8:(unsigned)PICKER_COUNT,selected=themes?v->theme_selected:v->picker_selected;
 for(unsigned i=0;i<n;i++){int h=themes?55:45,y=92+(themes?61:49)*(int)i,w=themes?530:1150;p->rect(p->ctx,(PlzRect){65,y,w,h},12,i==selected?accent:card);p->rect(p->ctx,(PlzRect){69,y+4,w-8,h-8},9,card);label(p,90,y+5,w-60,h-10,22,txt,themes?names[i]:i==PICKER_COUNT-1?"Emulators":i==PICKER_STANDARD?"Import HBMenu favourites":view_name(picker_views[i]));}
 if(themes){
  PlzStyle candidate=selected<2?PLZ_SWITCH_2:selected==7?st:(PlzStyle)(selected-2);PlzLayoutSpec spec=v->layout;
  if(selected==1)plz_layout_original_grid(&spec);else if(selected==7){if(!spec.enabled)plz_layout_defaults(&spec);spec.enabled=true;}else spec.enabled=false;
  p->rect(p->ctx,(PlzRect){622,92,593,488},18,card);
  label(p,642,110,550,48,25,txt,"Layout preview");
  PlzCustomColors colors;plz_accessibility_effective_palette(candidate,&v->appearance.palettes[candidate],&v->accessibility,&colors);
  plz_settings_style_preview(p,(PlzRect){642,173,550,309},candidate,&colors,&spec,v->visual,v->count);
  label(p,642,492,550,38,16,txt,"Live layout geometry; covers omitted");
  label(p,642,535,550,32,15,txt,selected==7?"Local custom geometry until applied":"Select to apply without rescanning");
 }

 if(studio){const PlzRect button[]={{65,635,220,40},{300,635,250,40},{565,635,250,40},{1015,635,200,40}};
  const char*const names[]={"A Apply","X Edit colors","Y Edit layout","B Close"};
  for(unsigned i=0;i<4;i++){p->rect(p->ctx,button[i],9,i?card:accent);p->text(p->ctx,button[i],19,i?txt:card,PLZ_TEXT_CENTER,names[i]);}
 }else label(p,65,themes?655:680,1150,38,19,txt,themes?"A Apply   X Edit colors   Y Edit layout   B Cancel":"A Open category   B Back");
}
/* Standalone Theme Studio palette tab. Preview is a stack copy; applying
 * explicitly saves the active style's palette, not the layout or files. */
static void studio_wallpaper_paint(const View*v,const PlzPaint*p,const PlzCustomColors*pal){
 PlzStyle st=v->appearance.style;uint32_t bg=plz_theme_color(st,pal,PLZ_BG),card=plz_theme_color(st,pal,PLZ_SURFACE),txt=plz_theme_color(st,pal,PLZ_TEXT),accent=plz_theme_color(st,pal,PLZ_ACCENT);
 p->rect(p->ctx,(PlzRect){0,0,1280,720},0,bg);label(p,65,25,1150,53,32,txt,"Theme Studio / Wallpapers");
 for(unsigned i=0;i<=PLZ_WALLPAPER_SLOTS;i++){
  int y=100+52*(int)i;p->rect(p->ctx,(PlzRect){65,y,650,47},10,i==v->wallpaper_selected?accent:card);p->rect(p->ctx,(PlzRect){69,y+4,642,39},8,card);
  label(p,88,y+4,490,39,22,txt,i?plz_wallpaper_slot_name(i):"Default theme wallpaper");
  if(i==v->wallpaper_choices.slots[st])label(p,590,y+4,110,39,18,txt,"Applied");
 }
 p->rect(p->ctx,(PlzRect){750,92,465,470},18,card);
 label(p,765,105,435,36,23,txt,"Local wallpaper preview");
 const PlzBackground*i=&v->wallpaper_preview;PlzBackgroundWorkerStatus status=plz_background_worker_status(v->wallpaper_worker);
 if(v->wallpaper_selected&&status.state==PLZ_BG_WORKER_READY&&status.source==PLZ_BG_SOURCE_EXPLICIT&&i->rgba&&p->image){
  int w=432,h=243;if((uint64_t)w*i->h>(uint64_t)h*i->w)w=(int)((uint64_t)h*i->w/i->h);else h=(int)((uint64_t)w*i->h/i->w);
  if(w>0&&h>0)p->image(p->ctx,(PlzRect){765+(432-w)/2,150+(243-h)/2,w,h},0,i->rgba,i->w,i->h);
 }else label(p,765,150,432,243,17,txt,!v->wallpaper_selected?"Default style fallback":status.state==PLZ_BG_WORKER_LOADING?"Loading image...":"Image missing / invalid");
 label(p,765,410,435,35,16,txt,"Copy your own PNG/JPG into themes/inbox");
 label(p,765,448,435,34,15,txt,"8 MiB / 2048 px limit; no images overwritten");
 label(p,765,489,435,34,15,txt,"Preview does not change applied wallpaper");
 if(v->notice[0])label(p,65,590,1150,38,18,txt,v->notice);
 PlzRect a={65,635,260,40},refresh={345,635,300,40},back={1015,635,200,40};
 p->rect(p->ctx,a,9,accent);p->text(p->ctx,a,19,card,PLZ_TEXT_CENTER,"A Apply wallpaper");
 p->rect(p->ctx,refresh,9,card);p->text(p->ctx,refresh,19,txt,PLZ_TEXT_CENTER,"X Refresh preview");
 p->rect(p->ctx,back,9,card);p->text(p->ctx,back,19,txt,PLZ_TEXT_CENTER,"B Back");
}
static void studio_palette_paint(const View*v,const PlzPaint*p,const PlzCustomColors*pal){
 PlzStyle st=v->appearance.style;uint32_t bg=plz_theme_color(st,pal,PLZ_BG),card=plz_theme_color(st,pal,PLZ_SURFACE),txt=plz_theme_color(st,pal,PLZ_TEXT),accent=plz_theme_color(st,pal,PLZ_ACCENT);
 p->rect(p->ctx,(PlzRect){0,0,1280,720},0,bg);label(p,65,25,700,53,32,txt,"Theme Studio");
 p->rect(p->ctx,(PlzRect){850,28,165,44},10,card);label(p,860,29,150,42,18,txt,"L  Layouts");p->rect(p->ctx,(PlzRect){1025,28,190,44},10,accent);label(p,1035,29,175,42,19,card,"Palettes");
 const char*const names[]={"Current palette","Light palette","Dark palette","Style default palette","Reload local wallpaper + music","Saved palette preset"};
 for(unsigned i=0;i<6;i++){int y=100+52*(int)i;p->rect(p->ctx,(PlzRect){65,y,650,47},10,i==v->theme_asset_selected?accent:card);p->rect(p->ctx,(PlzRect){69,y+4,642,39},8,card);label(p,88,y+4,602,39,22,txt,names[i]);}
 PlzAppearance preview;unsigned choice=v->theme_asset_selected<4?v->theme_asset_selected:0;
 if(!plz_appearance_palette_preview(&v->appearance,choice,&preview))preview=v->appearance;
 bool preset_selected=v->theme_asset_selected==5;
 bool preset_ok=v->palette_preset_result==PLZ_APPEAR_OK;
 if(preset_selected&&preset_ok)preview.palettes[st]=v->palette_preset;
 PlzCustomColors effective;plz_accessibility_effective_palette(st,&preview.palettes[st],&v->accessibility,&effective);
 /* Inspect the effective palette beside the scaled menu preview. */
 for(unsigned i=0;i<PLZ_COLOR_COUNT;i++){
  uint32_t sample=plz_theme_color(st,&effective,(PlzColorSlot)i);
  char hex[9];snprintf(hex,sizeof hex,"#%06X",(unsigned)(sample&0xffffff));
  int y=438+32*(int)i;
  p->rect(p->ctx,(PlzRect){501,y,34,26},7,txt);
  p->rect(p->ctx,(PlzRect){503,y+2,30,22},5,sample);
  label(p,550,y,160,26,17,txt,hex);
 }
 label(p,65,410,650,22,18,txt,preset_selected?(preset_ok?"Saved preset preview - A to apply":"Preset missing or invalid"):choice?"Preview only - press A to save":"Current appearance preview");
 plz_settings_style_preview(p,(PlzRect){180,434,300,169},st,&effective,&v->layout,v->visual,v->count);
 uint32_t preview_card=plz_theme_color(st,&effective,PLZ_SURFACE),preview_txt=plz_theme_color(st,&effective,PLZ_TEXT);
 p->rect(p->ctx,(PlzRect){750,92,465,470},18,preview_card);
 theme_asset_preview(v,p,&effective,(PlzRect){766,110,433,450},true,v->layout.enabled&&!plz_layout_is_original_grid(&v->layout));
 label(p,766,446,433,38,16,preview_txt,(choice||(preset_selected&&preset_ok))?"Palette swatches reflect preview":"Current wallpaper and palette");
 label(p,766,485,433,38,15,preview_txt,v->accessibility.high_contrast?"High contrast overrides preview":"Assets are not changed by palette preview");
 label(p,65,604,1150,25,17,txt,v->notice[0]?v->notice:preset_ok?"Saved preset available":v->palette_preset_result==PLZ_APPEAR_MISSING?"No preset yet - save current palette":"Preset invalid or unavailable");
 PlzRect a={65,635,260,40},save={345,635,300,40},walls={665,635,320,40},back={1015,635,200,40};p->rect(p->ctx,a,9,accent);p->text(p->ctx,a,19,card,PLZ_TEXT_CENTER,v->theme_asset_selected==4?"A Reload":"A Apply palette");
 p->rect(p->ctx,save,9,card);p->text(p->ctx,save,19,txt,PLZ_TEXT_CENTER,"X Save current preset");
 p->rect(p->ctx,walls,9,card);p->text(p->ctx,walls,19,txt,PLZ_TEXT_CENTER,"Y Wallpapers");
 p->rect(p->ctx,back,9,card);p->text(p->ctx,back,19,txt,PLZ_TEXT_CENTER,"B Back");
}
static void section_paint(View*v,const PlzPaint*p,const PlzCustomColors*pal){
 if(v->theme_virtual&&v->show_theme_assets&&!v->theme_assets_from_settings){if(v->wallpaper_open)studio_wallpaper_paint(v,p,pal);else studio_palette_paint(v,p,pal);return;}
 PlzStyle st=v->appearance.style;uint32_t bg=plz_theme_color(st,pal,PLZ_BG),card=plz_theme_color(st,pal,PLZ_SURFACE),txt=plz_theme_color(st,pal,PLZ_TEXT),accent=plz_theme_color(st,pal,PLZ_ACCENT);
 p->rect(p->ctx,(PlzRect){0,0,1280,720},0,bg);
 const char*advanced[]={"Refresh library","Reload kaiHEN","Developer performance overlay","Restore visual/audio defaults","Diagnostics & recovery","Exit Plaza"};
 const char*themes[]={"Apply Custom theme","Reload local wallpaper and music","Light palette","Dark palette"};
 if(v->restore_confirm){label(p,75,60,1130,60,32,txt,"Restore visual/audio defaults?");label(p,75,185,1130,55,24,txt,"Your game files, saves, folders and favourites remain untouched.");label(p,75,600,1130,55,24,accent,"A Confirm    B Cancel");return;}
 if(v->show_about){label(p,65,35,1150,60,32,txt,"Plaza-NX2 / About");label(p,65,140,1150,52,24,txt,"Nintendo Switch 2 homebrew launcher - V1 development");label(p,65,216,1150,44,21,txt,"Original interface, local assets, no bundled games or copyrighted music.");label(p,65,290,1150,40,20,txt,"github.com/JULEKYO/PlazaNX2");label(p,65,635,1150,40,20,txt,"A Tutorial     B Back");return;}
 bool t=v->show_theme_assets;const char**names=t?themes:advanced;unsigned n=t?4:PLZ_ADVANCED_ROWS,selected=t?v->theme_asset_selected:v->advanced_selected;label(p,65,35,1150,60,32,txt,t?"Plaza-NX2 / Themes":"Plaza-NX2 / Advanced");
 for(unsigned k=0;k<n;k++){int y=100+(t?64:(PLZ_ADVANCED_ROWS==11u?44:49))*(int)k,w=t?650:1150,h=t?58:(PLZ_ADVANCED_ROWS==11u?40:45);p->rect(p->ctx,(PlzRect){65,y,w,h},12,k==selected?accent:card);p->rect(p->ctx,(PlzRect){69,y+4,w-8,h-8},9,card);label(p,88,y+4,w-35,h-6,22,txt,names[k]);if(!t&&k==2)label(p,1000,y+4,185,h-6,20,txt,v->show_profile?"On":"Off");}
 if(t)theme_asset_preview(v,p,pal,(PlzRect){750,110,465,450},true,v->layout.enabled&&!plz_layout_is_original_grid(&v->layout));
 if(v->notice[0])label(p,65,590,1150,38,18,txt,v->notice);
 label(p,65,635,1150,40,20,txt,"Up/Down Select     A Apply/Open     B Back");
}
static void multi_paint(View*v,const PlzLibrary*l,const PlzPaint*p,const PlzCustomColors*pal){
 PlzStyle st=v->appearance.style;uint32_t bg=plz_theme_color(st,pal,PLZ_BG),card=plz_theme_color(st,pal,PLZ_SURFACE),txt=plz_theme_color(st,pal,PLZ_TEXT),accent=plz_theme_color(st,pal,PLZ_ACCENT);
 p->rect(p->ctx,(PlzRect){0,0,1280,720},0,bg);char title[96];snprintf(title,sizeof title,"Move %zu selected applications",v->multi_count);label(p,65,25,1150,50,32,txt,title);
 size_t start=v->multi_target/8*8,n=plz_folder_count(l)+1;for(size_t j=start;j<n&&j<start+8;j++){const PlzFolder*f=j?plz_folder_at(l,j-1):NULL;int y=98+61*(int)(j-start);p->rect(p->ctx,(PlzRect){65,y,1150,55},12,j==v->multi_target?accent:card);p->rect(p->ctx,(PlzRect){69,y+4,1142,47},9,card);label(p,88,y+5,1100,45,22,txt,f?f->name:"Home (remove from folder)");}
 label(p,65,635,1150,40,20,txt,"A Move all    B Back");if(v->notice[0])label(p,65,590,1150,33,18,txt,v->notice);
}
static void cartridge_mark(const PlzPaint*p,PlzRect t,PlzCardStatus cs){
 if(cs.source!=PLZ_CARD_SOURCE_PHYSICAL&&cs.source!=PLZ_CARD_SOURCE_BOTH&&!(cs.source==PLZ_CARD_SOURCE_UNKNOWN&&cs.block_launch))return;
 if(t.w<48||t.h<40||cs.availability==PLZ_CARD_AVAIL_INSTALLED)return;
 PlzCardBadge state=cs.availability==PLZ_CARD_AVAIL_PRESENT?PLZ_CARD_BADGE_PRESENT:
   cs.availability==PLZ_CARD_AVAIL_MISSING||cs.availability==PLZ_CARD_AVAIL_DIFFERENT?PLZ_CARD_BADGE_MISSING:PLZ_CARD_BADGE_UNKNOWN;
 int d=t.w<100||t.h<100?27:34;
 plz_card_badge_paint(p,(PlzRect){t.x+6,t.y+6,d,d},state);
}
static void card_dialog_paint(View*v,const PlzPaint*p,const PlzCustomColors*pal){
 PlzStyle st=v->appearance.style;uint32_t bg=plz_theme_color(st,pal,PLZ_BG),card=plz_theme_color(st,pal,PLZ_SURFACE),txt=plz_theme_color(st,pal,PLZ_TEXT),accent=plz_theme_color(st,pal,PLZ_ACCENT);
 p->rect(p->ctx,(PlzRect){0,0,1280,720},0,bg);p->rect(p->ctx,(PlzRect){130,145,1020,430},24,card);plz_card_badge_paint(p,(PlzRect){181,191,34,34},v->card_dialog_status.availability==PLZ_CARD_AVAIL_UNKNOWN?PLZ_CARD_BADGE_UNKNOWN:PLZ_CARD_BADGE_MISSING);
 label(p,225,172,880,70,34,txt,v->card_dialog_status.availability==PLZ_CARD_AVAIL_UNKNOWN?"Availability not verified":"Insert game card to play");
 const char*detail=v->card_dialog_status.availability==PLZ_CARD_AVAIL_DIFFERENT?"A different game card is inserted.":v->card_dialog_status.availability==PLZ_CARD_AVAIL_UNKNOWN?"The required media or title availability could not be verified.":"The required physical game card is not inserted.";
 label(p,180,270,920,65,23,txt,detail);label(p,180,350,920,50,20,txt,"No launch request was sent. Your selection stays here.");
 p->rect(p->ctx,(PlzRect){190,470,430,66},12,accent);p->text(p->ctx,(PlzRect){190,470,430,66},24,card,PLZ_TEXT_CENTER,"A Retry");p->rect(p->ctx,(PlzRect){660,470,430,66},12,bg);p->text(p->ctx,(PlzRect){660,470,430,66},24,txt,PLZ_TEXT_CENTER,"B Cancel");
}
static void folder_details(View*v,PlzSession*s,const PlzMenuLayout*l,const PlzPaint*p){
 PlzLibrary*lib=plz_session_library(s);
 for(unsigned i=0;i<l->visible&&l->start+i<v->count;i++){
  size_t index=l->start+i;PlzRect t=plz_menu_visual_tile_rect(l,i);if(t.w<40||t.h<40)continue;const PlzFolder*f=display_folder(v,lib,index);
  if(f&&t.w>=48&&t.h>=40){const PlzFolderSummary sm=*visible_folder_summary(v,lib,index,f);{
    PlzFolderDecorations decor;if(plz_menu_folder_decorations(l,i,sm.visible_count,&decor)){
    char n[32];snprintf(n,sizeof n,"%zu",sm.visible_count);p->rect(p->ctx,decor.badge,7,0x293345);p->text(p->ctx,decor.badge,12,0xffffff,PLZ_TEXT_CENTER,n);
    if(p->image&&plz_library_folder_style(lib)!=0){for(size_t j=0;j<sm.preview_count&&j<4;j++){PlzRect box=decor.preview[j];if(box.w<=0||box.h<=0)continue;const PlzEntry*e=plz_entry_at(lib,sm.preview[j]);const PlzIcon*ic=plz_icon_cache_lookup(v->icons,e);if(!ic||!ic->w||!ic->h)continue;p->rect(p->ctx,box,3,0xffffff);p->image(p->ctx,box,3,ic->rgba,ic->w,ic->h);}}
    if(plz_library_folder_style(lib)!=0){size_t j=sm.preview_count;for(size_t k=0;k<plz_virtual_app_count()&&j<4;k++){const PlzVirtualApp*app=plz_virtual_app_at(k);if(plz_virtual_org_folder(&v->virtual_org,app->id)!=f->id)continue;PlzRect box=decor.preview[j++];if(box.w<=0||box.h<=0)continue;
     PlzSystemIcon glyph=app->id==PLZ_VAPP_SPOTIFY?PLZ_SYS_AUDIO:app->id==PLZ_VAPP_DISCORD?PLZ_SYS_HELP:app->id==PLZ_VAPP_MOONLIGHT?PLZ_SYS_MONITOR:app->id==PLZ_VAPP_TRANSFER?PLZ_SYS_STORAGE:app->id==PLZ_VAPP_HISTORY?PLZ_SYS_MUSEUM:app->id==PLZ_VAPP_FILES?PLZ_SYS_FOLDER_OPEN:app->id==PLZ_VAPP_MONITOR?PLZ_SYS_MONITOR:app->id==PLZ_VAPP_STORE?PLZ_SYS_STORE:app->id==PLZ_VAPP_CONTROLLER?PLZ_SYS_CONTROL:app->id==PLZ_VAPP_UPDATES?PLZ_SYS_REFRESH:app->id==PLZ_VAPP_ADDONS?PLZ_SYS_STORAGE:app->id==PLZ_VAPP_PC_CENTER?PLZ_SYS_MONITOR:app->id==PLZ_VAPP_STEAM_LIBRARY?PLZ_SYS_LIBRARY:PLZ_SYS_THEME;
     p->rect(p->ctx,box,3,0xffffff);plz_system_icon_paint(p,glyph,box,0x337ce5,0xffffff,PLZ_SYS_NORMAL);}}

    }
  }}
  if(v->entry[index]){const PlzEntry*e=v->entry[index];PlzCardStatus cs=card_for_entry(v,e);cartridge_mark(p,t,cs);
   if(t.w>=58&&t.h>=40&&e->kind==PLZ_NUP_INVENTORY){p->rect(p->ctx,(PlzRect){t.x+5,t.y+5,35,18},5,0x293345);p->text(p->ctx,(PlzRect){t.x+5,t.y+5,35,18},11,0xffffff,PLZ_TEXT_CENTER,"NUP");}

  }
  if(v->multi_active&&v->entry[index]&&multi_contains(v,v->entry[index]->path)){p->rect(p->ctx,(PlzRect){t.x+4,t.y+4,26,26},7,0x23785e);p->text(p->ctx,(PlzRect){t.x+4,t.y+4,26,26},16,0xffffff,PLZ_TEXT_CENTER,"+");}
 }
 if(v->multi_active){char msg[100];snprintf(msg,sizeof msg,"%zu selected | A toggle | Y move | B cancel",v->multi_count);p->rect(p->ctx,(PlzRect){20,670,700,34},8,0x293345);label(p,30,670,680,34,17,0xffffff,msg);}
}
static uint64_t current_scene(const View*v){
 unsigned modal=0;
 if(v->inventory_notice[0])modal=122;
 else if(v->history.active)modal=100;
 else if(v->show_rom)modal=76;
 else if(v->store.active)modal=80+(unsigned)v->store.tab;
 else if(v->reload_confirm||v->hot_reload)modal=1;
 else if(v->toolbar_editor.stage!=PLZ_TOOLBAR_CLOSED)modal=60+(unsigned)v->toolbar_editor.stage;
 else if(v->show_kaihen&&!v->show_updates)modal=70;
 else if(v->show_placement)modal=2+(unsigned)v->placement_view.stage;
 else if(v->brerun_link_view.stage!=PLZ_BR_VIEW_CLOSED)modal=50+(unsigned)v->brerun_link_view.stage;
 else if(v->show_discovery)modal=74;
 else if(v->show_controller_status)modal=121;
 else if(v->show_diag_category)modal=75;
 else if(v->show_diagnostics)modal=8;
 else if(v->show_card_dialog)modal=9;
 else if(v->browser)modal=10;
 else if(v->multi_pick)modal=11;
 else if(v->tutorial.active)modal=12;
 else if(v->show_controls)modal=13;
 else if(v->search.active)modal=14;
 else if(v->show_access)modal=15;
 else if(v->show_library_picker)modal=16;
 else if(v->show_themes)modal=17;
 else if(v->show_layout)modal=18;
 else if(v->service.kind!=PLZ_SERVICE_CLOSED)modal=150+(unsigned)v->service.kind;
 else if(v->show_stream)modal=78;
 else if(v->show_player)modal=77;
 else if(v->show_transfer)modal=120;
 else if(v->show_audio)modal=19;
 else if(v->show_system)modal=20;
 else if(v->organization.stage!=PLZ_ORG_CLOSED)modal=32+(unsigned)v->organization.stage;
 else if(v->show_updates)modal=v->local_update.stage==PLZ_LUV_CLOSED?21:100+(unsigned)v->local_update.stage;
 else if(v->show_theme_assets)modal=22;
 else if(v->show_profile_editor)modal=79;
 else if(v->steam_library.active)modal=130+(unsigned)v->steam_library.result;
 else if(v->runtime_view.stage!=PLZ_RTV_CLOSED)modal=90+(unsigned)v->runtime_view.stage;
 else if(v->show_advanced)modal=23;
 else if(v->restore_confirm)modal=24;
 else if(v->show_about)modal=25;
 else if(v->category_reset_confirm)modal=26;
 else if(v->show_settings)modal=27;
 else if(v->show_editor)modal=28;
 return (uint64_t)modal<<56|(uint64_t)v->appearance.style<<48|(uint64_t)v->library_view.kind<<40|(uint64_t)v->library_view.generated_folder<<39|v->library_view.folder;
}
static uint64_t scene_elapsed(View*v,uint64_t now){
 uint64_t key=current_scene(v);if(!v->scene_seen){v->scene_seen=true;v->scene_key=key;return UINT64_MAX;}
 if(key!=v->scene_key){v->scene_key=key;v->scene_tick=now;}
 return v->scene_tick&&now>=v->scene_tick?(now-v->scene_tick)/1000000:UINT64_MAX;
}
typedef struct {PlzPaint base;unsigned text_scale,scene_progress;PlzStyle style;uint32_t focus_color;} ModalPainter;
static void modal_rect(void*ctx,PlzRect r,int radius,uint32_t color){
 ModalPainter*m=ctx;
 /* Gentle panel entrance within its existing hit rectangle; text and controls
  * remain completely readable and interactive throughout. No full-frame blend. */
 if(m->scene_progress<1000&&color!=m->focus_color&&r.w>=220&&r.h>=40&&r.h<=140){static const unsigned amp[]={4,1,2,5,2,3};unsigned left=1000-m->scene_progress;int n=(int)(left*left/1000*amp[m->style]/1000);r.x+=n;r.y+=n;r.w-=2*n;r.h-=2*n;}
 m->base.rect(m->base.ctx,r,radius,color);
}
static void modal_text(void*ctx,PlzRect r,int size,uint32_t color,PlzTextAlign align,const char*label){ModalPainter*m=ctx;int px=size*(int)m->text_scale/100;if(px>r.h)px=r.h;if(px<1)px=1;m->base.text(m->base.ctx,r,px,color,align,label);}
static void modal_image(void*ctx,PlzRect r,int radius,const uint8_t*rgba,unsigned w,unsigned h){ModalPainter*m=ctx;if(m->base.image)m->base.image(m->base.ctx,r,radius,rgba,w,h);}
static bool frame(void *pixels,uint32_t stride,View*v,PlzSession*s){
 PlzMenuLayout layout;
#ifdef PLZ_GPU_RENDERER
 (void)pixels;(void)stride;PlzGpuPaint*gpu=plz_gpu_window_paint(v->gpu);PlzBackground next=plz_background_worker_get(v->background_worker);if(next.rgba!=v->background.rgba){gpu_background_forget(v);if(next.rgba)(void)plz_gpu_image_register(gpu,next.rgba,next.w,next.h,1);}v->background=next;
 if(v->wallpaper_open&&v->wallpaper_selected){PlzBackground preview=plz_background_worker_get(v->wallpaper_worker);if(preview.rgba!=v->wallpaper_preview.rgba){wallpaper_preview_clear(v);if(preview.rgba)(void)plz_gpu_image_register(gpu,preview.rgba,preview.w,preview.h,1);}v->wallpaper_preview=preview;}
 /* frame dimensions were queried from this actual EGL window surface.
    Only the own main-menu renderer opts in; all modal/other paths unchanged. */
 if(!(main_screen(v)?plz_gpu_begin_menu(gpu,frame_width,frame_height,0x141d2a):plz_gpu_begin(gpu,frame_width,frame_height,0x141d2a)))return false;
 PlzPaint p=plz_gpu_paint_callbacks(gpu);
#else
 v->background=plz_background_worker_get(v->background_worker);
 if(v->wallpaper_open&&v->wallpaper_selected)v->wallpaper_preview=plz_background_worker_get(v->wallpaper_worker);
 PlzRaster full;
 if(!plz_raster_init(&full,pixels,stride,frame_width,frame_height))return false;
 plz_raster_set_worker(&full,v->raster_worker);
 /* Own Home renderer begins with a fully opaque viewport fill. Preserve
    fallback clear for every other scene, noncovering draw and letterbox. */
 if(main_screen(v))plz_raster_begin_menu(&full,0x141d2a);else plz_raster_clear(&full,0x141d2a);
 PlzPaint p=plz_raster_paint(&full);
#endif
 uint64_t scene_now=armTicksToNs(armGetSystemTick()),scene_ms=scene_elapsed(v,scene_now);unsigned scene_duration=plz_accessibility_animation_ms(&v->accessibility,160);bool scene_reduced=v->accessibility.reduced_motion||v->recovery;
 PlzPaint overlay=p;ModalPainter mp={p,v->accessibility.text_scale,plz_motion_progress(scene_ms,scene_duration,scene_reduced||v->show_placement),v->appearance.style,0};if(!main_screen(v)){v->last_visual_valid=false;plz_menu_toolbar_focus_step(&v->toolbar_focus_motion,NULL,0,0,true);}if(!main_screen(v))p=(PlzPaint){modal_rect,modal_text,&mp,modal_image};PlzCustomColors effective;plz_accessibility_effective_palette(v->appearance.style,&v->appearance.palettes[v->appearance.style],&v->accessibility,&effective);mp.focus_color=plz_theme_color(v->appearance.style,&effective,PLZ_ACCENT);
 char time[32],date[32],battery[64];plz_status_time(&v->system_status,time,sizeof time);plz_status_date(&v->system_status,date,sizeof date);plz_status_battery_text(&v->system_status,battery,sizeof battery);
 if(v->inventory_notice[0])plz_org_inventory_notice_paint(&p,v->appearance.style,&effective,v->inventory_notice);
 else if(v->history.active)plz_history_view_paint(&v->history,&p,v->appearance.style,&effective);
 else if(v->show_rom)plz_rom_screen_paint(v->rom_screen,&p,v->appearance.style,&effective);
 else if(v->store.active)plz_store_view_paint(&v->store,&p,v->appearance.style,&effective);
 else if(v->reload_confirm||v->hot_reload)hot_reload_paint(v,&p);
 else if(v->steam_library.active)plz_steam_view_paint(&v->steam_library,&p,v->appearance.style,&effective);
 else if(v->runtime_view.stage!=PLZ_RTV_CLOSED)plz_runtime_view_paint(&v->runtime_view,&p,v->appearance.style,&effective);
 else if(v->toolbar_editor.stage!=PLZ_TOOLBAR_CLOSED)plz_toolbar_editor_paint(&v->toolbar_editor,&v->toolbar,plz_session_library(s),&p,&effective);
 else if(v->show_placement&&(v->placement_view.stage==PLZ_PLACE_MENU||v->placement_view.stage==PLZ_PLACE_RESET_CONFIRM)){char pages[32];snprintf(pages,sizeof pages,"%s / %s",plz_controls_action_button_name(&v->controls,PLZ_CONTROL_PREVIOUS),plz_controls_action_button_name(&v->controls,PLZ_CONTROL_NEXT));plz_home_placement_view_hints(&v->placement_view,plz_controls_action_button_name(&v->controls,PLZ_CONTROL_OPEN),plz_controls_action_button_name(&v->controls,PLZ_CONTROL_BACK),pages);plz_home_placement_view_paint(&v->placement_view,NULL,v->visual,v->count,&p,v->appearance.style,&effective);}
 else if(v->brerun_link_view.stage!=PLZ_BR_VIEW_CLOSED)plz_brerun_link_view_paint(&v->brerun_link_view,s,&p,v->appearance.style,&effective);
 else if(v->show_discovery)discovery_paint(v,s,&p,&effective);
 else if(v->show_controller_status)plz_controller_view_paint(&v->controller_view,&v->controllers,&p,v->appearance.style,&effective);
 else if(v->show_diagnostics)plz_diagnostics_view_paint(&v->diagnostics_view,&v->diagnostics,&p,v->appearance.style,&effective);
 else if(v->show_card_dialog)card_dialog_paint(v,&p,&effective);
 else if(v->browser){if(v->fileops&&plz_fileops_panel_stage(v->fileops)!=PLZ_FOP_CLOSED)plz_fileops_panel_paint(v->fileops,&p,v->appearance.style,&effective);else if(v->browser_virtual)plz_file_browser_paint_mode(v->browser,&p,v->appearance.style,&effective,true);else plz_file_browser_paint(v->browser,&p,v->appearance.style,&effective);}
 else if(v->multi_pick)multi_paint(v,plz_session_library(s),&p,&effective);
 else if(v->tutorial.active)plz_tutorial_paint(&v->tutorial,&v->controls,&p,v->appearance.style,&effective);
 else if(v->service.kind!=PLZ_SERVICE_CLOSED)plz_service_paint(&v->service,&p,v->appearance.style,&effective);
 else if(v->show_stream){plz_stream_worker_poll(v->stream_worker,&v->stream_snapshot);plz_stream_view_paint(&v->stream_view,&v->stream_snapshot,&p,v->appearance.style,&effective,v->notice);}
 else if(v->show_player){PlzLocalDeviceSnapshot snap;player_snapshot(v,&snap);album_tick(v,&snap);plz_local_view_paint_art(&v->player_view,&snap,v->audio_pref.music,&p,v->appearance.style,&effective,v->album_thumb,v->album_state);if(v->notice[0]&&!v->player_view.official_help&&!v->player_view.group_picker){p.rect(p.ctx,(PlzRect){300,656,573,50},8,plz_theme_color(v->appearance.style,&effective,PLZ_BG));label(&p,300,656,573,50,16,plz_theme_color(v->appearance.style,&effective,PLZ_TEXT),v->notice);}}
#ifdef PLZ_FTP_NATIVE
 else if(v->show_transfer){PlzNativeTransferSnapshot snap=plz_native_ftp_snapshot(v->transfer_worker,v->transfer_reveal);plz_transfer_view_paint(&p,v->appearance.style,&effective,&snap,v->transfer_reveal,v->notice);volatile char*secret=snap.password;for(size_t i=0;i<sizeof snap.password;i++)secret[i]=0;}
#endif
 else if(v->show_profile_editor)plz_overlay_editor_paint(&v->profile_editing,v->profile_selected,&overlay,v->appearance.style,&effective,v->notice);
 else if(settings_category(v)>=0)settings_shell_paint(v,&p,&effective,settings_category(v));
 else if(v->show_controls)plz_controls_paint(&v->controls_editing,v->controls_selected,&p,v->appearance.style,&effective,v->notice);
 else if(v->search.active)plz_search_panel_paint(&v->search,&v->library_view,plz_session_library(s),&p,v->appearance.style,&effective);
 else if(v->show_access)plz_accessibility_paint(&v->access_editing,v->access_selected,&p,v->appearance.style,&effective,v->notice);
 else if(v->show_library_picker||v->show_themes)picker_paint(v,&p,v->show_themes);
 else if(v->show_layout)plz_layout_editor_paint(&v->layout_editing,v->layout_selected,v->layout_invalid,&p,v->appearance.style,&effective);
 else if(v->show_audio){plz_audio_paint(v->audio_pref,plz_audio_device_status(v->audio),v->audio_selected,&p,v->appearance.style,&effective);if(v->notice[0])label(&p,65,608,1150,30,17,plz_theme_color(v->appearance.style,&v->appearance.palettes[v->appearance.style],PLZ_TEXT),v->notice);}
 else if(v->show_system)plz_system_paint(&v->system_status,&p,v->appearance.style,&effective);
 else if(v->organization.stage!=PLZ_ORG_CLOSED){const PlzEntry*e=v->organization.stage==PLZ_ORG_INFO?plz_entry_find(plz_session_library(s),v->organization.identity):NULL;bool reload=e&&e->kind!=PLZ_ROM_SHORTCUT&&!v->recovery&&v->icon_worker;plz_org_paint_artwork(&v->organization,plz_session_library(s),&p,v->appearance.style,&effective,e?&v->artwork_report:NULL,e?artwork_cache_status(v,e):NULL,reload);}
 else if(v->show_updates){if(v->local_update.stage!=PLZ_LUV_CLOSED)plz_local_update_paint(&v->local_update,&p,v->appearance.style,&effective);else plz_update_paint(&v->updates,&p,v->appearance.style,&effective);}
 else if(v->show_theme_assets||v->show_advanced||v->restore_confirm||v->show_about)section_paint(v,&p,&effective);
 else if(v->category_reset_confirm)plz_settings_reset_paint(v->settings_selected,&p,v->appearance.style,&effective);
 else if(v->show_editor)plz_color_editor_paint(&v->editing,&v->editor,&p);
 else if(plz_menu_layout_config(v->appearance.style,v->count,v->selected,&v->layout,&layout)){
  char category[192],location[128];PlzScanState scan=plz_session_scan_state(s);
  const char*scan_note=scan==PLZ_SCAN_ACTIVE?"  |  Scanning":scan==PLZ_SCAN_CAPPED||scan==PLZ_SCAN_PARTIAL?"  |  Partial scan":"";
  const char*here=view_name(v->library_view.kind);
  if(v->library_view.kind==PLZ_VIEW_FOLDER){for(size_t i=0;i<plz_folder_count(plz_session_library(s));i++){const PlzFolder*f=plz_folder_at(plz_session_library(s),i);if(f&&f->id==v->library_view.folder){here=f->name;break;}}}
  if(v->library_view.kind==PLZ_VIEW_FOLDER||v->library_view.generated_folder){snprintf(location,sizeof location,"%s > %s",v->library_view.home_origin?"Home":"Folders",here);snprintf(category,sizeof category,"%s",location);}
  else if(v->system_status.sd.known){uint64_t free=v->system_status.sd.free;snprintf(category,sizeof category,"%s  |  SD %" PRIu64 " GiB free%s",here,free/UINT64_C(1073741824),scan_note);}else snprintf(category,sizeof category,"%s | SD unavailable%s",here,scan_note);
  plz_menu_apply_accessibility(&layout,v->accessibility.text_scale,v->accessibility.ui_scale,v->accessibility.icon_scale,v->accessibility.touch_scale,v->accessibility.strong_outlines,v->accessibility.show_hints);
  uint64_t now=armTicksToNs(armGetSystemTick());uint64_t elapsed=v->selection_tick&&now>=v->selection_tick?(now-v->selection_tick)/1000000:10000;
  plz_menu_apply_motion(&layout,v->previous_selected,elapsed,plz_accessibility_animation_ms(&v->accessibility,160),v->accessibility.reduced_motion||v->show_placement);
  plz_menu_apply_scene_motion(&layout,scene_ms,scene_duration,scene_reduced||v->show_placement);
  if(v->feedback_tick&&now>=v->feedback_tick&&!v->show_placement){uint64_t feedback_ms=(now-v->feedback_tick)/1000000;unsigned feedback_duration=plz_accessibility_animation_ms(&v->accessibility,180);if(feedback_ms<feedback_duration){for(unsigned i=0;i<layout.visible;i++){size_t slot=layout.start+i;const PlzEntry*e=v->entry[slot];if(e&&!strcmp(e->path,v->feedback_identity)){plz_menu_apply_feedback_motion(&layout,slot,feedback_ms,feedback_duration,scene_reduced);break;}}}}
  plz_menu_background_phase(&layout,now/1000000,plz_accessibility_background_enabled(&v->accessibility));
  char page_hint[80],search_hint[48],footer_hint[128];
  snprintf(page_hint,sizeof page_hint,"%s / %s  Pages",plz_controls_action_button_name(&v->controls,PLZ_CONTROL_PREVIOUS),plz_controls_action_button_name(&v->controls,PLZ_CONTROL_NEXT));
  snprintf(search_hint,sizeof search_hint,"%s Search",plz_controls_action_button_name(&v->controls,PLZ_CONTROL_SEARCH));
  snprintf(footer_hint,sizeof footer_hint,"%s Open   %s Favourite   %s Options   %s Settings",plz_controls_action_button_name(&v->controls,PLZ_CONTROL_OPEN),plz_controls_action_button_name(&v->controls,PLZ_CONTROL_FAVOURITE),plz_controls_action_button_name(&v->controls,PLZ_CONTROL_OPTIONS),plz_controls_action_button_name(&v->controls,PLZ_CONTROL_SETTINGS));
  const PlzVirtualApp*selected_virtual_app=v->dock_focus?NULL:plz_library_view_virtual(&v->library_view,display_row(v,v->selected));
  (void)selected_virtual_app;
  layout.page_hint_text=page_hint;layout.search_hint_text=search_hint;layout.footer_hint_text=footer_hint;
  if(v->toolbar_dirty){plz_home_toolbar_present(&v->toolbar,v->appearance.style,plz_session_library(s),&v->toolbar_presentation);v->toolbar_dirty=false;}plz_home_toolbar_fit(&v->toolbar_presentation,&layout);layout.toolbar=&v->toolbar_presentation;
  layout.pointer_options_visible=main_screen(v)&&!v->recovery&&!v->multi_active&&v->direct_drag.stage==PLZ_DRAG_IDLE;layout.pointer_options_active=v->pointer_options;layout.dock_focus=v->dock_focus;layout.dock_selected=v->dock_selected;plz_menu_toolbar_focus_step(&v->toolbar_focus_motion,&layout,now/1000000,plz_accessibility_animation_ms(&v->accessibility,140),scene_reduced||v->show_placement);layout.category=category;layout.notice=v->notice;if(v->selected<v->count&&v->entry[v->selected]&&card_for_entry(v,v->entry[v->selected]).block_launch)layout.notice="Insert game card to play";
  layout.background_rgba=v->background.rgba;layout.background_w=v->background.w;layout.background_h=v->background.h;
  if(main_screen(v)){v->last_visual_layout=layout;v->last_visual_valid=true;
   /* Never retain frame-local strings or image pointers. */
   v->last_visual_layout.category=v->last_visual_layout.notice=v->last_visual_layout.page_hint_text=v->last_visual_layout.search_hint_text=v->last_visual_layout.footer_hint_text=NULL;v->last_visual_layout.background_rgba=NULL;}
  if(!v->recovery)icon_page(v,s,&layout);
  PlzIconProgress prog;plz_icon_cache_progress(v->icons,&layout,v->entry,v->count,&prog);plz_diagnostics_set(&v->diagnostics,PLZ_DIAG_ICON_FAILED,true,prog.failed);
  PlzBackgroundWorkerStatus bg_status=plz_background_worker_status(v->background_worker);
  PlzMenuProgress progress={0};
  if(!v->recovery&&!v->multi_active&&!v->show_placement&&v->direct_drag.stage==PLZ_DRAG_IDLE){
   if(scan==PLZ_SCAN_ACTIVE){PlzScanScope scope=plz_session_scan_scope(s);progress.scan=scope==PLZ_SCAN_SCOPE_QUICK?PLZ_PROGRESS_SCAN_QUICK:scope==PLZ_SCAN_SCOPE_BACKGROUND?PLZ_PROGRESS_SCAN_BACKGROUND:PLZ_PROGRESS_SCAN_FULL;}
   else if(scan==PLZ_SCAN_PARTIAL)progress.scan=PLZ_PROGRESS_SCAN_PARTIAL;else if(scan==PLZ_SCAN_CAPPED)progress.scan=PLZ_PROGRESS_SCAN_CAPPED;
   if(progress.scan!=PLZ_PROGRESS_SCAN_NONE){PlzScanStats ss=plz_session_scan_stats(s);progress.visited=ss.visited;progress.candidates=ss.candidates;}
   progress.repair=v->repairing_artwork;progress.wallpaper=bg_status.state==PLZ_BG_WORKER_LOADING;
   progress.art_known=v->icons&&(prog.ready||prog.queued||prog.loading||prog.failed||prog.not_requested);
   progress.ready=prog.ready;progress.queued=prog.queued;progress.loading=prog.loading;progress.failed=prog.failed;progress.not_requested=prog.not_requested;
#ifdef PLZ_GPU_RENDERER
   progress.gpu_dropped=v->gpu_stats.dropped;progress.gpu_glyph_deferred=v->gpu_stats.glyph_deferred;
#endif
   layout.progress=&progress;
  }
  plz_menu_paint_status(&layout,&effective,v->visual,v->count,&p,time,date,battery);folder_details(v,s,&layout,&p);
  if(v->show_placement){char pages[32];snprintf(pages,sizeof pages,"%s / %s",plz_controls_action_button_name(&v->controls,PLZ_CONTROL_PREVIOUS),plz_controls_action_button_name(&v->controls,PLZ_CONTROL_NEXT));plz_home_placement_view_hints(&v->placement_view,plz_controls_action_button_name(&v->controls,PLZ_CONTROL_OPEN),plz_controls_action_button_name(&v->controls,PLZ_CONTROL_BACK),pages);plz_home_placement_view_paint(&v->placement_view,&layout,v->visual,v->count,&p,v->appearance.style,&effective);}
  /* Small state marker never obscures the main cover. Fallback glyphs are
     rendered by the stock menu even before/after a load. */
  for(unsigned i=0;!v->show_placement&&i<layout.visible&&layout.start+i<v->count;i++){size_t k=layout.start+i;const PlzEntry*e=v->entry[k];if(!e)continue;PlzIconState state=plz_icon_cache_state(v->icons,e);PlzRect r=plz_menu_visual_tile_rect(&layout,i);if(r.w<44||r.h<40)continue;
   if(state==PLZ_ICON_LOADING||state==PLZ_ICON_QUEUED){int phase=(int)((now/100000000)%3);p.rect(p.ctx,(PlzRect){r.x+7,r.y+r.h-17,30,10},5,0x293345);for(int j=0;j<3;j++)p.rect(p.ctx,(PlzRect){r.x+11+j*8,r.y+r.h-14,4,4},2,j==phase?0xffffff:0x8190a3);}
  }
  if(main_screen(v)&&v->direct_drag.stage!=PLZ_DRAG_HELD&&v->direct_drag.stage!=PLZ_DRAG_CONFIRM&&(v->contact.down||(v->contact.released&&now/1000000>=v->contact.ended&&now/1000000-v->contact.ended<160))){
   size_t slot=SIZE_MAX;PlzDirectIdentity id;if(v->contact.had_tile&&pointer_identity(v,plz_session_library(s),v->contact.slot,&id)&&pointer_same(v->contact.id,id)&&v->contact.kind==v->library_view.kind&&v->contact.folder==v->library_view.folder)slot=v->contact.slot;
   plz_pointer_feedback_paint(&p,&layout,slot,v->contact.x,v->contact.y,v->contact.down,plz_theme_color(v->appearance.style,&effective,PLZ_ACCENT));
  }
  plz_direct_drag_paint(&v->direct_drag,&layout,v->visual,v->count,&p,v->appearance.style,&effective,now/1000000,plz_accessibility_animation_ms(&v->accessibility,160),scene_reduced);
 }
 if(v->show_profile&&!v->recovery&&main_screen(v)){
  PlzRect box=plz_overlay_bounds(&v->profile);unsigned alpha=plz_overlay_alpha(&v->profile);
  char stats[160];double fps=v->frame_ns?1e9/(double)v->frame_ns:0.0;

#ifdef PLZ_GPU_RENDERER
  plz_gpu_overlay_rect(gpu,box,0x152333,alpha);
#else
  plz_raster_overlay_rect(&full,box,0x152333,alpha);
#endif
  snprintf(stats,sizeof stats,"Frame %.1f ms | %.1f FPS",(double)v->frame_ns/1e6,fps);profile_line(&overlay,&v->profile,0,stats);
  snprintf(stats,sizeof stats,"CPU paint %.2f ms | scan/NS %.2f ms",(double)v->paint_ns/1e6,(double)v->scan_ns/1e6);profile_line(&overlay,&v->profile,1,stats);

#ifdef PLZ_GPU_RENDERER
  PlzGpuTiming timing=plz_gpu_window_timing(v->gpu);if(timing.valid)snprintf(stats,sizeof stats,"Present %.2f ms | GPU %.2f ms",(double)v->present_ns/1e6,(double)timing.elapsed_ns/1e6);else snprintf(stats,sizeof stats,"Present %.2f ms | GPU %s",(double)v->present_ns/1e6,timing.supported?"pending":"N/A");
#else
  snprintf(stats,sizeof stats,"Present %.2f ms | GPU timer N/A",(double)v->present_ns/1e6);
#endif
 profile_line(&overlay,&v->profile,2,stats);
  PlzScanStats scan_stats=plz_session_scan_stats(s);snprintf(stats,sizeof stats,"SD visited %" PRIu64 " | metadata hits %" PRIu64,scan_stats.visited,scan_stats.metadata_cache_hits);profile_line(&overlay,&v->profile,3,stats);
  char soc[20],pcb[20],skin[20],battery_temp[20];plz_status_temperature_text(&v->system_status.temperature[PLZ_TEMP_SOC],soc,sizeof soc);plz_status_temperature_text(&v->system_status.temperature[PLZ_TEMP_PCB],pcb,sizeof pcb);plz_status_temperature_text(&v->system_status.temperature[PLZ_TEMP_SKIN],skin,sizeof skin);plz_status_temperature_text(&v->system_status.temperature[PLZ_TEMP_BATTERY],battery_temp,sizeof battery_temp);
  snprintf(stats,sizeof stats,"SoC sensor %s | PCB sensor %s",soc,pcb);profile_line(&overlay,&v->profile,4,stats);
  snprintf(stats,sizeof stats,"Skin %s | Battery %s",skin,battery_temp);profile_line(&overlay,&v->profile,5,stats);
  PlzCpuMetrics m=plz_cpu_meter_read(v->cpu_meter);char cores[4][20];for(unsigned i=0;i<4;i++){if(m.valid[i])snprintf(cores[i],sizeof cores[i],"%u.%u%%",m.percent_tenths[i]/10,m.percent_tenths[i]%10);else snprintf(cores[i],sizeof cores[i],"N/A");}snprintf(stats,sizeof stats,"System CPU 0:%s 1:%s 2:%s 3:%s",cores[0],cores[1],cores[2],cores[3]);profile_line(&overlay,&v->profile,6,stats);
 }
 if(v->recovery)label(&overlay,12,2,680,30,16,0x337ce5,"RECOVERY: B / + Exit");
 if(!main_screen(v)&&(v->contact.down||(v->contact.released&&scene_now/1000000>=v->contact.ended&&scene_now/1000000-v->contact.ended<160)))plz_pointer_feedback_paint(&overlay,NULL,SIZE_MAX,v->contact.x,v->contact.y,v->contact.down,plz_theme_color(v->appearance.style,&effective,PLZ_ACCENT));
 if(v->pointer_event.active&&(v->pointer_event.source==PLZ_POINTER_USB||v->pointer_event.source==PLZ_POINTER_JOYCON)){
  int x=0,y=0;if(plz_pointer_map(v->pointer_event.x,v->pointer_event.y,frame_width,frame_height,&x,&y)){
   overlay.rect(overlay.ctx,(PlzRect){x-6,y-6,13,13},6,0x101622);overlay.rect(overlay.ctx,(PlzRect){x-3,y-3,7,7},3,0xffffff);
  }
 }

#ifdef PLZ_GPU_RENDERER
 v->gpu_stats=plz_gpu_end(gpu);return !v->gpu_stats.error;
#else
 plz_raster_finish_menu(&full);return true;
#endif
}
static void startup_observe(View*v,PlzDiagMetric metric,uint64_t start,uint64_t now){
 if(v&&!v->recovery&&now>=start&&!plz_diagnostics_get(&v->diagnostics,metric).known)
  (void)plz_diagnostics_set(&v->diagnostics,metric,true,(now-start)/1000);
}
int main(void){
 const uint64_t startup_begin=armTicksToNs(armGetSystemTick());
 /* The reviewed SDK requires the default window and a linear shadow
  * framebuffer for Switch 2. Never create an unverified second display. */
#ifdef PLZ_GPU_RENDERER
 PlzGpuWindow*gpu=plz_gpu_window_open(&frame_width,&frame_height);if(!gpu)return 2;
#else
 Framebuffer framebuffer={0};NWindow*window=nwindowGetDefault();
 if(!window)return 1;
 Result rc=framebufferCreate(&framebuffer,window,frame_width,frame_height,PIXEL_FORMAT_RGBA_8888,2);
 if(R_FAILED(rc)&&frame_width>1280){frame_width=1280;frame_height=720;rc=framebufferCreate(&framebuffer,window,frame_width,frame_height,PIXEL_FORMAT_RGBA_8888,2);}
 if(R_FAILED(rc))return 2;
 rc=framebufferMakeLinear(&framebuffer);
 if(R_FAILED(rc)&&frame_width>1280){framebufferClose(&framebuffer);frame_width=1280;frame_height=720;rc=framebufferCreate(&framebuffer,window,frame_width,frame_height,PIXEL_FORMAT_RGBA_8888,2);if(R_FAILED(rc))return 2;rc=framebufferMakeLinear(&framebuffer);}
 if(R_FAILED(rc)){framebufferClose(&framebuffer);return 3;}
#endif
 PadState pad;padConfigureInput(1,HidNpadStyleSet_NpadStandard);padInitializeDefault(&pad);padUpdate(&pad);
 const u64 recovery_buttons=HidNpadButton_L|HidNpadButton_R;
 bool recovery=(padGetButtons(&pad)&recovery_buttons)==recovery_buttons;
 bool dir_ok=!recovery&&ensure_directory(CONFIG_ROOT)&&ensure_directory(CONFIG_DIR);
 PlzSession*s=plz_session_new_mode("sdmc:/",CONFIG_DIR,PLZ_LIBRARY_MAX,recovery);
 View*v=calloc(1,sizeof *v);int result=0;
 if(v){v->recovery=recovery;v->config_writable=dir_ok;v->placement=plz_home_placement_new();v->brerun_links=plz_brerun_associations_new();v->icons=plz_icon_cache_new();v->visual=calloc(PLZ_HOME_SLOT_MAX,sizeof *v->visual);v->entry=calloc(PLZ_HOME_SLOT_MAX,sizeof *v->entry);v->folder_summary=calloc(PLZ_HOME_SLOT_MAX,sizeof *v->folder_summary);}

#ifdef PLZ_GPU_RENDERER
 if(v){v->gpu=gpu;plz_icon_cache_observe(v->icons,gpu_icon_observe,plz_gpu_window_paint(gpu));}
#endif
 if(!v||!v->visual||!v->entry||!v->folder_summary||!s){result=4;goto cleanup;}
 plz_diagnostics_init(&v->diagnostics);if(!recovery)(void)plz_diagnostics_set(&v->diagnostics,PLZ_DIAG_STARTUP_CACHED_ROWS,true,plz_entry_count(plz_session_library(s)));(void)plz_diagnostics_resolution(&v->diagnostics,true,frame_width,frame_height);plz_card_init(&v->cartridge);if(dir_ok)(void)plz_card_load(CONFIG_DIR,&v->cartridge);if(dir_ok&&v->placement)(void)plz_home_placement_load(v->placement,CONFIG_DIR);
 if(dir_ok&&!recovery&&v->brerun_links){PlzConfigResult br=plz_brerun_associations_load(v->brerun_links,CONFIG_DIR);v->brerun_links_writable=br==PLZ_CONFIG_OK||br==PLZ_CONFIG_BACKUP||br==PLZ_CONFIG_MISSING;}
 plz_direct_drag_init(&v->direct_drag);plz_home_toolbar_defaults(&v->toolbar);v->toolbar_dirty=true;if(dir_ok&&!recovery){PlzConfigResult tr=plz_home_toolbar_load(&v->toolbar,CONFIG_DIR);v->toolbar_writable=tr==PLZ_CONFIG_OK||tr==PLZ_CONFIG_BACKUP||tr==PLZ_CONFIG_MISSING;}
 if(!recovery)v->virtual_org=plz_virtual_org_defaults();
 if(dir_ok&&!recovery){PlzConfigResult pr=plz_virtual_org_load(CONFIG_DIR,&v->virtual_org);v->virtual_pin_writable=pr==PLZ_CONFIG_OK||pr==PLZ_CONFIG_BACKUP||pr==PLZ_CONFIG_MISSING;}
 plz_appearance_defaults(&v->appearance);plz_library_view_init(&v->library_view);v->library_view.sort=plz_library_sort_mode(plz_session_library(s));if(v->library_view.sort==PLZ_SORT_NAME_ASC)v->library_view.sort=PLZ_SORT_CATEGORY;plz_library_view_select(&v->library_view,plz_session_library(s),PLZ_VIEW_HOME,0);plz_library_view_init(&v->search.prior);v->search.prior.kind=PLZ_VIEW_HOME;if(dir_ok&&plz_navigation_load(CONFIG_DIR,&v->nav_saved)==PLZ_NAV_OK)v->nav_pending=true;v->home_focus_pending=!v->recovery&&!v->nav_pending&&!v->virtual_org.home;plz_update_init(&v->updates);
 if(dir_ok){(void)plz_wallpaper_choices_load(CONFIG_DIR,&v->wallpaper_choices);PlzAppearanceResult a=plz_appearance_load(&v->appearance,CONFIG_DIR);if(a!=PLZ_APPEAR_MISSING&&a!=PLZ_APPEAR_OK)snprintf(v->notice,sizeof v->notice,"%s",save_status(a));}
 plz_layout_defaults(&v->layout);if(dir_ok)(void)plz_layout_load(CONFIG_DIR,&v->layout);
 v->accessibility=plz_accessibility_defaults();v->controls=plz_controls_defaults();if(dir_ok){(void)plz_accessibility_load(CONFIG_DIR,&v->accessibility);(void)plz_controls_load(CONFIG_DIR,&v->controls);(void)plz_tutorial_load(CONFIG_DIR,&v->tutorial_pref);if(plz_tutorial_should_offer(&v->tutorial_pref))plz_tutorial_open(&v->tutorial,true);}
 v->audio_pref=v->audio_saved=plz_audio_pref_defaults();if(dir_ok&&plz_audio_pref_load(CONFIG_DIR,&v->audio_pref)==PLZ_AUDIO_PREF_OK)v->audio_saved=v->audio_pref;
 v->profile=plz_overlay_defaults();if(dir_ok&&!recovery)(void)plz_overlay_load(CONFIG_DIR,&v->profile);v->show_profile=v->profile.enabled;
 PlzInstalledProvider provider={0};if(!recovery)v->ns=plz_installed_ns_open(&provider);plz_installed_init(&v->installed,v->ns?&provider:NULL);
 entries(v,s);
 if(!recovery)plz_pointer_device_open(&v->pointer,frame_width,frame_height);
 else snprintf(v->notice,sizeof v->notice,"Read-only recovery: preferences and optional services bypassed");
 bool first=true;unsigned startup_stage=0;
 while(appletMainLoop()){
  bool home_observe=false,home_event=false,home_dock=false;size_t home_selected=0;unsigned home_dock_selected=0;PlzViewKind home_kind=PLZ_VIEW_HOME;uint32_t home_folder=0;
  if(!first)padUpdate(&pad);
  u64 keys=first&&recovery?0:padGetButtonsDown(&pad);first=false;
  
  if(!v->hot_reload&&!v->reload_confirm){
  uint64_t scan_start=armTicksToNs(armGetSystemTick());
  if(plz_session_scan_state(s)==PLZ_SCAN_ACTIVE){PlzScanScope scan_scope=plz_session_scan_scope(s);plz_session_tick(s,16);
   if(scan_scope==PLZ_SCAN_SCOPE_SELECTED&&plz_session_scan_state(s)!=PLZ_SCAN_ACTIVE){
    const char*path=plz_session_selected_nro_path(s);const PlzEntry*e=path?plz_entry_find(plz_session_library(s),path):NULL;
    if(e)(void)plz_icon_cache_reload_entry(v->icons,e);
    if(dir_ok&&plz_session_discovery_dirty(s))(void)plz_session_save(s);
    entries(v,s);
   }
  }
  if(!recovery){if(startup_stage>=2){plz_system_tick(&v->system_device,&v->system_status);if(v->show_profile)plz_system_temperature_tick(&v->system_device,&v->system_status);}plz_installed_tick(&v->installed,plz_session_library(s));}
  if(v->last_candidates!=plz_session_scan_stats(s).candidates||v->last_installed_revision!=v->installed.revision){
   uint64_t now=armTicksToNs(armGetSystemTick());
   if(!v->count||!v->last_entries_tick||now-v->last_entries_tick>=80000000u||plz_session_scan_state(s)!=PLZ_SCAN_ACTIVE)entries(v,s);
  }
  if(!recovery&&!plz_diagnostics_get(&v->diagnostics,PLZ_DIAG_STARTUP_QUICK_COMPLETE_US).known&&plz_session_startup_quick_complete(s))startup_observe(v,PLZ_DIAG_STARTUP_QUICK_COMPLETE_US,startup_begin,armTicksToNs(armGetSystemTick()));
  if(!recovery&&!v->background_attempted&&plz_session_scan_scope(s)==PLZ_SCAN_SCOPE_QUICK&&plz_session_scan_state(s)==PLZ_SCAN_DONE){v->background_attempted=true;(void)plz_session_background_refresh(s);}
  if(v->browser){if(v->fileops&&plz_fileops_panel_stage(v->fileops)!=PLZ_FOP_CLOSED)plz_fileops_panel_tick(v->fileops);else plz_file_browser_tick(v->browser,16);}
  if(v->browser&&!v->browser_virtual&&plz_file_browser_info(v->browser)){char path[PLZ_PATH_CAP];
   if(plz_file_browser_info_path(v->browser,path,sizeof path)){
    PlzScanReason policy=plz_scan_nro_selected_policy(path);
    if(policy==PLZ_SCAN_REASON_INVALID_PATH)plz_file_browser_discovery(v->browser,"",false);
    else if(policy!=PLZ_SCAN_REASON_ACCEPTED){char detail[160];snprintf(detail,sizeof detail,"Discovery: %s",plz_scan_reason_name(policy));plz_file_browser_discovery(v->browser,detail,false);}
    else if(recovery)plz_file_browser_discovery(v->browser,"NRO refresh unavailable in read-only recovery.",false);
    else if(plz_session_scan_state(s)==PLZ_SCAN_ACTIVE)plz_file_browser_discovery(v->browser,"Library scan running; wait before selected refresh.",false);
    else{char detail[160];const PlzEntry*e=plz_entry_find(plz_session_library(s),path);snprintf(detail,sizeof detail,"%s: %s%s",e?"Library entry":"Discovery",plz_scan_reason_name(plz_session_scan_reason(s,path)),e&&plz_session_discovery_dirty(s)?" (changes not saved)":"");plz_file_browser_discovery(v->browser,detail,true);}
   }
  }
  card_tick(v,dir_ok);
  v->scan_ns=armTicksToNs(armGetSystemTick())-scan_start;
  if(v->placement_dirty&&plz_session_scan_state(s)!=PLZ_SCAN_ACTIVE&&v->config_writable&&armTicksToNs(armGetSystemTick())-v->placement_save_tick>=1000000000u)(void)placement_save(v);
  if(!recovery&&dir_ok&&!keys&&plz_session_scan_state(s)!=PLZ_SCAN_ACTIVE&&plz_session_discovery_dirty(s)&&armTicksToNs(armGetSystemTick())-v->discovery_save_tick>=2000000000u){v->discovery_save_tick=armTicksToNs(armGetSystemTick());(void)plz_session_save(s);}

  home_observe=!recovery&&!plz_diagnostics_get(&v->diagnostics,PLZ_DIAG_STARTUP_HOME_ACTION_US).known&&v->last_visual_valid&&main_screen(v)&&v->library_view.kind==PLZ_VIEW_HOME;
  if(home_observe){home_dock=v->dock_focus;home_dock_selected=v->dock_selected;home_selected=v->selected;home_kind=v->library_view.kind;home_folder=v->library_view.folder;}
  v->pointer_event=plz_pointer_device_poll(&v->pointer,&pad);home_event=keys||v->pointer_event.left||v->pointer_event.right||v->pointer_event.wheel;contact_update(v,s,keys);if(v->pointer_event.moved)v->home_focus_pending=false;
  if(!v->history.active&&!v->browser_virtual&&v->pointer_event.source==PLZ_POINTER_JOYCON&&v->pointer_event.active)keys&=~(HidNpadButton_L|HidNpadButton_R|HidNpadButton_ZL|HidNpadButton_ZR|HidNpadButton_AnyLeft|HidNpadButton_AnyRight|HidNpadButton_AnyUp|HidNpadButton_AnyDown);
  if(v->show_controller_status&&v->controller_view.testing){
   /* Do not interpret individual test buttons as navigation. The only pad
    * escape is an explicit simultaneous Plus+Minus chord. */
   const u64 exit_chord=HidNpadButton_Plus|HidNpadButton_Minus;
   keys=(padGetButtons(&pad)&exit_chord)==exit_chord?HidNpadButton_B:v->pointer_event.source==PLZ_POINTER_JOYCON?0:handle_pointer(v,s,&v->pointer_event);
   if(keys!=HidNpadButton_B)keys=0;
  }else{
  keys=navigation_repeat(v,keys,padGetButtons(&pad),armTicksToNs(armGetSystemTick()));
  if(direct_input(v,s,keys,padGetButtons(&pad),&keys)){v->nav_pending=false;v->home_focus_pending=false;}
  else if(keys){v->nav_pending=false;v->home_focus_pending=false;plz_pointer_reset(&v->pointer_click);if(main_screen(v)&&!recovery)keys=canonical_main(v,keys);else if(!((v->show_rom||(v->browser_virtual&&v->browser))&&keys==HidNpadButton_StickR))keys=canonical_modal(keys);}
  else{if(v->pointer_event.left||v->pointer_event.right||v->pointer_event.wheel){v->nav_pending=false;v->home_focus_pending=false;}keys=handle_pointer(v,s,&v->pointer_event);}
  }
  }
  bool exit_requested=handle(v,s,keys,dir_ok);
  if(!main_screen(v))v->pointer_options=false;
  uint64_t input_end=armTicksToNs(armGetSystemTick());
  startup_observe(v,PLZ_DIAG_STARTUP_INPUT_CYCLE_US,startup_begin,input_end);
  if(keys)startup_observe(v,PLZ_DIAG_STARTUP_BUTTON_DISPATCH_US,startup_begin,input_end);
  if(home_observe&&home_event&&(!main_screen(v)||home_kind!=v->library_view.kind||home_folder!=v->library_view.folder||home_dock!=v->dock_focus||home_selected!=v->selected||(home_dock&&home_dock_selected!=v->dock_selected)))startup_observe(v,PLZ_DIAG_STARTUP_HOME_ACTION_US,startup_begin,input_end);
  if(exit_requested)break;
  artwork_audit_tick(v,s);
  if(v->show_controller_status){plz_controller_status_tick(&v->controllers,armTicksToNs(armGetSystemTick()),false);plz_controller_view_sample(&v->controller_view);}
  if(rom_tick(v,s,dir_ok))break;
  if(v->release_check&&plz_release_transport_tick(v->release_check,&v->updates)){release_stop(v);snprintf(v->notice,sizeof v->notice,"Release check complete; inspect each result");}

#ifdef PLZ_GPU_RENDERER
  uint32_t stride=0;void*pix=NULL;
#else
  uint32_t stride=0;void*pix=framebufferBegin(&framebuffer,&stride);
  if(!pix){result=5;break;}
#endif
  uint64_t paint_start=armTicksToNs(armGetSystemTick());
  #ifdef PLZ_GPU_RENDERER
  plz_gpu_window_timer_begin(gpu,v->show_profile&&!v->recovery);
#endif
  bool ok=frame(pix,stride,v,s);
#ifdef PLZ_GPU_RENDERER
  plz_gpu_window_timer_end(gpu);
#endif
  uint64_t before_present=armTicksToNs(armGetSystemTick());v->paint_ns=before_present-paint_start;

#ifdef PLZ_GPU_RENDERER
  if(ok&&!plz_gpu_window_present(gpu))ok=false;
#else
  framebufferEnd(&framebuffer); /* every successful Begin has one End */
#endif
  uint64_t end_tick=armTicksToNs(armGetSystemTick());v->present_ns=end_tick-before_present;
  bool interval_valid=v->previous_frame_tick&&end_tick>v->previous_frame_tick;
  if(interval_valid)v->frame_ns=end_tick-v->previous_frame_tick;
  v->previous_frame_tick=end_tick;
  if(!v->recovery&&ok){if(interval_valid)(void)plz_diagnostics_timing_add(&v->diagnostics,PLZ_DIAG_FRAME,v->frame_ns/1000);(void)plz_diagnostics_timing_add(&v->diagnostics,PLZ_DIAG_PAINT,v->paint_ns/1000);(void)plz_diagnostics_timing_add(&v->diagnostics,PLZ_DIAG_SCAN,v->scan_ns/1000);(void)plz_diagnostics_timing_add(&v->diagnostics,PLZ_DIAG_PRESENT,v->present_ns/1000);}if(!v->diag_tick||end_tick-v->diag_tick>=1000000000u){v->diag_tick=end_tick;diagnostic_counts(v,s);}
  if(!ok){result=6;break;}
  startup_observe(v,PLZ_DIAG_STARTUP_FIRST_PRESENT_US,startup_begin,end_tick);
  if(!plz_diagnostics_get(&v->diagnostics,PLZ_DIAG_STARTUP_NONEMPTY_PRESENT_US).known&&main_screen(v)&&v->library_view.kind==PLZ_VIEW_HOME){
   const PlzMenuLayout*shown=v->last_visual_valid?&v->last_visual_layout:NULL;
   if(shown&&shown->start<=v->count&&shown->visible<=v->count-shown->start)
    for(unsigned i=0;i<shown->visible;i++)if(v->entry[shown->start+i]){startup_observe(v,PLZ_DIAG_STARTUP_NONEMPTY_PRESENT_US,startup_begin,end_tick);break;}
  }
  /* Core controller, installed-title guard and cached Home remain usable.
   * Start only one optional group per successful presentation; no waits or
   * optional initialization before the first rendered frame. */
  if(!recovery&&!v->hot_reload&&!v->reload_confirm){
   if(startup_stage==0){if(!v->icon_worker)v->icon_worker=icon_worker_open();
#ifndef PLZ_GPU_RENDERER
    if(!v->raster_worker)v->raster_worker=plz_raster_worker_open();
#endif
    background_reload(v);++startup_stage;}
   else if(startup_stage==1){plz_system_open(&v->system_device);plz_system_storage(&v->system_device,&v->system_status);audio_resume(v);plz_audio_device_event(v->audio,v->appearance.style,PLZ_AUDIO_STARTUP);++startup_stage;}
   else if(startup_stage==2){if(v->show_profile&&!v->cpu_meter){v->cpu_meter=plz_cpu_meter_open();plz_cpu_meter_enable(v->cpu_meter,true);}++startup_stage;}
  }
 }
 cleanup:
#ifdef PLZ_FTP_NATIVE
 if(v&&v->transfer_worker){plz_native_ftp_free(v->transfer_worker);v->transfer_worker=NULL;}
#endif
 if(v){plz_history_view_dispose(&v->history);plz_local_update_close(&v->local_update);plz_steam_view_close(&v->steam_library);plz_runtime_worker_close(v->runtime_worker);plz_rom_screen_close(v->rom_screen);plz_store_view_close(&v->store);stream_close(v);plz_cpu_meter_close(v->cpu_meter);if(v->fileops)(void)plz_fileops_panel_free(v->fileops);if(v->plugins)(void)plz_plugins_close(v->plugins);plz_raster_worker_close(v->raster_worker);if(v->hot_reload){if(plz_hot_reload_must_exit(plz_hot_reload_poll(v->hot_reload)))__nx_applet_exit_mode=1;plz_hot_reload_close(v->hot_reload);v->hot_reload=NULL;}plz_pointer_device_close(&v->pointer);plz_file_browser_close(v->browser);audio_suspend(v);plz_album_worker_close(v->album_worker);v->album_worker=NULL;release_stop(v);icon_worker_close(v->icon_worker);plz_installed_ns_close(v->ns);plz_system_close(&v->system_device);plz_icon_cache_free(v->icons);background_stop(v);free(v->visual);free(v->entry);free(v->folder_summary);if(v->placement_dirty)(void)placement_save(v);plz_home_placement_free(v->placement);plz_brerun_associations_free(v->brerun_links);free(v);}
 plz_session_free(s);

#ifdef PLZ_GPU_RENDERER
 plz_gpu_window_close(gpu);
#else
 framebufferClose(&framebuffer);
#endif
 return result;
}
