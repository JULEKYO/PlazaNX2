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
#define PLZ_FRAME_WIDTH 1280
#define PLZ_FRAME_HEIGHT 720
#endif
#define CONFIG_ROOT "sdmc:/switch/Plaza-NX2"
#define CONFIG_DIR CONFIG_ROOT "/config"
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
 PlzIconCache*icons;
 PlzBackground background;
 PlzPointerDevice pointer;PlzPointerClick pointer_click;PlzPointerEvent pointer_event;
 PlzAudioDevice*audio;PlzAudioPreferences audio_pref,audio_saved;
 bool show_audio;unsigned audio_selected;
 PlzLayoutSpec layout,layout_editing;size_t layout_selected;bool show_layout,layout_invalid;
 bool show_system,recovery,reload_confirm;PlzHotReload*hot_reload;
 PlzLibraryView library_view;
 PlzAppearance appearance,editing;
 PlzColorEditor editor;
 bool show_editor,show_settings,show_updates;
 unsigned settings_selected;
 PlzUpdateCenter updates;
 PlzOrganization organization;
 PlzReleaseTransport *release_check;
 bool update_network;
 char notice[128];
} View;
static void background_reload(View*v){
 static const char*dirs[]={"Wii","DS","3DS","WiiU","Switch","Switch2"};
 const char*roots[3]={v->layout.enabled?"Custom":NULL,dirs[v->appearance.style],NULL};
 const char*exts[]={"png","jpg","jpeg"};
 unsigned w=PLZ_FRAME_WIDTH,h=PLZ_FRAME_HEIGHT-2*(PLZ_FRAME_HEIGHT/16);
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
 plz_background_free(&v->background);
}
static bool ensure_directory(const char *path){
 struct stat s;
 if(mkdir(path,0777)!=0&&errno!=EEXIST)return false;
 return stat(path,&s)==0&&S_ISDIR(s.st_mode);
}
static const char*view_name(PlzViewKind k){
 switch(k){case PLZ_VIEW_ALL:return "All";case PLZ_VIEW_HOMEBREW:return "Homebrew";case PLZ_VIEW_GAMES:return "Games";case PLZ_VIEW_FAVOURITES:return "Favourites";case PLZ_VIEW_HIDDEN:return "Hidden";case PLZ_VIEW_FOLDERS:return "Folders";case PLZ_VIEW_FOLDER:return "Folder";case PLZ_VIEW_SWITCH1:return "Switch 1";case PLZ_VIEW_SWITCH2:return "Switch 2";case PLZ_VIEW_UNKNOWN_GAMES:return "Unknown games";default:return "All";}
}
static void entries(View*v,PlzSession*s){
 PlzLibrary*l=plz_session_library(s);
 plz_pointer_reset(&v->pointer_click);
 if(!plz_library_view_rebuild(&v->library_view,l))plz_library_view_select(&v->library_view,l,PLZ_VIEW_ALL,0);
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
static void cycle_view(View*v,PlzLibrary*l){
 const PlzViewKind order[]={PLZ_VIEW_ALL,PLZ_VIEW_HOMEBREW,PLZ_VIEW_GAMES,PLZ_VIEW_SWITCH1,PLZ_VIEW_SWITCH2,PLZ_VIEW_UNKNOWN_GAMES,PLZ_VIEW_FAVOURITES,PLZ_VIEW_FOLDERS,PLZ_VIEW_HIDDEN};
 if(v->library_view.kind==PLZ_VIEW_FOLDER){plz_library_view_select(&v->library_view,l,PLZ_VIEW_FOLDERS,0);return;}
 for(size_t i=0;i<sizeof order/sizeof order[0];i++)if(v->library_view.kind==order[i]){plz_library_view_select(&v->library_view,l,order[(i+1)%(sizeof order/sizeof order[0])],0);return;}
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
 audio_suspend(v);release_stop(v);plz_session_stop_scan(s);
 plz_pointer_device_close(&v->pointer);v->pointer_event=(PlzPointerEvent){0};plz_installed_ns_close(v->ns);v->ns=NULL;plz_installed_init(&v->installed,NULL);
 plz_system_close(&v->system_device);
}
static void reload_resume(View*v,PlzSession*s){
 PlzInstalledProvider provider={0};v->ns=plz_installed_ns_open(&provider);plz_installed_init(&v->installed,v->ns?&provider:NULL);
 plz_system_open(&v->system_device);plz_pointer_device_open(&v->pointer,PLZ_FRAME_WIDTH,PLZ_FRAME_HEIGHT);
 audio_resume(v);(void)plz_session_rescan(s);entries(v,s);
}
extern u32 __nx_applet_exit_mode;
static bool handle(View*v,PlzSession*s,u64 keys,bool dir_ok){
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
  if(keys&HidNpadButton_B){v->show_layout=false;v->show_settings=true;return false;}
  size_t fields=plz_layout_field_count();
  if(keys&HidNpadButton_Up)v->layout_selected=(v->layout_selected+fields-1)%fields;
  if(keys&HidNpadButton_Down)v->layout_selected=(v->layout_selected+1)%fields;
  if(keys&(HidNpadButton_Left|HidNpadButton_Right))v->layout_invalid=!plz_layout_adjust(&v->layout_editing,v->layout_selected,(keys&HidNpadButton_Right)?1:-1);
  if(keys&HidNpadButton_Y){plz_layout_defaults(&v->layout_editing);v->layout_invalid=false;}
  if(keys&HidNpadButton_X){PlzLayoutResult r=plz_layout_read(CONFIG_ROOT "/themes/Custom/layout.cfg",&v->layout_editing);v->layout_invalid=r!=PLZ_LAYOUT_OK;snprintf(v->notice,sizeof v->notice,"%s",r==PLZ_LAYOUT_OK?"Custom layout read":"Custom layout missing or invalid");}
  if(keys&HidNpadButton_A){PlzLayoutResult r=dir_ok?plz_layout_save(CONFIG_DIR,&v->layout_editing):PLZ_LAYOUT_IO;if(r==PLZ_LAYOUT_OK){v->layout=v->layout_editing;background_reload(v);v->show_layout=false;snprintf(v->notice,sizeof v->notice,"Layout saved");}else snprintf(v->notice,sizeof v->notice,"Layout not saved");}
  return false;
 }
 if(v->show_audio){
  if(keys&HidNpadButton_B){v->audio_pref=v->audio_saved;plz_audio_device_gains(v->audio,v->appearance.style,v->audio_pref);v->show_audio=false;v->show_settings=true;return false;}
  if(keys&HidNpadButton_Up)v->audio_selected=(v->audio_selected+2)%3;
  if(keys&HidNpadButton_Down)v->audio_selected=(v->audio_selected+1)%3;
  if(keys&(HidNpadButton_Left|HidNpadButton_Right)){
   if(v->audio_selected==0)v->audio_pref.enabled=!v->audio_pref.enabled;
   else{unsigned*gain=v->audio_selected==1?&v->audio_pref.music:&v->audio_pref.sfx;int n=(int)*gain+(keys&HidNpadButton_Right?5:-5);*gain=(unsigned)(n<0?0:n>100?100:n);}
   plz_audio_device_gains(v->audio,v->appearance.style,v->audio_pref);
  }
  if(keys&HidNpadButton_X)plz_audio_device_music(v->audio,v->appearance.style,v->audio_pref);
  if(keys&HidNpadButton_A){PlzAudioPrefResult r=dir_ok?plz_audio_pref_save(CONFIG_DIR,v->audio_pref):PLZ_AUDIO_PREF_IO;if(r==PLZ_AUDIO_PREF_OK){v->audio_saved=v->audio_pref;snprintf(v->notice,sizeof v->notice,"Audio preferences saved");}else snprintf(v->notice,sizeof v->notice,"Audio preferences not saved");}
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
 if(v->show_settings){
  if(keys&HidNpadButton_B){v->show_settings=false;return false;}
  if(keys&HidNpadButton_Up)v->settings_selected=(v->settings_selected+6)%7;
  if(keys&HidNpadButton_Down)v->settings_selected=(v->settings_selected+1)%7;
  if(keys&HidNpadButton_A){
   v->show_settings=false;
   if(v->settings_selected==1)v->show_updates=true;
   else if(v->settings_selected==2){v->show_audio=true;v->audio_selected=0;}
   else if(v->settings_selected==3){(void)plz_session_rescan(s);plz_icon_cache_clear(v->icons);background_reload(v);PlzInstalledProvider provider=v->installed.provider;plz_installed_init(&v->installed,&provider);v->library_view.selected=0;entries(v,s);}
   else if(v->settings_selected==4){v->show_system=true;plz_system_storage(&v->system_device,&v->system_status);}
   else if(v->settings_selected==5){v->layout_editing=v->layout;v->show_layout=true;v->layout_selected=0;v->layout_invalid=false;}
   else if(v->settings_selected==6)return true;
   else{v->editing=v->appearance;plz_color_editor_start(&v->editor);v->show_editor=true;}
  }
  return false;
 }
 if(v->show_editor){
  if(keys&HidNpadButton_B){v->show_editor=false;v->show_settings=true;return false;}
  if(keys&HidNpadButton_A){
   PlzAppearanceResult r=dir_ok?plz_appearance_save(&v->editing,CONFIG_DIR):PLZ_APPEAR_IO;
   snprintf(v->notice,sizeof v->notice,"%s",save_status(r));
   if(r==PLZ_APPEAR_OK){v->appearance=v->editing;v->show_editor=false;v->show_settings=true;}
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
 if(keys&HidNpadButton_B){cycle_view(v,l);entries(v,s);return false;}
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
 if(previous_style!=v->appearance.style){plz_audio_device_music(v->audio,v->appearance.style,v->audio_pref);background_reload(v);}
 
 int dx=!!(keys&HidNpadButton_AnyRight)-!!(keys&HidNpadButton_AnyLeft);
 int dy=!!(keys&HidNpadButton_AnyDown)-!!(keys&HidNpadButton_AnyUp);
 int p=!!(keys&HidNpadButton_ZR)-!!(keys&HidNpadButton_ZL);
 if(dx||dy||p){v->selected=plz_menu_move_config(v->appearance.style,v->count,v->selected,dx,dy,p,&v->layout);plz_library_view_choose(&v->library_view,v->selected);}
 if((keys&HidNpadButton_A)&&v->count){
  const PlzFolder*f=plz_library_view_folder(&v->library_view,l,v->selected);
  if(f){plz_audio_device_event(v->audio,v->appearance.style,PLZ_AUDIO_FOLDER_OPEN);plz_library_view_select(&v->library_view,l,PLZ_VIEW_FOLDER,f->id);entries(v,s);return false;}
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
static bool quick_action(View*v,PlzSession*s,int x,int y){
 int action=-1;PlzStyle st=v->appearance.style;PlzLibrary*l=plz_session_library(s);
 if(v->layout.enabled)return false;
 enum {Q_LIBRARY,Q_FOLDERS,Q_SETTINGS,Q_THEMES,Q_AUDIO,Q_GAMES,Q_FAV,Q_TOOLS};
 if(st==PLZ_SWITCH_2){static const int a[]={Q_LIBRARY,Q_FOLDERS,Q_THEMES,Q_AUDIO,Q_SETTINGS,Q_GAMES,Q_FAV,Q_TOOLS};for(unsigned i=0;i<8;i++)if(in_rect(x,y,159+119*(int)i,505,111,130))action=a[i];}
 else if(st==PLZ_SWITCH){static const int a[]={Q_LIBRARY,Q_FOLDERS,Q_SETTINGS,Q_THEMES,Q_TOOLS};for(unsigned i=0;i<5;i++)if(in_rect(x,y,288+143*(int)i,505,128,145))action=a[i];}
 else if(st==PLZ_WII_U){static const int a[]={Q_SETTINGS,Q_LIBRARY,Q_FOLDERS,Q_FAV,Q_TOOLS};for(unsigned i=0;i<5;i++)if(in_rect(x,y,217+180*(int)i,575,150,108))action=a[i];}
 else if(st==PLZ_WII){if(in_rect(x,y,54,575,116,116)||in_rect(x,y,904,613,176,42))action=Q_LIBRARY;else if(in_rect(x,y,1110,575,116,116)||in_rect(x,y,200,613,176,42))action=Q_SETTINGS;}
 else if(st==PLZ_DS){if(in_rect(x,y,82,593,170,42))action=Q_SETTINGS;else if(in_rect(x,y,270,593,170,42))action=Q_LIBRARY;else if(in_rect(x,y,822,593,170,42))action=Q_TOOLS;}
 else if(st==PLZ_3DS){if(in_rect(x,y,63,45,245,42))action=Q_THEMES;else if(in_rect(x,y,63,99,245,42))action=Q_FOLDERS;}
 if(action<0)return false;
 plz_pointer_reset(&v->pointer_click);
 switch(action){
 case Q_LIBRARY:plz_library_view_select(&v->library_view,l,PLZ_VIEW_ALL,0);entries(v,s);break;
 case Q_FOLDERS:plz_library_view_select(&v->library_view,l,PLZ_VIEW_FOLDERS,0);entries(v,s);break;
 case Q_GAMES:plz_library_view_select(&v->library_view,l,PLZ_VIEW_GAMES,0);entries(v,s);break;
 case Q_FAV:plz_library_view_select(&v->library_view,l,PLZ_VIEW_FAVOURITES,0);entries(v,s);break;
 case Q_SETTINGS:v->show_settings=true;v->settings_selected=0;break;
 case Q_THEMES:v->editing=v->appearance;plz_color_editor_start(&v->editor);v->show_editor=true;break;
 case Q_AUDIO:v->show_audio=true;v->audio_selected=0;break;
 case Q_TOOLS:plz_org_open(&v->organization,&v->library_view,l);break;
 }
 return true;
}
static u64 handle_pointer(View*v,PlzSession*s,const PlzPointerEvent*e){
 if(!e||(!e->active&&!e->left&&!e->right&&!e->wheel))return 0;
 int x=0,y=0,band=PLZ_FRAME_HEIGHT/16;
 bool mapped=plz_pointer_map(e->x,e->y-band,PLZ_FRAME_WIDTH,PLZ_FRAME_HEIGHT-2*band,&x,&y);
 bool modal=v->show_settings||v->show_audio||v->show_layout||v->show_updates||v->show_system||v->show_editor||v->organization.stage!=PLZ_ORG_CLOSED;
 if(modal){
  plz_pointer_reset(&v->pointer_click);if(e->right)return HidNpadButton_B;
  if(v->show_audio||v->show_layout||v->show_editor){if(e->wheel)return e->wheel>0?HidNpadButton_Right:HidNpadButton_Left;}
  else if(e->wheel)return e->wheel>0?HidNpadButton_Up:HidNpadButton_Down;
  if(!mapped||!e->left)return 0;
  if(v->show_settings){for(unsigned i=0;i<7;i++)if(in_rect(x,y,65,94+77*(int)i,1150,71)){v->settings_selected=i;return HidNpadButton_A;}}
  else if(v->show_updates){for(unsigned i=0;i<PLZ_UPDATE_COUNT;i++)if(in_rect(x,y,65,112+124*(int)i,1150,112)){v->updates.selected=i;return 0;}}
  else if(v->show_audio){for(unsigned i=0;i<3;i++)if(in_rect(x,y,65,115+125*(int)i,1150,112)){v->audio_selected=i;return i==0?HidNpadButton_Right:0;}}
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
 PlzPointerAction a=plz_pointer_action(&v->pointer_click,&l,e,PLZ_FRAME_WIDTH,PLZ_FRAME_HEIGHT,band,armTicksToNs(armGetSystemTick())/UINT64_C(1000000));
 if(a.page)return a.page<0?HidNpadButton_ZL:HidNpadButton_ZR;
 if(a.hit&&a.index<v->count){
  if(v->selected!=a.index)plz_audio_device_event(v->audio,v->appearance.style,PLZ_AUDIO_SELECT);
  v->selected=a.index;plz_library_view_choose(&v->library_view,a.index);
  if(a.context)return HidNpadButton_Y;
  if(a.activate)return HidNpadButton_A;
 }
 return 0;
}
static bool read_icon(void*context,const PlzEntry*e,unsigned char*out,size_t cap,size_t*n){
 View*v=context;if(!v||!e||!n)return false;
 if(e->kind==PLZ_HOME_BREW)return plz_scan_read_nro_icon("sdmc:/",e->path,out,cap,n);
 if(e->kind==PLZ_NUP_INVENTORY)return plz_scan_read_nup_icon("sdmc:/",e->path,out,cap,n);
 if(e->kind==PLZ_INSTALLED_TITLE&&plz_installed_fresh(&v->installed,e->path)){uint64_t id=0;return plz_installed_id(e->path,&id)&&plz_installed_ns_icon(v->ns,id,out,cap,n);}
 return false;
}
static bool custom_icon(void*context,const PlzEntry*e,unsigned char*out,size_t cap,size_t*n){(void)context;return plz_icon_override_read(CONFIG_ROOT,e,out,cap,n);}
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
static bool frame(void *pixels,uint32_t stride,View*v,PlzSession*s){
 PlzRaster full,menu;PlzMenuLayout layout;
 if(!plz_raster_init(&full,pixels,stride,PLZ_FRAME_WIDTH,PLZ_FRAME_HEIGHT))return false;
 plz_raster_clear(&full,0x141d2a);
 int band=PLZ_FRAME_HEIGHT/16;
 if(!plz_raster_init(&menu,(uint8_t*)pixels+(size_t)band*stride,stride,PLZ_FRAME_WIDTH,PLZ_FRAME_HEIGHT-2*band))return false;
 PlzPaint p=plz_raster_paint(&menu),overlay=plz_raster_paint(&full);
 char time[32],date[32],battery[64];plz_status_time(&v->system_status,time,sizeof time);plz_status_date(&v->system_status,date,sizeof date);plz_status_battery_text(&v->system_status,battery,sizeof battery);
 if(v->reload_confirm||v->hot_reload)hot_reload_paint(v,&p);
 else if(v->show_layout)plz_layout_editor_paint(&v->layout_editing,v->layout_selected,v->layout_invalid,&p,v->appearance.style,&v->appearance.palettes[v->appearance.style]);
 else if(v->show_audio)plz_audio_paint(v->audio_pref,plz_audio_device_status(v->audio),v->audio_selected,&p,v->appearance.style,&v->appearance.palettes[v->appearance.style]);
 else if(v->show_system)plz_system_paint(&v->system_status,&p,v->appearance.style,&v->appearance.palettes[v->appearance.style]);
 else if(v->organization.stage!=PLZ_ORG_CLOSED)plz_org_paint(&v->organization,plz_session_library(s),&p,v->appearance.style,&v->appearance.palettes[v->appearance.style]);
 else if(v->show_updates)plz_update_paint(&v->updates,&p,v->appearance.style,&v->appearance.palettes[v->appearance.style]);
 else if(v->show_settings)plz_settings_paint(v->settings_selected,&p,v->appearance.style,&v->appearance.palettes[v->appearance.style]);
 else if(v->show_editor)plz_color_editor_paint(&v->editing,&v->editor,&p);
 else if(plz_menu_layout_config(v->appearance.style,v->count,v->selected,&v->layout,&layout)){
  layout.background_rgba=v->background.rgba;layout.background_w=v->background.w;layout.background_h=v->background.h;
  if(!v->recovery)plz_icon_cache_page_with_override(v->icons,&layout,v->entry,v->visual,v->count,read_icon,custom_icon,v);
  plz_menu_paint_status(&layout,&v->appearance.palettes[v->appearance.style],v->visual,v->count,&p,time,date,battery);
 }
 label(&overlay,12,2,900,40,16,0xf4f7ff,v->hot_reload||v->reload_confirm?"kaiHEN Hot Reload":v->recovery?"RECOVERY | D-pad Move | A Open ordinary NRO | B / + Exit":v->show_layout?"Layout | Left/Right Adjust | A Save | B Cancel":v->show_audio?"Audio | Left/Right Adjust | A Save | X Reload | B Back":v->show_system?"System information | X Refresh | B Back":v->organization.stage!=PLZ_ORG_CLOSED?"Library tools | A Confirm | B Cancel":v->show_updates?"Updates | X Check releases | A Open selected updater | B Back":v->show_settings?"Settings | A Open | B Back":v->show_editor?
   "A Save colors | B Cancel":
   "L/R Style | D-pad Move | ZL/ZR Page | B View | X Fav | Y/- Tools | A Open | + Settings");
 char top[120];snprintf(top,sizeof top,"%s  |  %s",time,battery);label(&overlay,922,2,346,40,19,0xf4f7ff,top);
 PlzScanStats stat=plz_session_scan_stats(s);char text[256];
 snprintf(text,sizeof text,"%s | %zu visible | %" PRIu64 " scanned | %.120s",view_name(v->library_view.kind),v->count,stat.visited,*v->notice?v->notice:"No NUP launch or FPS claim");
 label(&overlay,12,678,1256,40,16,0xf4f7ff,text);
 if(v->pointer_event.active&&(v->pointer_event.source==PLZ_POINTER_USB||v->pointer_event.source==PLZ_POINTER_JOYCON)){
  int x=0,y=0;if(plz_pointer_map(v->pointer_event.x,v->pointer_event.y,PLZ_FRAME_WIDTH,PLZ_FRAME_HEIGHT,&x,&y)){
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
 Result rc=framebufferCreate(&framebuffer,window,PLZ_FRAME_WIDTH,PLZ_FRAME_HEIGHT,PIXEL_FORMAT_RGBA_8888,2);
 if(R_FAILED(rc))return 2;
 rc=framebufferMakeLinear(&framebuffer);
 if(R_FAILED(rc)){framebufferClose(&framebuffer);return 3;}
 PadState pad;padConfigureInput(1,HidNpadStyleSet_NpadStandard);padInitializeDefault(&pad);padUpdate(&pad);
 const u64 recovery_buttons=HidNpadButton_L|HidNpadButton_R;
 bool recovery=(padGetButtons(&pad)&recovery_buttons)==recovery_buttons;
 bool dir_ok=!recovery&&ensure_directory(CONFIG_ROOT)&&ensure_directory(CONFIG_DIR);
 PlzSession*s=plz_session_new_mode("sdmc:/",CONFIG_DIR,PLZ_LIBRARY_MAX,recovery);
 View*v=calloc(1,sizeof *v);int result=0;
 if(v){v->recovery=recovery;v->icons=plz_icon_cache_new();v->visual=calloc(PLZ_LIBRARY_MAX,sizeof *v->visual);v->entry=calloc(PLZ_LIBRARY_MAX,sizeof *v->entry);}
 if(!v||!v->visual||!v->entry||!s){result=4;goto cleanup;}
 plz_appearance_defaults(&v->appearance);plz_library_view_init(&v->library_view);v->library_view.sort=plz_library_sort_mode(plz_session_library(s));plz_update_init(&v->updates);
 if(dir_ok){PlzAppearanceResult a=plz_appearance_load(&v->appearance,CONFIG_DIR);snprintf(v->notice,sizeof v->notice,"%s",save_status(a));}
 plz_layout_defaults(&v->layout);if(dir_ok)(void)plz_layout_load(CONFIG_DIR,&v->layout);if(!recovery)background_reload(v);
 v->audio_pref=v->audio_saved=plz_audio_pref_defaults();if(dir_ok&&plz_audio_pref_load(CONFIG_DIR,&v->audio_pref)==PLZ_AUDIO_PREF_OK)v->audio_saved=v->audio_pref;
 audio_resume(v);plz_audio_device_event(v->audio,v->appearance.style,PLZ_AUDIO_STARTUP);
 if(!recovery)plz_system_open(&v->system_device);
 PlzInstalledProvider provider={0};if(!recovery)v->ns=plz_installed_ns_open(&provider);plz_installed_init(&v->installed,v->ns?&provider:NULL);
 entries(v,s);
 if(!recovery)plz_pointer_device_open(&v->pointer,PLZ_FRAME_WIDTH,PLZ_FRAME_HEIGHT);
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
 if(v){if(v->hot_reload){if(plz_hot_reload_must_exit(plz_hot_reload_poll(v->hot_reload)))__nx_applet_exit_mode=1;plz_hot_reload_close(v->hot_reload);v->hot_reload=NULL;}plz_pointer_device_close(&v->pointer);audio_suspend(v);release_stop(v);plz_installed_ns_close(v->ns);plz_system_close(&v->system_device);plz_icon_cache_free(v->icons);plz_background_free(&v->background);free(v->visual);free(v->entry);free(v);}
 plz_session_free(s);
 framebufferClose(&framebuffer);
 return result;
}
