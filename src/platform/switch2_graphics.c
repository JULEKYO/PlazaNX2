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
 PlzLibraryView library_view;
 PlzAppearance appearance,editing;
 PlzColorEditor editor;
 bool show_editor;
 char notice[128];
} View;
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
 if(!plz_library_view_rebuild(&v->library_view,l))plz_library_view_select(&v->library_view,l,PLZ_VIEW_ALL,0);
 v->count=v->library_view.count;v->selected=v->library_view.selected;v->last_candidates=plz_session_scan_stats(s).candidates;
 for(size_t i=0;i<v->count;i++){
  const PlzEntry*e=plz_library_view_entry(&v->library_view,l,i);
  const PlzFolder*f=plz_library_view_folder(&v->library_view,l,i);
  v->entry[i]=e;
  if(f){v->visual[i]=(PlzVisualEntry){f->name,"Virtual folder",f->color?f->color:0xb38b42,"F",false};continue;}
  if(!e){v->visual[i]=(PlzVisualEntry){"Unavailable","Unknown",0x555555,"?",false};continue;}
  bool hb=e->kind==PLZ_HOME_BREW;
  const char*kind=hb?"Homebrew NRO":e->kind==PLZ_INSTALLED_TITLE?"Installed title (inventory)":e->platform==PLZ_PLATFORM_SWITCH1?"Switch 1 inventory":e->platform==PLZ_PLATFORM_SWITCH2?"Switch 2 inventory":"Game inventory - unknown";
  v->visual[i]=(PlzVisualEntry){e->name,kind,hb?0x4879bb:0x556b78,hb?"HB":"G",e->favourite};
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
static bool handle(View*v,PlzSession*s,u64 keys,bool dir_ok){
 if(v->show_editor){
  if(keys&HidNpadButton_B){v->show_editor=false;return false;}
  if(keys&HidNpadButton_A){
   PlzAppearanceResult r=dir_ok?plz_appearance_save(&v->editing,CONFIG_DIR):PLZ_APPEAR_IO;
   snprintf(v->notice,sizeof v->notice,"%s",save_status(r));
   if(r==PLZ_APPEAR_OK){v->appearance=v->editing;v->show_editor=false;}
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
 if(keys&HidNpadButton_Y){
  v->editing=v->appearance;plz_color_editor_start(&v->editor);v->show_editor=true;return false;
 }
 if(keys&HidNpadButton_L)plz_appearance_style(&v->appearance,(PlzStyle)((v->appearance.style+PLZ_STYLE_COUNT-1)%PLZ_STYLE_COUNT));
 if(keys&HidNpadButton_R)plz_appearance_style(&v->appearance,(PlzStyle)((v->appearance.style+1)%PLZ_STYLE_COUNT));
 if(keys&HidNpadButton_Minus){(void)plz_session_rescan(s);v->library_view.selected=0;entries(v,s);}
 int dx=!!(keys&HidNpadButton_AnyRight)-!!(keys&HidNpadButton_AnyLeft);
 int dy=!!(keys&HidNpadButton_AnyDown)-!!(keys&HidNpadButton_AnyUp);
 int p=!!(keys&HidNpadButton_ZR)-!!(keys&HidNpadButton_ZL);
 if(dx||dy||p){v->selected=plz_menu_move(v->appearance.style,v->count,v->selected,dx,dy,p);plz_library_view_choose(&v->library_view,v->selected);}
 if((keys&HidNpadButton_A)&&v->count){
  const PlzFolder*f=plz_library_view_folder(&v->library_view,l,v->selected);
  if(f){plz_library_view_select(&v->library_view,l,PLZ_VIEW_FOLDER,f->id);entries(v,s);return false;}
  if(!v->entry[v->selected]||v->entry[v->selected]->kind!=PLZ_HOME_BREW){snprintf(v->notice,sizeof v->notice,"Inventory only - open existing BreRun for supported games");return false;}
  const PlzLoader loader={loader_available,loader_set_next,NULL};
  PlzLaunchResult r=plz_launch_homebrew(s,v->entry[v->selected]->path,&loader);
  if(r==PLZ_LAUNCH_READY)return true;
  snprintf(v->notice,sizeof v->notice,"%s",r==PLZ_LAUNCH_NOT_HOME_BREW?"Not a fresh ordinary NRO":r==PLZ_LAUNCH_UNAVAILABLE?"Loader ABI unavailable":"Loader request rejected");
 }
 return false;
}
static void label(const PlzPaint*p,int x,int y,int w,int h,int size,uint32_t c,const char*s){
 p->text(p->ctx,(PlzRect){x,y,w,h},size,c,PLZ_TEXT_LEFT,s);
}
static bool frame(void *pixels,uint32_t stride,View*v,PlzSession*s){
 PlzRaster full,menu;PlzMenuLayout layout;
 if(!plz_raster_init(&full,pixels,stride,PLZ_FRAME_WIDTH,PLZ_FRAME_HEIGHT))return false;
 plz_raster_clear(&full,0x141d2a);
 int band=PLZ_FRAME_HEIGHT/16;
 if(!plz_raster_init(&menu,(uint8_t*)pixels+(size_t)band*stride,stride,PLZ_FRAME_WIDTH,PLZ_FRAME_HEIGHT-2*band))return false;
 PlzPaint p=plz_raster_paint(&menu),overlay=plz_raster_paint(&full);
 if(v->show_editor)plz_color_editor_paint(&v->editing,&v->editor,&p);
 else if(plz_menu_layout(v->appearance.style,v->count,v->selected,&layout))
  plz_menu_paint(&layout,&v->appearance.palettes[v->appearance.style],v->visual,v->count,&p);
 label(&overlay,12,2,1256,40,18,0xf4f7ff,v->show_editor?
   "GRAPHICS SMOKE | A Save colors | B Cancel | + Exit":
   "L/R Style | D-pad Move | ZL/ZR Page | B View | X Favourite | Y Colors | A Open | - Rescan | + Exit");
 PlzScanStats stat=plz_session_scan_stats(s);char text[160];
 snprintf(text,sizeof text,"%s | %zu visible | %" PRIu64 " scanned | %s",view_name(v->library_view.kind),v->count,stat.visited,*v->notice?v->notice:"No NUP launch or FPS claim");
 label(&overlay,12,678,1256,40,16,0xf4f7ff,text);return true;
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
 bool dir_ok=ensure_directory(CONFIG_ROOT)&&ensure_directory(CONFIG_DIR);
 PlzSession*s=plz_session_new("sdmc:/",CONFIG_DIR,PLZ_LIBRARY_MAX);
 View*v=calloc(1,sizeof *v);int result=0;
 if(v){v->visual=calloc(PLZ_LIBRARY_MAX,sizeof *v->visual);v->entry=calloc(PLZ_LIBRARY_MAX,sizeof *v->entry);}
 if(!v||!v->visual||!v->entry||!s){result=4;goto cleanup;}
 plz_appearance_defaults(&v->appearance);plz_library_view_init(&v->library_view);
 if(dir_ok){PlzAppearanceResult a=plz_appearance_load(&v->appearance,CONFIG_DIR);snprintf(v->notice,sizeof v->notice,"%s",save_status(a));}
 entries(v,s);
 PadState pad;padConfigureInput(1,HidNpadStyleSet_NpadStandard);padInitializeDefault(&pad);
 while(appletMainLoop()){
  padUpdate(&pad);u64 keys=padGetButtonsDown(&pad);
  if(keys&HidNpadButton_Plus)break;
  if(plz_session_scan_state(s)==PLZ_SCAN_ACTIVE)plz_session_tick(s,4);
  if(v->last_candidates!=plz_session_scan_stats(s).candidates)entries(v,s);
  if(handle(v,s,keys,dir_ok))break;
  uint32_t stride=0;void*pix=framebufferBegin(&framebuffer,&stride);
  if(!pix){result=5;break;}
  bool ok=frame(pix,stride,v,s);
  framebufferEnd(&framebuffer); /* every successful Begin has one End */
  if(!ok){result=6;break;}
 }
 cleanup:
 if(v){free(v->visual);free(v->entry);free(v);}
 plz_session_free(s);
 framebufferClose(&framebuffer);
 return result;
}
