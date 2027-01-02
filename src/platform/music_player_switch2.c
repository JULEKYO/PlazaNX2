/* SPDX-License-Identifier: ISC
 * Separate foreground player, using the existing native local audio and cover workers. */
#include <switch.h>
#include "device.h"
#include "local_player_view.h"
#include "album_art_worker.h"
#include "raster.h"
#include "appearance.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <errno.h>
typedef struct {
 PlzAudioDevice*audio;PlzLocalView view;PlzAudioPreferences pref;
 PlzAlbumWorker*worker;PlzAlbumThumb*thumb;PlzAlbumState art_state;
 char path[PLZ_LOCAL_PATH_LIMIT],notice[100];uint64_t token,catalog_generation;
} Player;
static bool directory(const char*p){
 struct stat s;
 if(mkdir(p,0777)!=0&&errno!=EEXIST)return false;
 return !stat(p,&s)&&S_ISDIR(s.st_mode);
}
static void snapshot(Player*p,PlzLocalDeviceSnapshot*s){
 size_t page=plz_local_view_page(&p->view);
 plz_audio_device_local_browse(p->audio,&p->view.browse,page,s);plz_local_view_sync(&p->view,s);
 if(page!=plz_local_view_page(&p->view))plz_audio_device_local_browse(p->audio,&p->view.browse,plz_local_view_page(&p->view),s);
}
static void art_cancel(Player*p){
 if(p->worker)plz_album_worker_cancel(p->worker);
 free(p->thumb);p->thumb=NULL;p->path[0]=0;p->art_state=PLZ_ART_NONE;
 if(!++p->token)++p->token;
}
static void art_tick(Player*p,const PlzLocalDeviceSnapshot*s){
 const char*path="";
 if(!s->busy){
  if(s->active)path=s->current_relative;
  else if(p->view.selected>=s->first&&p->view.selected-s->first<s->count&&!s->row_missing[p->view.selected-s->first])path=s->row[p->view.selected-s->first].relative;
 }
 if(!*path||!plz_album_relative_allowed(path)){if(p->path[0])art_cancel(p);return;}
 if(strcmp(path,p->path)||s->generation!=p->catalog_generation){
  art_cancel(p);strcpy(p->path,path);p->catalog_generation=s->generation;
  if(!p->worker)p->worker=plz_album_worker_open("sdmc:/");
  p->art_state=plz_album_worker_request(p->worker,path,p->token)?PLZ_ART_LOADING:PLZ_ART_UNSUPPORTED;
 }
 if(p->art_state!=PLZ_ART_LOADING)return;
 PlzAlbumThumb*t=plz_album_worker_take(p->worker);
 if(t){
  if(t->generation==p->token&&!strcmp(t->relative,p->path)){
   p->art_state=t->state;if(t->state==PLZ_ART_READY){free(p->thumb);p->thumb=t;t=NULL;}
  }
  free(t);
 }else if(plz_album_worker_failed(p->worker,p->token))p->art_state=PLZ_ART_UNSUPPORTED;
}
static bool action(Player*p,PlzPlayerAction a){
 switch(a.kind){
 case PLZ_PLAYER_BACK:return false;
 case PLZ_PLAYER_REFRESH:snprintf(p->notice,sizeof p->notice,"%s",plz_audio_device_local_refresh(p->audio)?"":"Stop playback or wait for current scan.");break;
 case PLZ_PLAYER_COMMAND:snprintf(p->notice,sizeof p->notice,"%s",plz_audio_device_local_command(p->audio,a.command)?"":"Command not accepted; wait or refresh.");break;
 case PLZ_PLAYER_VOLUME:{
  int n=(int)p->pref.music+a.volume_delta;p->pref.music=(unsigned)(n<0?0:n>100?100:n);
  plz_audio_device_gains(p->audio,PLZ_SWITCH_2,p->pref);p->notice[0]=0;break;}
 default:break;
 }
 return true;
}
int main(void){
 Framebuffer fb={0};NWindow*w=nwindowGetDefault();if(!w)return 1;
 unsigned width=1920,height=1080;
 Result rc=framebufferCreate(&fb,w,width,height,PIXEL_FORMAT_RGBA_8888,2);
 if(R_FAILED(rc)){width=1280;height=720;rc=framebufferCreate(&fb,w,width,height,PIXEL_FORMAT_RGBA_8888,2);}
 if(R_FAILED(rc))return 2;
 rc=framebufferMakeLinear(&fb);
 if(R_FAILED(rc)&&width>1280){framebufferClose(&fb);width=1280;height=720;rc=framebufferCreate(&fb,w,width,height,PIXEL_FORMAT_RGBA_8888,2);if(R_FAILED(rc))return 2;rc=framebufferMakeLinear(&fb);}
 if(R_FAILED(rc)){framebufferClose(&fb);return 3;}
 Player*p=calloc(1,sizeof *p);if(!p){framebufferClose(&fb);return 4;}
 /* Share only the existing app-owned playlist. No preferences, save files,
  * launcher database, or runtime/system paths are written. */
 (void)(directory("sdmc:/switch")&&directory("sdmc:/switch/Plaza-NX2")&&directory("sdmc:/switch/Plaza-NX2/config"));
 p->pref=(PlzAudioPreferences){100,0,false,false}; /* no theme or SFX */
 plz_local_view_open(&p->view);p->view.standalone=true;
 p->audio=plz_audio_device_open(PLZ_SWITCH_2,p->pref);
 if(p->audio)(void)plz_audio_device_local_refresh(p->audio);
 PadState pad;padConfigureInput(1,HidNpadStyleSet_NpadStandard);padInitializeDefault(&pad);
 PlzAppearance appearance;plz_appearance_defaults(&appearance);
 int result=0;
 while(appletMainLoop()){
  padUpdate(&pad);u64 keys=padGetButtonsDown(&pad);if(keys&HidNpadButton_Plus)break;
  PlzLocalDeviceSnapshot s;snapshot(p,&s);
  if(keys&&!action(p,plz_local_view_command(&p->view,&s,
   !!(keys&HidNpadButton_AnyRight)-!!(keys&HidNpadButton_AnyLeft),
   !!(keys&HidNpadButton_AnyDown)-!!(keys&HidNpadButton_AnyUp),
   !!(keys&HidNpadButton_R)-!!(keys&HidNpadButton_L),
   !!(keys&HidNpadButton_A),!!(keys&HidNpadButton_B))))break;
  snapshot(p,&s);art_tick(p,&s);
  uint32_t stride=0;void*pix=framebufferBegin(&fb,&stride);if(!pix){result=5;break;}
  PlzRaster raster;bool ok=plz_raster_init(&raster,pix,stride,(int)width,(int)height);
  if(ok){PlzPaint paint=plz_raster_paint(&raster);const PlzCustomColors*pal=&appearance.palettes[PLZ_SWITCH_2];
   plz_local_view_paint_art(&p->view,&s,p->pref.music,&paint,PLZ_SWITCH_2,pal,p->thumb,p->art_state);
   if(p->notice[0]&&!p->view.official_help&&!p->view.group_picker){paint.rect(paint.ctx,(PlzRect){300,656,573,50},8,plz_theme_color(PLZ_SWITCH_2,pal,PLZ_BG));paint.text(paint.ctx,(PlzRect){300,656,573,50},16,plz_theme_color(PLZ_SWITCH_2,pal,PLZ_TEXT),PLZ_TEXT_LEFT,p->notice);}
  }
  framebufferEnd(&fb);if(!ok){result=6;break;}
 }
 art_cancel(p);plz_album_worker_close(p->worker);plz_audio_device_close(p->audio);free(p);framebufferClose(&fb);return result;
}
