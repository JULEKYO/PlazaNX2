/* SPDX-License-Identifier: ISC
 * Clean rewrite native graphics binding. Standalone diagnostic, not HBMenu. */
#include <switch.h>
#ifndef __SWITCH2__
#error "Official Switch 2 libounce required"
#endif
#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include "session.h"
#include "library_view.h"
#include "launch.h"
#include "appearance.h"
#include "raster.h"
#include "update_view.h"
#include "release_transport.h"
#include "organization_view.h"
#include "installed_ns.h"
#include "system_switch2.h"
#include "system_view.h"
#include "icon_cache.h"
#include "icon_override.h"
#include "audio_view.h"
#include "preferences.h"
#include "layout_config.h"
#include "pointer_switch2.h"
#include "hot_reload_switch2.h"
#include "background.h"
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
 Thread thread;Mutex lock;bool stop,pending,busy,ready,allow_source;
 PlzIconJob job,finished;PlzIcon decoded;unsigned char input[256u*1024u];
} IconWorker;
static void icon_worker_main(void*arg){
 IconWorker*w=arg;PlzInstalledNs*ns=NULL;bool ns_attempted=false;
 for(;;){
  mutexLock(&w->lock);bool stop=w->stop,pending=w->pending,allow=w->allow_source;PlzIconJob job=w->job;
  if(pending)w->pending=false;
  mutexUnlock(&w->lock);
  if(stop)break;
  if(!pending){svcSleepThread(2000000);continue;}
  w->decoded.w=w->decoded.h=0;size_t n=0;
  bool valid=plz_icon_override_read(CONFIG_ROOT,&job.entry,w->input,sizeof w->input,&n)&&plz_icon_decode(w->input,n,&w->decoded);
  if(!valid&&allow&&job.entry.icon_available){
   n=0;bool loaded=false;
   if(job.entry.kind==PLZ_HOME_BREW)loaded=plz_scan_read_nro_icon("sdmc:/",job.entry.path,w->input,sizeof w->input,&n);
   else if(job.entry.kind==PLZ_NUP_INVENTORY)loaded=plz_scan_read_nup_icon("sdmc:/",job.entry.path,w->input,sizeof w->input,&n);
   else if(job.entry.kind==PLZ_INSTALLED_TITLE){uint64_t id=0;if(!ns_attempted){ns=plz_installed_ns_open_icons();ns_attempted=true;}if(ns&&plz_installed_id(job.entry.path,&id))(void)plz_installed_ns_decode_icon(ns,id,&w->decoded);}
   if(loaded)(void)plz_icon_decode(w->input,n,&w->decoded);
  }
  mutexLock(&w->lock);w->finished=job;w->ready=true;mutexUnlock(&w->lock);
 }
 plz_installed_ns_close(ns);
}
static IconWorker*icon_worker_open(void){
 IconWorker*w=calloc(1,sizeof*w);if(!w)return NULL;mutexInit(&w->lock);
 if(R_FAILED(threadCreate(&w->thread,icon_worker_main,w,NULL,0x10000,0x2d,-2))){free(w);return NULL;}
 if(R_FAILED(threadStart(&w->thread))){threadClose(&w->thread);free(w);return NULL;}return w;
}
static void icon_worker_close(IconWorker*w){if(!w)return;mutexLock(&w->lock);w->stop=true;w->pending=false;mutexUnlock(&w->lock);(void)threadWaitForExit(&w->thread);(void)threadClose(&w->thread);free(w);}
typedef struct {
 PlzVisualEntry *visual;
 const PlzEntry **entry;
 size_t count,selected;
 uint64_t last_candidates;
 size_t last_installed_revision;
 PlzInstalledCatalog installed;
 PlzInstalledNs*ns;
 PlzSystemDevice system_device;
 PlzSystemStatus system_status;
 PlzIconCache*icons;IconWorker*icon_worker;
 PlzBackground background;
 PlzPointerDevice pointer;PlzPointerClick pointer_click;PlzPointerEvent pointer_event;
 PlzAudioDevice*audio;PlzAudioPreferences audio_pref,audio_saved;
 bool show_audio,audio_from_settings;unsigned audio_selected;
 PlzLayoutSpec layout,layout_editing;size_t layout_selected;bool show_layout,layout_invalid;
 bool show_system,recovery,reload_confirm;PlzHotReload*hot_reload;
 PlzLibraryView library_view;
 PlzAppearance appearance,editing;
 PlzColorEditor editor;
 bool show_editor,show_settings,show_updates,show_library_picker,show_themes,theme_from_settings,editor_from_themes,layout_from_themes,dock_focus;unsigned dock_selected,picker_selected,theme_selected;
 unsigned settings_selected;
 PlzUpdateCenter updates;
 PlzOrganization organization;
 PlzReleaseTransport *release_check;
 bool update_network;
 char notice[128];
} View;
static void background_reload(View*v){
 static const char*dirs[]={"Wii","DS","3DS","WiiU","Switch","Switch2"};
 const char*roots[3]={v->layout.enabled&&!plz_layout_is_original_grid(&v->layout)?"Custom":NULL,dirs[v->appearance.style],NULL};
 const char*exts[]={"png","jpg","jpeg"};
 unsigned w=frame_width,h=frame_height;
 if((uint64_t)w*PLZ_VIEW_H>(uint64_t)h*PLZ_VIEW_W)w=h*PLZ_VIEW_W/PLZ_VIEW_H;else h=w*PLZ_VIEW_H/PLZ_VIEW_W;
 PlzBackground candidate={0};
 for(unsigned i=0;i<3;i++){
  if(i==0&&!roots[i])continue;
  for(unsigned j=0;j<3;j++){
   char path[160];
   if(roots[i])snprintf(path,sizeof path,CONFIG_ROOT "/themes/%s/background.%s",roots[i],exts[j]);
   else snprintf(path,sizeof path,CONFIG_ROOT "/background.%s",exts[j]);
   if(plz_background_load(&candidate,path,w,h)){plz_background_free(&v->background);v->background=candidate;return;}
  }
 }
 if(v->layout.enabled&&!plz_layout_is_original_grid(&v->layout)&&plz_background_load(&candidate,"sdmc:/config/plazanx2/wallpaper.jpg",w,h)){plz_background_free(&v->background);v->background=candidate;return;}
 plz_background_free(&v->background);
}
static bool ensure_directory(const char *path){
 struct stat s;
 if(mkdir(path,0777)!=0&&errno!=EEXIST)return false;
 return stat(path,&s)==0&&S_ISDIR(s.st_mode);
}
static const char*view_name(PlzViewKind k){
 switch(k){case PLZ_VIEW_HOME:return "Home";case PLZ_VIEW_ALL:return "All";case PLZ_VIEW_HOMEBREW:return "Homebrew";case PLZ_VIEW_GAMES:return "Games";case PLZ_VIEW_FAVOURITES:return "Favourites";case PLZ_VIEW_HIDDEN:return "Hidden";case PLZ_VIEW_FOLDERS:return "Folders";case PLZ_VIEW_FOLDER:return "Folder";case PLZ_VIEW_SWITCH1:return "Switch 1";case PLZ_VIEW_SWITCH2:return "Switch 2";case PLZ_VIEW_UNKNOWN_GAMES:return "Unknown games";default:return "All";}
}
static void entries(View*v,PlzSession*s){
 PlzLibrary*l=plz_session_library(s);
 plz_pointer_reset(&v->pointer_click);
 if(!plz_library_view_rebuild(&v->library_view,l))plz_library_view_select(&v->library_view,l,PLZ_VIEW_HOME,0);
 v->count=v->library_view.count;v->selected=v->library_view.selected;v->last_candidates=plz_session_scan_stats(s).candidates;v->last_installed_revision=v->installed.revision;
 for(size_t i=0;i<v->count;i++){
  const PlzEntry*e=plz_library_view_entry(&v->library_view,l,i);
  const PlzFolder*f=plz_library_view_folder(&v->library_view,l,i);
  v->entry[i]=e;
  if(f){v->visual[i]=(PlzVisualEntry){f->name,"Virtual folder",f->color?f->color:0xb38b42,plz_org_folder_symbol(f->icon),false,NULL,0,0,plz_library_folder_style(l)+1};continue;}
  if(!e){v->visual[i]=(PlzVisualEntry){"Unavailable","Unknown",0x555555,"?",false,NULL,0,0,0};continue;}
  bool hb=e->kind==PLZ_HOME_BREW;
  const char*kind=hb?"Homebrew NRO":e->kind==PLZ_INSTALLED_TITLE?(plz_installed_fresh(&v->installed,e->path)?(e->platform==PLZ_PLATFORM_SWITCH1?"Switch 1 system title":e->platform==PLZ_PLATFORM_SWITCH2?"Switch 2 system title":"System title"):"Cached system record"):e->content_only?"NUP content only":e->platform==PLZ_PLATFORM_SWITCH1?"Switch 1 inventory":e->platform==PLZ_PLATFORM_SWITCH2?"Switch 2 inventory":"Game inventory - unknown";
  v->visual[i]=(PlzVisualEntry){plz_entry_display_name(e),kind,hb?0x4879bb:0x556b78,hb?"HB":"G",e->favourite,NULL,0,0,0};
 }
}
static const char*save_status(PlzAppearanceResult r){
 switch(r){case PLZ_APPEAR_OK:return "Appearance saved";case PLZ_APPEAR_BACKUP:return "Appearance backup";case PLZ_APPEAR_MISSING:return "No appearance settings";case PLZ_APPEAR_INVALID:return "Appearance invalid: not overwritten";case PLZ_APPEAR_IO:return "Appearance I/O unavailable";}return "Appearance unknown";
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
static void organization_result(View*v,PlzSession*s,PlzOrgOutcome r,bool dir_ok){
 if(r==PLZ_ORG_CHANGED){
  PlzConfigResult saved=dir_ok?plz_session_save(s):PLZ_CONFIG_IO;
  snprintf(v->notice,sizeof v->notice,"%s",saved==PLZ_CONFIG_OK?"Library changes saved":"Library changed in memory - not saved");
  entries(v,s);
 }else if(r==PLZ_ORG_IMPORT_REQUESTED){size_t n=plz_session_import_hbmenu_favourites(s);PlzConfigResult saved=n&&dir_ok?plz_session_save(s):PLZ_CONFIG_IO;entries(v,s);snprintf(v->notice,sizeof v->notice,"Imported %zu favourite(s)%s",n,n&&saved!=PLZ_CONFIG_OK?" - not saved":"");
 }else if(r==PLZ_ORG_VIEW_CHANGED){PlzConfigResult saved=dir_ok?plz_session_save(s):PLZ_CONFIG_IO;entries(v,s);snprintf(v->notice,sizeof v->notice,"%s",saved==PLZ_CONFIG_OK?"Sort saved":"Sort changed in memory - not saved");}
}
static void audio_suspend(View*v){plz_audio_device_close(v->audio);v->audio=NULL;}
static void audio_resume(View*v){if(!v->recovery&&!v->audio)v->audio=plz_audio_device_open(v->appearance.style,v->audio_pref);}
static void reload_suspend(View*v,PlzSession*s){
 audio_suspend(v);release_stop(v);plz_session_stop_scan(s);icon_worker_close(v->icon_worker);v->icon_worker=NULL;plz_icon_cache_clear(v->icons);
 plz_pointer_device_close(&v->pointer);v->pointer_event=(PlzPointerEvent){0};plz_installed_ns_close(v->ns);v->ns=NULL;plz_installed_init(&v->installed,NULL);
 plz_system_close(&v->system_device);
}
static void reload_resume(View*v,PlzSession*s){
 PlzInstalledProvider provider={0};v->ns=plz_installed_ns_open(&provider);plz_installed_init(&v->installed,v->ns?&provider:NULL);
 plz_system_open(&v->system_device);plz_pointer_device_open(&v->pointer,frame_width,frame_height);
 audio_resume(v);if(!v->icon_worker)v->icon_worker=icon_worker_open();(void)plz_session_rescan(s);entries(v,s);
}
extern u32 __nx_applet_exit_mode;
static bool activate_dock(View*v,PlzSession*s,unsigned index);
static const PlzViewKind picker_views[]={PLZ_VIEW_HOME,PLZ_VIEW_ALL,PLZ_VIEW_HOMEBREW,PLZ_VIEW_GAMES,PLZ_VIEW_SWITCH1,PLZ_VIEW_SWITCH2,PLZ_VIEW_UNKNOWN_GAMES,PLZ_VIEW_FAVOURITES,PLZ_VIEW_FOLDERS,PLZ_VIEW_HIDDEN};
static void open_themes(View*v,bool from_settings){v->show_themes=true;v->theme_from_settings=from_settings;v->theme_selected=v->layout.enabled&&!plz_layout_is_original_grid(&v->layout)?7:v->appearance.style==PLZ_SWITCH_2?(plz_layout_is_original_grid(&v->layout)?1:0):(unsigned)v->appearance.style+2;}
static void apply_theme(View*v,bool dir_ok){
 unsigned i=v->theme_selected;PlzStyle st=i<2?PLZ_SWITCH_2:i==7?v->appearance.style:(PlzStyle)(i-2);
 PlzAppearance next=v->appearance;PlzLayoutSpec layout=v->layout;plz_appearance_style(&next,st);
 bool custom_missing=false;
 if(i==0){layout.enabled=false;}else if(i==1){plz_layout_original_grid(&layout);}else if(i==7){
  PlzLayoutSpec loaded;PlzLayoutResult r=plz_layout_read(CONFIG_ROOT "/themes/Custom/layout.cfg",&loaded);
  if(r==PLZ_LAYOUT_OK){layout=loaded;layout.enabled=true;}
  else{custom_missing=true;if(plz_layout_is_original_grid(&layout)||!layout.enabled)plz_layout_defaults(&layout);layout.enabled=true;}
 }else layout.enabled=false;
 bool saved=dir_ok&&plz_appearance_save(&next,CONFIG_DIR)==PLZ_APPEAR_OK&&plz_layout_save(CONFIG_DIR,&layout)==PLZ_LAYOUT_OK;
 v->appearance=next;v->layout=layout;v->show_themes=false;v->show_settings=v->theme_from_settings;v->dock_focus=false;v->dock_selected=0;
 plz_audio_device_music(v->audio,v->appearance.style,v->audio_pref);background_reload(v);snprintf(v->notice,sizeof v->notice,"%s",custom_missing?"Custom file absent/invalid - local layout used":saved?"Theme saved":"Theme applied - not saved");
}
static bool audio_save(View*v,bool dir_ok){
 PlzAudioPrefResult r=dir_ok?plz_audio_pref_save(CONFIG_DIR,v->audio_pref):PLZ_AUDIO_PREF_IO;
 if(r==PLZ_AUDIO_PREF_OK){v->audio_saved=v->audio_pref;snprintf(v->notice,sizeof v->notice,"Audio preferences saved");return true;}
 snprintf(v->notice,sizeof v->notice,"Audio settings not saved - check SD/config");return false;
}
static bool audio_dirty(View*v){return v->audio_pref.music!=v->audio_saved.music||v->audio_pref.sfx!=v->audio_saved.sfx||v->audio_pref.enabled!=v->audio_saved.enabled||v->audio_pref.homebrew_channel!=v->audio_saved.homebrew_channel;}
static bool handle(View*v,PlzSession*s,u64 keys,bool dir_ok){
 /* Analog stick directional presses behave exactly like the D-pad on
    every screen, not only the main library. */
 if(keys&HidNpadButton_AnyUp)keys|=HidNpadButton_Up;
 if(keys&HidNpadButton_AnyDown)keys|=HidNpadButton_Down;
 if(keys&HidNpadButton_AnyLeft)keys|=HidNpadButton_Left;
 if(keys&HidNpadButton_AnyRight)keys|=HidNpadButton_Right;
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
   v->reload_confirm=false;reload_suspend(v,s);v->hot_reload=plz_hot_reload_start();
   if(!v->hot_reload){reload_resume(v,s);snprintf(v->notice,sizeof v->notice,"Could not start Hot Reload");}
  }
  return false;
 }
 if(v->recovery){
  if(keys&(HidNpadButton_B|HidNpadButton_Plus))return true;
  keys&=HidNpadButton_A|HidNpadButton_AnyRight|HidNpadButton_AnyLeft|HidNpadButton_AnyUp|HidNpadButton_AnyDown|HidNpadButton_ZL|HidNpadButton_ZR;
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
  if(keys&HidNpadButton_Up)v->audio_selected=(v->audio_selected+3)%4;
  if(keys&HidNpadButton_Down)v->audio_selected=(v->audio_selected+1)%4;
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
 if(keys&HidNpadButton_B)plz_audio_device_event(v->audio,v->appearance.style,PLZ_AUDIO_BACK);
 else if(keys&HidNpadButton_A)plz_audio_device_event(v->audio,v->appearance.style,PLZ_AUDIO_CONFIRM);
 else if(keys&(HidNpadButton_ZL|HidNpadButton_ZR))plz_audio_device_event(v->audio,v->appearance.style,PLZ_AUDIO_PAGE);
 else if(keys&(HidNpadButton_AnyLeft|HidNpadButton_AnyRight|HidNpadButton_AnyUp|HidNpadButton_AnyDown))plz_audio_device_event(v->audio,v->appearance.style,PLZ_AUDIO_SELECT);

 if(v->show_system){
  if(keys&HidNpadButton_B){v->show_system=false;v->show_settings=true;return false;}
  if(keys&HidNpadButton_X)plz_system_storage(&v->system_device,&v->system_status);
  return false;
 }
 if(v->organization.stage!=PLZ_ORG_CLOSED){
  PlzLibrary*l=plz_session_library(s);
  if(keys&HidNpadButton_B){plz_org_cancel(&v->organization);return false;}
  if(keys&HidNpadButton_X)plz_org_backspace(&v->organization);
  if(keys&HidNpadButton_Plus){organization_result(v,s,plz_org_finish_name(&v->organization,&v->library_view,l),dir_ok);return false;}
  int dx=!!(keys&HidNpadButton_AnyRight)-!!(keys&HidNpadButton_AnyLeft);
  int dy=!!(keys&HidNpadButton_AnyDown)-!!(keys&HidNpadButton_AnyUp);
  if(dx||dy)plz_org_move(&v->organization,l,dx,dy);
  if(keys&HidNpadButton_A)organization_result(v,s,plz_org_accept(&v->organization,&v->library_view,l),dir_ok);
  return false;
 }
 if(v->show_updates){
  if(keys&HidNpadButton_B){if(v->release_check){release_stop(v);for(unsigned i=0;i<PLZ_UPDATE_COUNT;i++)if(v->updates.row[i].status==PLZ_UPDATE_CHECKING)plz_update_error(&v->updates,(PlzUpdateComponent)i);}v->show_updates=false;v->show_settings=true;return false;}
  if(keys&HidNpadButton_X){release_begin(v);return false;}
  if(keys&HidNpadButton_Up)plz_update_move(&v->updates,-1);
  if(keys&HidNpadButton_Down)plz_update_move(&v->updates,1);
  if(keys&HidNpadButton_A){
   if(v->updates.selected==PLZ_UPDATE_KAIHEN){v->reload_confirm=true;return false;}
   const char*path=plz_update_handoff_path((PlzUpdateComponent)v->updates.selected);
   if(path){
    /* Delegate only to an existing, freshly recognized ordinary NRO.
       No special arguments, firmware writes, force-reload or auto update. */
    const PlzLoader loader={loader_available,loader_set_next,NULL};
    audio_suspend(v);
    PlzLaunchResult r=plz_launch_homebrew(s,path,&loader);
    if(r==PLZ_LAUNCH_READY){(void)plz_entry_record_launch(plz_session_library(s),path);if(dir_ok)(void)plz_session_save(s);return true;}
    audio_resume(v);
    snprintf(v->notice,sizeof v->notice,"Existing BreRun unavailable; use its official updater");
   }else snprintf(v->notice,sizeof v->notice,"Official release source shown; automatic installation unavailable");
  }
  return false;
 }
 if(v->show_library_picker){
  if(keys&HidNpadButton_B){v->show_library_picker=false;return false;}
  unsigned n=sizeof picker_views/sizeof picker_views[0]+1;
  if(keys&HidNpadButton_Up)v->picker_selected=(v->picker_selected+n-1)%n;
  if(keys&HidNpadButton_Down)v->picker_selected=(v->picker_selected+1)%n;
  if(keys&HidNpadButton_A){v->show_library_picker=false;v->dock_focus=false;if(v->picker_selected==n-1){size_t imported=plz_session_import_hbmenu_favourites(s);if(imported&&dir_ok)(void)plz_session_save(s);snprintf(v->notice,sizeof v->notice,"Imported %zu HBMenu favourites",imported);plz_library_view_select(&v->library_view,plz_session_library(s),PLZ_VIEW_FAVOURITES,0);}else plz_library_view_select(&v->library_view,plz_session_library(s),picker_views[v->picker_selected],0);entries(v,s);}
  return false;
 }
 if(v->show_themes){
  if(keys&HidNpadButton_B){v->show_themes=false;v->show_settings=v->theme_from_settings;return false;}
  if(keys&HidNpadButton_Up)v->theme_selected=(v->theme_selected+7)%8;
  if(keys&HidNpadButton_Down)v->theme_selected=(v->theme_selected+1)%8;
  if(keys&HidNpadButton_A){apply_theme(v,dir_ok);return false;}
  if(keys&HidNpadButton_X){v->show_themes=false;v->editor_from_themes=true;v->editing=v->appearance;plz_color_editor_start(&v->editor);v->show_editor=true;}
  if(keys&HidNpadButton_Y){v->show_themes=false;v->layout_from_themes=true;v->layout_editing=v->layout;v->show_layout=true;v->layout_selected=0;v->layout_invalid=false;}
  return false;
 }
 if(v->show_settings){
  if(keys&HidNpadButton_B){v->show_settings=false;return false;}
  if(keys&HidNpadButton_Up)v->settings_selected=(v->settings_selected+7)%8;
  if(keys&HidNpadButton_Down)v->settings_selected=(v->settings_selected+1)%8;
  if(keys&HidNpadButton_A){
   v->show_settings=false;
   if(v->settings_selected==1)v->show_updates=true;
   else if(v->settings_selected==2){v->show_audio=true;v->audio_from_settings=true;v->audio_selected=0;v->notice[0]=0;}
   else if(v->settings_selected==3){(void)plz_session_rescan(s);plz_icon_cache_clear(v->icons);background_reload(v);PlzInstalledProvider provider=v->installed.provider;plz_installed_init(&v->installed,&provider);v->library_view.selected=0;entries(v,s);}
   else if(v->settings_selected==4){v->show_system=true;plz_system_storage(&v->system_device,&v->system_status);}
   else if(v->settings_selected==5){v->layout_from_themes=false;v->layout_editing=v->layout;v->show_layout=true;v->layout_selected=0;v->layout_invalid=false;}
   else if(v->settings_selected==6){v->reload_confirm=true;v->show_settings=true;}
   else if(v->settings_selected==7){__nx_applet_exit_mode=0;return true;}
   else open_themes(v,true);
  }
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
 if(keys&HidNpadButton_B){
  if(v->dock_focus){v->dock_focus=false;return false;}
  if(v->library_view.kind!=PLZ_VIEW_HOME){PlzViewKind back=(v->library_view.kind==PLZ_VIEW_FOLDER||v->library_view.generated_folder)&&!v->library_view.home_origin?PLZ_VIEW_FOLDERS:PLZ_VIEW_HOME;plz_library_view_select(&v->library_view,l,back,0);entries(v,s);}
  return false;
 }
 if((keys&HidNpadButton_X)&&v->count&&v->entry[v->selected]){
  PlzResult r=plz_library_view_toggle_favourite(&v->library_view,l);
  if(r==PLZ_OK){
   PlzConfigResult saved=dir_ok?plz_session_save(s):PLZ_CONFIG_IO;
   snprintf(v->notice,sizeof v->notice,"%s",saved==PLZ_CONFIG_OK?"Favourite saved":"Favourite changed in memory - not saved");
  }
  entries(v,s);return false;
 }
 if(keys&HidNpadButton_Plus){v->show_settings=true;v->settings_selected=0;return false;}
 if(keys&(HidNpadButton_Y|HidNpadButton_Minus)){plz_org_open(&v->organization,&v->library_view,l);return false;}
 PlzStyle previous_style=v->appearance.style;
 if(keys&HidNpadButton_L)plz_appearance_style(&v->appearance,(PlzStyle)((v->appearance.style+PLZ_STYLE_COUNT-1)%PLZ_STYLE_COUNT));
 if(keys&HidNpadButton_R)plz_appearance_style(&v->appearance,(PlzStyle)((v->appearance.style+1)%PLZ_STYLE_COUNT));
 if(previous_style!=v->appearance.style){v->dock_focus=false;PlzAppearanceResult r=dir_ok?plz_appearance_save(&v->appearance,CONFIG_DIR):PLZ_APPEAR_IO;snprintf(v->notice,sizeof v->notice,"%s",save_status(r));plz_audio_device_music(v->audio,v->appearance.style,v->audio_pref);background_reload(v);}
 
 int dx=!!(keys&HidNpadButton_AnyRight)-!!(keys&HidNpadButton_AnyLeft);
 int dy=!!(keys&HidNpadButton_AnyDown)-!!(keys&HidNpadButton_AnyUp);
 int p=!!(keys&HidNpadButton_ZR)-!!(keys&HidNpadButton_ZL);
 if((!v->layout.enabled||plz_layout_is_original_grid(&v->layout))&&plz_dock_count(v->appearance.style)){
  unsigned n=plz_dock_count(v->appearance.style);PlzMenuLayout menu;
  if(v->dock_focus){
   if(dy<0){v->dock_focus=false;return false;}
   if(dx)v->dock_selected=(v->dock_selected+(dx<0?n-1:1))%n;
   if(keys&HidNpadButton_A){(void)activate_dock(v,s,v->dock_selected);return false;}
   if(dx||dy)return false;
  }else if(dy>0&&(!v->count||(plz_menu_layout_config(v->appearance.style,v->count,v->selected,&v->layout,&menu)&&(menu.rows==1||((menu.selected-menu.start)/menu.cols>=menu.rows-1)||menu.selected+menu.cols>=v->count)))){
   v->dock_focus=true;v->dock_selected=0;return false;
  }
 }
 if(dx||dy||p){v->selected=plz_menu_move_config(v->appearance.style,v->count,v->selected,dx,dy,p,&v->layout);plz_library_view_choose(&v->library_view,v->selected);}
 if((keys&HidNpadButton_A)&&v->count){
  const PlzFolder*f=plz_library_view_folder(&v->library_view,l,v->selected);
  if(f){plz_audio_device_event(v->audio,v->appearance.style,PLZ_AUDIO_FOLDER_OPEN);plz_library_view_open_folder(&v->library_view,l,f->id);entries(v,s);return false;}
  if(v->entry[v->selected]&&v->entry[v->selected]->kind==PLZ_INSTALLED_TITLE){
   audio_suspend(v);
   PlzSystemLaunchResult r=plz_installed_launch(&v->installed,l,v->entry[v->selected]->path);
   if(r==PLZ_SYSTEM_LAUNCH_REQUESTED){(void)plz_entry_record_launch(l,v->entry[v->selected]->path);if(dir_ok)(void)plz_session_save(s);return true;}
   audio_resume(v);
   snprintf(v->notice,sizeof v->notice,"%s",r==PLZ_SYSTEM_LAUNCH_NOT_FRESH?"System record no longer verified":r==PLZ_SYSTEM_LAUNCH_UNAVAILABLE?"System launch unavailable":"System rejected launch");
   return false;
  }
  if(!v->entry[v->selected]||v->entry[v->selected]->kind!=PLZ_HOME_BREW){snprintf(v->notice,sizeof v->notice,"Inventory only - open existing BreRun for supported games");return false;}
  const PlzLoader loader={loader_available,loader_set_next,NULL};
  audio_suspend(v);
  PlzLaunchResult r=plz_launch_homebrew(s,v->entry[v->selected]->path,&loader);
  if(r==PLZ_LAUNCH_READY){(void)plz_entry_record_launch(l,v->entry[v->selected]->path);if(dir_ok)(void)plz_session_save(s);return true;}
  audio_resume(v);
  snprintf(v->notice,sizeof v->notice,"%s",r==PLZ_LAUNCH_NOT_HOME_BREW?"Not a fresh ordinary NRO":r==PLZ_LAUNCH_UNAVAILABLE?"Loader ABI unavailable":"Loader request rejected");
 }
 return false;
}
static void label(const PlzPaint*p,int x,int y,int w,int h,int size,uint32_t c,const char*s){
 p->text(p->ctx,(PlzRect){x,y,w,h},size,c,PLZ_TEXT_LEFT,s);
}
static bool in_rect(int x,int y,int rx,int ry,int w,int h){return x>=rx&&y>=ry&&x<rx+w&&y<ry+h;}
/* Hit targets mirror the original drawn dock geometry, not external apps. */
static bool activate_dock(View*v,PlzSession*s,unsigned index){
 PlzRect box;PlzDockAction action;if(!plz_dock_item(v->appearance.style,index,&box,&action))return false;
 PlzLibrary*l=plz_session_library(s);plz_pointer_reset(&v->pointer_click);v->dock_focus=false;
 switch(action){
 case PLZ_DOCK_LIBRARY:v->show_library_picker=true;v->picker_selected=0;break;
 case PLZ_DOCK_FOLDERS:plz_library_view_select(&v->library_view,l,PLZ_VIEW_FOLDERS,0);entries(v,s);break;
 case PLZ_DOCK_GAMES:plz_library_view_select(&v->library_view,l,PLZ_VIEW_GAMES,0);entries(v,s);break;
 case PLZ_DOCK_FAVOURITES:plz_library_view_select(&v->library_view,l,PLZ_VIEW_FAVOURITES,0);entries(v,s);break;
 case PLZ_DOCK_SETTINGS:v->show_settings=true;v->settings_selected=0;break;
 case PLZ_DOCK_THEMES:open_themes(v,false);break;
 case PLZ_DOCK_AUDIO:v->show_audio=true;v->audio_from_settings=false;v->audio_selected=0;v->notice[0]=0;break;
 case PLZ_DOCK_TOOLS:plz_org_open(&v->organization,&v->library_view,l);break;
 }
 return true;
}
static bool quick_action(View*v,PlzSession*s,int x,int y){
 if(v->layout.enabled&&!plz_layout_is_original_grid(&v->layout))return false;
 for(unsigned i=0;i<plz_dock_count(v->appearance.style);i++){PlzRect q;PlzDockAction a;if(plz_dock_item(v->appearance.style,i,&q,&a)&&in_rect(x,y,q.x,q.y,q.w,q.h))return activate_dock(v,s,i);}
 return false;
}
static u64 handle_pointer(View*v,PlzSession*s,const PlzPointerEvent*e){
 if(!e||(!e->active&&!e->left&&!e->right&&!e->wheel))return 0;
 int x=0,y=0,band=0;
 bool mapped=plz_pointer_map(e->x,e->y-band,frame_width,frame_height-2*band,&x,&y);
 bool modal=v->show_themes||v->show_library_picker||v->show_settings||v->show_audio||v->show_layout||v->show_updates||v->show_system||v->show_editor||v->organization.stage!=PLZ_ORG_CLOSED;
 if(modal){
  plz_pointer_reset(&v->pointer_click);if(e->right)return HidNpadButton_B;
  if(v->show_audio||v->show_layout||v->show_editor){if(e->wheel)return e->wheel>0?HidNpadButton_Right:HidNpadButton_Left;}
  else if(e->wheel)return e->wheel>0?HidNpadButton_Up:HidNpadButton_Down;
  if(!mapped||!e->left)return 0;
  if(v->show_settings){for(unsigned i=0;i<8;i++)if(in_rect(x,y,65,96+65*(int)i,1150,60)){v->settings_selected=i;return HidNpadButton_A;}}
  else if(v->show_library_picker||v->show_themes){unsigned n=v->show_themes?8:(unsigned)(sizeof picker_views/sizeof picker_views[0]+1);for(unsigned i=0;i<n;i++)if(in_rect(x,y,65,92+(v->show_themes?61:49)*(int)i,1150,v->show_themes?55:45)){if(v->show_themes)v->theme_selected=i;else v->picker_selected=i;return HidNpadButton_A;}}
  else if(v->show_updates){for(unsigned i=0;i<PLZ_UPDATE_COUNT;i++)if(in_rect(x,y,65,112+124*(int)i,1150,112)){v->updates.selected=i;return 0;}}
  else if(v->show_audio){for(unsigned i=0;i<4;i++)if(in_rect(x,y,65,105+97*(int)i,1150,88)){v->audio_selected=i;return (i==0||i==3)?HidNpadButton_A:0;}}
  else if(v->show_layout){size_t first=v->layout_selected/8*8;for(size_t i=first;i<plz_layout_field_count()&&i<first+8;i++)if(in_rect(x,y,65,90+61*(int)(i-first),1150,55)){v->layout_selected=i;return 0;}}
  else if(v->show_editor){
   for(unsigned i=0;i<PLZ_COLOR_COUNT;i++)if(in_rect(x,y,68,148+85*(int)i,498,69)){v->editor.slot=(PlzColorSlot)i;return 0;}
   for(unsigned i=0;i<3;i++)if(in_rect(x,y,633,312+82*(int)i,565,53)){v->editor.channel=i;return 0;}
  }else if(v->organization.stage!=PLZ_ORG_CLOSED){
   PlzOrganization*o=&v->organization;
   if(o->stage==PLZ_ORG_NAME){for(size_t i=0;i<plz_org_key_count();i++)if(in_rect(x,y,65+145*(int)(i%8),211+67*(int)(i/8),135,58)){o->selected=i;return HidNpadButton_A;}}
   else if(o->stage==PLZ_ORG_CONFIRM){if(in_rect(x,y,65,240,1150,55)){o->selected=0;return HidNpadButton_A;}if(in_rect(x,y,65,309,1150,55)){o->selected=1;return HidNpadButton_A;}}
   else if(o->stage==PLZ_ORG_INFO)return HidNpadButton_A;
   else {size_t n=o->stage==PLZ_ORG_ACTIONS?o->count:o->stage==PLZ_ORG_COLOR?plz_org_color_count():o->stage==PLZ_ORG_ICONS?PLZ_FOLDER_ICON_COUNT:o->stage==PLZ_ORG_FOLDER_STYLE_PICK?2:plz_folder_count(plz_session_library(s))+1,first=o->selected/8*8;for(size_t i=first;i<n&&i<first+8;i++)if(in_rect(x,y,65,98+61*(int)(i-first),1150,55)){o->selected=i;return HidNpadButton_A;}}
  }
  return 0;
 }
 if(e->left&&mapped&&quick_action(v,s,x,y))return 0;
 PlzMenuLayout l;if(!plz_menu_layout_config(v->appearance.style,v->count,v->selected,&v->layout,&l))return 0;
 PlzPointerAction a=plz_pointer_action(&v->pointer_click,&l,e,frame_width,frame_height,band,armTicksToNs(armGetSystemTick())/UINT64_C(1000000));
 if(a.page)return a.page<0?HidNpadButton_ZL:HidNpadButton_ZR;
 if(a.hit&&a.index<v->count){v->dock_focus=false;
  if(v->selected!=a.index)plz_audio_device_event(v->audio,v->appearance.style,PLZ_AUDIO_SELECT);
  v->selected=a.index;plz_library_view_choose(&v->library_view,a.index);
  if(a.context)return HidNpadButton_Y;
  if(a.activate)return HidNpadButton_A;
 }
 return 0;
}
static void icon_page(View*v,const PlzMenuLayout*l){
 IconWorker*w=v->icon_worker;PlzIconJob job;
 if(!v->icons)return;
 if(!w){(void)plz_icon_cache_request(v->icons,l,v->entry,v->visual,v->count,true,NULL);return;}
 mutexLock(&w->lock);
 if(w->ready){plz_icon_cache_publish(v->icons,&w->finished,&w->decoded);w->ready=false;w->busy=false;}
 bool idle=!w->busy;mutexUnlock(&w->lock);
 if(plz_icon_cache_request(v->icons,l,v->entry,v->visual,v->count,true,idle?&job:NULL)){
  bool allow=job.entry.kind!=PLZ_INSTALLED_TITLE||plz_installed_fresh(&v->installed,job.entry.path);
  mutexLock(&w->lock);w->job=job;w->allow_source=allow;w->busy=w->pending=true;mutexUnlock(&w->lock);
 }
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
static void picker_paint(View*v,const PlzPaint*p,bool themes){
 PlzStyle st=v->appearance.style;const PlzCustomColors*c=&v->appearance.palettes[st];
 uint32_t bg=plz_theme_color(st,c,PLZ_BG),card=plz_theme_color(st,c,PLZ_SURFACE),txt=plz_theme_color(st,c,PLZ_TEXT),accent=plz_theme_color(st,c,PLZ_ACCENT);
 p->rect(p->ctx,(PlzRect){0,0,1280,720},0,bg);label(p,65,25,1150,53,32,txt,themes?"Choose theme and layout":"Library");
 const char*names[]={"Original +","Original Grid +","Wii-inspired","DS-inspired","3DS-inspired","Wii U-inspired","Switch-inspired","Custom theme"};
 unsigned n=themes?8:(unsigned)(sizeof picker_views/sizeof picker_views[0]+1),selected=themes?v->theme_selected:v->picker_selected;
 for(unsigned i=0;i<n;i++){int h=themes?55:45,y=92+(themes?61:49)*(int)i;p->rect(p->ctx,(PlzRect){65,y,1150,h},12,i==selected?accent:card);p->rect(p->ctx,(PlzRect){69,y+4,1142,h-8},9,card);label(p,90,y+5,1090,h-10,22,txt,themes?names[i]:i==n-1?"Import HBMenu favourites":view_name(picker_views[i]));}
 label(p,65,655,1150,38,19,txt,themes?"A Apply   X Edit colors   Y Edit layout   B Cancel":"A Open category   B Back");
}
static bool frame(void *pixels,uint32_t stride,View*v,PlzSession*s){
 PlzRaster full;PlzMenuLayout layout;
 if(!plz_raster_init(&full,pixels,stride,frame_width,frame_height))return false;
 plz_raster_clear(&full,0x141d2a);
 PlzPaint p=plz_raster_paint(&full),overlay=p;
 char time[32],date[32],battery[64];plz_status_time(&v->system_status,time,sizeof time);plz_status_date(&v->system_status,date,sizeof date);plz_status_battery_text(&v->system_status,battery,sizeof battery);
 if(v->reload_confirm||v->hot_reload)hot_reload_paint(v,&p);
 else if(v->show_library_picker||v->show_themes)picker_paint(v,&p,v->show_themes);
 else if(v->show_layout)plz_layout_editor_paint(&v->layout_editing,v->layout_selected,v->layout_invalid,&p,v->appearance.style,&v->appearance.palettes[v->appearance.style]);
 else if(v->show_audio){plz_audio_paint(v->audio_pref,plz_audio_device_status(v->audio),v->audio_selected,&p,v->appearance.style,&v->appearance.palettes[v->appearance.style]);if(v->notice[0])label(&p,65,608,1150,30,17,plz_theme_color(v->appearance.style,&v->appearance.palettes[v->appearance.style],PLZ_TEXT),v->notice);}
 else if(v->show_system)plz_system_paint(&v->system_status,&p,v->appearance.style,&v->appearance.palettes[v->appearance.style]);
 else if(v->organization.stage!=PLZ_ORG_CLOSED)plz_org_paint(&v->organization,plz_session_library(s),&p,v->appearance.style,&v->appearance.palettes[v->appearance.style]);
 else if(v->show_updates)plz_update_paint(&v->updates,&p,v->appearance.style,&v->appearance.palettes[v->appearance.style]);
 else if(v->show_settings)plz_settings_paint(v->settings_selected,&p,v->appearance.style,&v->appearance.palettes[v->appearance.style]);
 else if(v->show_editor)plz_color_editor_paint(&v->editing,&v->editor,&p);
 else if(plz_menu_layout_config(v->appearance.style,v->count,v->selected,&v->layout,&layout)){
  char category[128];PlzScanState scan=plz_session_scan_state(s);
  const char*scan_note=scan==PLZ_SCAN_ACTIVE?"  |  Scanning":scan==PLZ_SCAN_CAPPED||scan==PLZ_SCAN_PARTIAL?"  |  Partial scan":"";
  if(v->system_status.sd.known){uint64_t free=v->system_status.sd.free;snprintf(category,sizeof category,"%s  |  SD %" PRIu64 " GiB free%s",view_name(v->library_view.kind),free/UINT64_C(1073741824),scan_note);}else snprintf(category,sizeof category,"%s | SD unavailable%s",view_name(v->library_view.kind),scan_note);
  layout.dock_focus=v->dock_focus;layout.dock_selected=v->dock_selected;layout.category=category;layout.notice=v->notice;
  layout.background_rgba=v->background.rgba;layout.background_w=v->background.w;layout.background_h=v->background.h;
  if(!v->recovery)icon_page(v,&layout);
  plz_menu_paint_status(&layout,&v->appearance.palettes[v->appearance.style],v->visual,v->count,&p,time,date,battery);
 }
 if(v->recovery)label(&overlay,12,2,680,30,16,0x337ce5,"RECOVERY: B / + Exit");
 if(v->pointer_event.active&&(v->pointer_event.source==PLZ_POINTER_USB||v->pointer_event.source==PLZ_POINTER_JOYCON)){
  int x=0,y=0;if(plz_pointer_map(v->pointer_event.x,v->pointer_event.y,frame_width,frame_height,&x,&y)){
   overlay.rect(overlay.ctx,(PlzRect){x-6,y-6,13,13},6,0x101622);overlay.rect(overlay.ctx,(PlzRect){x-3,y-3,7,7},3,0xffffff);
  }
 }
 return true;
}
int main(void){
 /* The reviewed SDK requires the default window and a linear shadow
  * framebuffer for Switch 2. Never create an unverified second display. */
 Framebuffer framebuffer={0};NWindow*window=nwindowGetDefault();
 if(!window)return 1;
 Result rc=framebufferCreate(&framebuffer,window,frame_width,frame_height,PIXEL_FORMAT_RGBA_8888,2);
 if(R_FAILED(rc)&&frame_width>1280){frame_width=1280;frame_height=720;rc=framebufferCreate(&framebuffer,window,frame_width,frame_height,PIXEL_FORMAT_RGBA_8888,2);}
 if(R_FAILED(rc))return 2;
 rc=framebufferMakeLinear(&framebuffer);
 if(R_FAILED(rc)&&frame_width>1280){framebufferClose(&framebuffer);frame_width=1280;frame_height=720;rc=framebufferCreate(&framebuffer,window,frame_width,frame_height,PIXEL_FORMAT_RGBA_8888,2);if(R_FAILED(rc))return 2;rc=framebufferMakeLinear(&framebuffer);}
 if(R_FAILED(rc)){framebufferClose(&framebuffer);return 3;}
 PadState pad;padConfigureInput(1,HidNpadStyleSet_NpadStandard);padInitializeDefault(&pad);padUpdate(&pad);
 const u64 recovery_buttons=HidNpadButton_L|HidNpadButton_R;
 bool recovery=(padGetButtons(&pad)&recovery_buttons)==recovery_buttons;
 bool dir_ok=!recovery&&ensure_directory(CONFIG_ROOT)&&ensure_directory(CONFIG_DIR);
 PlzSession*s=plz_session_new_mode("sdmc:/",CONFIG_DIR,PLZ_LIBRARY_MAX,recovery);
 View*v=calloc(1,sizeof *v);int result=0;
 if(v){v->recovery=recovery;v->icons=plz_icon_cache_new();v->visual=calloc(PLZ_VIEW_MAX,sizeof *v->visual);v->entry=calloc(PLZ_VIEW_MAX,sizeof *v->entry);}
 if(!v||!v->visual||!v->entry||!s){result=4;goto cleanup;}
 plz_appearance_defaults(&v->appearance);plz_library_view_init(&v->library_view);v->library_view.sort=plz_library_sort_mode(plz_session_library(s));if(v->library_view.sort==PLZ_SORT_NAME_ASC)v->library_view.sort=PLZ_SORT_CATEGORY;plz_library_view_select(&v->library_view,plz_session_library(s),PLZ_VIEW_HOME,0);plz_update_init(&v->updates);
 if(dir_ok){PlzAppearanceResult a=plz_appearance_load(&v->appearance,CONFIG_DIR);if(a!=PLZ_APPEAR_MISSING&&a!=PLZ_APPEAR_OK)snprintf(v->notice,sizeof v->notice,"%s",save_status(a));}
 plz_layout_defaults(&v->layout);if(dir_ok)(void)plz_layout_load(CONFIG_DIR,&v->layout);if(!recovery)background_reload(v);
 v->audio_pref=v->audio_saved=plz_audio_pref_defaults();if(dir_ok&&plz_audio_pref_load(CONFIG_DIR,&v->audio_pref)==PLZ_AUDIO_PREF_OK)v->audio_saved=v->audio_pref;
 audio_resume(v);plz_audio_device_event(v->audio,v->appearance.style,PLZ_AUDIO_STARTUP);
 if(!recovery){plz_system_open(&v->system_device);plz_system_storage(&v->system_device,&v->system_status);}
 if(!recovery)v->icon_worker=icon_worker_open();
 PlzInstalledProvider provider={0};if(!recovery)v->ns=plz_installed_ns_open(&provider);plz_installed_init(&v->installed,v->ns?&provider:NULL);
 entries(v,s);
 if(!recovery)plz_pointer_device_open(&v->pointer,frame_width,frame_height);
 else snprintf(v->notice,sizeof v->notice,"Read-only recovery: preferences and optional services bypassed");
 bool first=true;
 while(appletMainLoop()){
  if(!first)padUpdate(&pad);
  u64 keys=first&&recovery?0:padGetButtonsDown(&pad);first=false;
  
  if(!v->hot_reload&&!v->reload_confirm){
  if(plz_session_scan_state(s)==PLZ_SCAN_ACTIVE)plz_session_tick(s,4);
  if(!recovery){plz_system_tick(&v->system_device,&v->system_status);plz_installed_tick(&v->installed,plz_session_library(s));}
  if(v->last_candidates!=plz_session_scan_stats(s).candidates||v->last_installed_revision!=v->installed.revision)entries(v,s);
  v->pointer_event=plz_pointer_device_poll(&v->pointer,&pad);
  if(v->pointer_event.source==PLZ_POINTER_JOYCON&&v->pointer_event.active)keys&=~(HidNpadButton_L|HidNpadButton_R|HidNpadButton_ZL|HidNpadButton_ZR|HidNpadButton_AnyLeft|HidNpadButton_AnyRight|HidNpadButton_AnyUp|HidNpadButton_AnyDown);
  if(keys)plz_pointer_reset(&v->pointer_click);
  u64 pointer_keys=keys?0:handle_pointer(v,s,&v->pointer_event);
  if(!keys)keys=pointer_keys;
  }
  if(handle(v,s,keys,dir_ok))break;
  if(v->release_check&&plz_release_transport_tick(v->release_check,&v->updates)){release_stop(v);snprintf(v->notice,sizeof v->notice,"Release check complete; inspect each result");}
  uint32_t stride=0;void*pix=framebufferBegin(&framebuffer,&stride);
  if(!pix){result=5;break;}
  bool ok=frame(pix,stride,v,s);
  framebufferEnd(&framebuffer); /* every successful Begin has one End */
  if(!ok){result=6;break;}
 }
 cleanup:
 if(v){if(v->hot_reload){if(plz_hot_reload_must_exit(plz_hot_reload_poll(v->hot_reload)))__nx_applet_exit_mode=1;plz_hot_reload_close(v->hot_reload);v->hot_reload=NULL;}plz_pointer_device_close(&v->pointer);audio_suspend(v);release_stop(v);icon_worker_close(v->icon_worker);plz_installed_ns_close(v->ns);plz_system_close(&v->system_device);plz_icon_cache_free(v->icons);plz_background_free(&v->background);free(v->visual);free(v->entry);free(v);}
 plz_session_free(s);
 framebufferClose(&framebuffer);
 return result;
}
