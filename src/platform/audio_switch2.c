/* SPDX-License-Identifier: ISC
 * Dedicated mixer/audio IPC thread; user files first, optional original fallback; no protected music bundled. */
#include "device.h"
#include "mixer.h"
#include <switch.h>
#include <malloc.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define ROOT "sdmc:/switch/Plaza-NX2"
#define LEGACY "sdmc:/config/plazanx2"
#define BUFFERS 6
#define AUDIO_BYTES 4096
#define EVENT_QUEUE 8
#define LOCAL_QUEUE 8
#define SD_ROOT "sdmc:/"
#define PLAYLIST_CONFIG ROOT "/config"
typedef struct {PlzStyle style;PlzAudioEvent event;} SoundCommand;
struct PlzAudioDevice {
 Thread thread;Mutex lock;bool stop,started,music_pending,gains_pending;
 PlzStyle style;PlzAudioPreferences pref;
 SoundCommand events[EVENT_QUEUE];unsigned count;
 bool sfx_checked[PLZ_STYLE_COUNT][PLZ_AUDIO_EVENT_COUNT];
 char sfx_paths[PLZ_STYLE_COUNT][PLZ_AUDIO_EVENT_COUNT][180];
 PlzAudioDeviceStatus status;
 Thread catalog_thread;bool catalog_started,catalog_requested,catalog_busy,local_inflight;
 PlzCatalogStatus catalog_status;uint64_t catalog_generation;
 PlzLocalTrack catalog[PLZ_LOCAL_TRACK_LIMIT],queue[PLZ_LOCAL_TRACK_LIMIT];
 PlzLocalPlaylist playlist;bool playlist_ready,playlist_writable,playlist_pending;
 PlzLocalCommand playlist_command;PlzPlaylistResult playlist_result;
 bool import_pending,import_cancelled;
 PlzLocalCommandKind import_command;PlzImportStage import_stage;PlzImportResult import_result;
 PlzImportFiles import_files;char import_file[PLZ_IMPORT_NAME];PlzLocalPlaylist*import_candidate;
 uint64_t import_generation;
 bool row_member[PLZ_LOCAL_TRACK_LIMIT];
 size_t queue_count,row_catalog[PLZ_LOCAL_TRACK_LIMIT],row_queue[PLZ_LOCAL_TRACK_LIMIT],queue_row[PLZ_LOCAL_TRACK_LIMIT];
 PlzLocalCommand local_commands[LOCAL_QUEUE];unsigned local_count;
 bool local_active,local_paused,local_shuffle;PlzLocalRepeat local_repeat;
 PlzLocalResult local_result;size_t local_current;uint64_t local_position,local_duration;
 char local_title[128],local_artist[128],local_album[128],local_relative[PLZ_LOCAL_PATH_LIMIT];
};
static const char*style_dir(PlzStyle s){static const char*n[]={"Wii","DS","3DS","WiiU","Switch","Switch2"};return (unsigned)s<PLZ_STYLE_COUNT?n[s]:NULL;}
static const char*event_name(PlzAudioEvent e){static const char*n[]={"select","confirm","back","folder_open","folder_close","page","launch","error","startup"};return (unsigned)e<PLZ_AUDIO_EVENT_COUNT?n[e]:NULL;}
static void set_state(PlzAudioDevice*d,PlzAudioDeviceState state,bool active,unsigned errors,PlzMusicResult music,PlzAudioFailure failure,Result native_result){
 mutexLock(&d->lock);d->status=(PlzAudioDeviceStatus){.state=state,.music_active=active,.stream_errors=errors,.music=music,.failure=failure,.native_result=native_result};mutexUnlock(&d->lock);
}
static PlzMusicResult music(PlazaAudioMixer*m,PlzStyle style,PlzAudioPreferences p){
 if(plazaAudioSetGains(m,p.music,p.sfx)!=PLAZA_AUDIO_OK)return(PlzMusicResult){.state=PLZ_MUSIC_IO_ERROR};
 return p.homebrew_channel?plz_music_load_hbc(m,ROOT,LEGACY,p.enabled):plz_music_load(m,ROOT,LEGACY,style_dir(style),p.enabled);
}
static bool try_sound(PlzAudioDevice*d,PlazaAudioMixer*m,SoundCommand cmd,const char*path){
 PlazaAudioResult r=plazaAudioPlaySfx(m,path);
 if(r==PLAZA_AUDIO_BUSY)return true;
 if(r!=PLAZA_AUDIO_OK)return false;
 strcpy(d->sfx_paths[cmd.style][cmd.event],path);d->sfx_checked[cmd.style][cmd.event]=true;return true;
}
static void sound(PlzAudioDevice*d,PlazaAudioMixer*m,SoundCommand cmd){
 if(d->sfx_checked[cmd.style][cmd.event]){
  const char*cached=d->sfx_paths[cmd.style][cmd.event];
  if(*cached)(void)plazaAudioPlaySfx(m,cached);
  return;
 }
 char path[180];const char*theme=style_dir(cmd.style),*name=event_name(cmd.event);if(!name)return;
 static const char*exts[]={"wav","opus"};
 for(unsigned i=0;i<2;i++){
  if(theme){snprintf(path,sizeof path,ROOT "/themes/%s/sfx/%s.%s",theme,name,exts[i]);if(try_sound(d,m,cmd,path))return;}
  snprintf(path,sizeof path,ROOT "/sfx/%s.%s",name,exts[i]);if(try_sound(d,m,cmd,path))return;
  snprintf(path,sizeof path,LEGACY "/sfx/%s.%s",name,exts[i]);if(try_sound(d,m,cmd,path))return;
 }
 /* Prefer the user's original single click, then bundled original procedural fallback. */
 if(try_sound(d,m,cmd,LEGACY "/click.wav"))return;
 if(try_sound(d,m,cmd,ROOT "/sfx/click.wav"))return;
 if(try_sound(d,m,cmd,ROOT "/builtin/click.wav"))return;
 d->sfx_checked[cmd.style][cmd.event]=true;
}
static size_t visible_count(const PlzAudioDevice*d){return d->playlist.selected?d->playlist.count:d->catalog_status.count;}
static void project(PlzAudioDevice*d){
 d->queue_count=plz_playlist_project(&d->playlist,d->catalog,d->catalog_status.count,d->queue,d->row_catalog,d->row_queue,d->queue_row);
 for(size_t i=0;i<visible_count(d);i++)d->row_member[i]=d->playlist.selected||plz_playlist_find(&d->playlist,d->catalog[i].relative)!=SIZE_MAX;
}
static void playlist_edit(PlzAudioDevice*d,PlzLocalCommand cmd){
 PlzLocalPlaylist*next=malloc(sizeof *next);PlzPlaylistResult result=PLZ_PLAYLIST_IO;
 if(next){
  /* Catalog worker is sole writer; commands are blocked until publish.
     Save the immutable candidate outside the audio/render mutex. */
  *next=d->playlist;
  switch(cmd.kind){
  case PLZ_LOCAL_CMD_PLAYLIST_SOURCE:next->selected=!next->selected;result=PLZ_PLAYLIST_OK;break;
  case PLZ_LOCAL_CMD_PLAYLIST_ADD_REMOVE:result=next->selected?plz_playlist_remove(next,cmd.index):plz_playlist_add(next,d->catalog,d->catalog_status.count,cmd.index);break;
  case PLZ_LOCAL_CMD_PLAYLIST_UP:result=plz_playlist_move(next,cmd.index,-1);break;
  case PLZ_LOCAL_CMD_PLAYLIST_DOWN:result=plz_playlist_move(next,cmd.index,1);break;
  default:result=PLZ_PLAYLIST_INVALID;break;
  }
  if(result==PLZ_PLAYLIST_OK)result=plz_playlist_save(next,PLAYLIST_CONFIG);
 }
 mutexLock(&d->lock);
 if(result==PLZ_PLAYLIST_OK){d->playlist=*next;project(d);}
 d->playlist_result=result;d->playlist_pending=false;d->catalog_generation++;
 mutexUnlock(&d->lock);free(next);
}
static bool import_busy(PlzImportStage s){return s==PLZ_IMPORT_LISTING||s==PLZ_IMPORT_PREVIEWING||s==PLZ_IMPORT_APPLYING;}
static void import_reset(PlzAudioDevice*d){
 free(d->import_candidate);d->import_candidate=NULL;d->import_stage=PLZ_IMPORT_CLOSED;
 d->import_pending=d->import_cancelled=false;memset(&d->import_files,0,sizeof d->import_files);d->import_file[0]=0;
}
static void import_work(PlzAudioDevice*d,PlzLocalCommandKind command){
 PlzImportFiles files={0};PlzLocalPlaylist*next=NULL;PlzImportResult r=PLZ_IMPORT_IO;
 if(command==PLZ_LOCAL_CMD_IMPORT_LIST)r=plz_playlist_import_list(SD_ROOT,&files);
 else{
  next=calloc(1,sizeof *next);
  if(next)r=plz_playlist_import_preview(SD_ROOT,d->import_file,d->catalog,d->catalog_status.count,next);
  if(command==PLZ_LOCAL_CMD_IMPORT_APPLY&&r==PLZ_IMPORT_OK){
   const PlzLocalPlaylist*p=d->import_candidate;
   if(!p||p->count!=next->count||memcmp(p->identity,next->identity,p->count*sizeof p->identity[0]))r=PLZ_IMPORT_CHANGED;
   else if(plz_playlist_save(next,PLAYLIST_CONFIG)!=PLZ_PLAYLIST_OK)r=PLZ_IMPORT_IO;
  }
 }
 mutexLock(&d->lock);
 if(d->import_cancelled){import_reset(d);mutexUnlock(&d->lock);free(next);return;}
 d->import_result=r;d->import_pending=false;
 if(command==PLZ_LOCAL_CMD_IMPORT_LIST){d->import_files=files;d->import_stage=PLZ_IMPORT_FILES_READY;}
 else if(command==PLZ_LOCAL_CMD_IMPORT_PREVIEW){
  free(d->import_candidate);d->import_candidate=NULL;
  if(r==PLZ_IMPORT_OK){d->import_candidate=next;next=NULL;d->import_generation=d->catalog_generation;d->import_stage=PLZ_IMPORT_REVIEW;}
  else d->import_stage=PLZ_IMPORT_RESULT;
 }else{
  if(r==PLZ_IMPORT_OK){d->playlist=*next;project(d);d->catalog_generation++;d->playlist_result=PLZ_PLAYLIST_OK;}
  free(d->import_candidate);d->import_candidate=NULL;d->import_stage=PLZ_IMPORT_RESULT;
 }
 mutexUnlock(&d->lock);free(next);
}
static void catalog_worker(void*context){
 PlzAudioDevice*d=context;
 PlzLocalPlaylist*loaded=calloc(1,sizeof *loaded);PlzPlaylistResult initial=loaded?plz_playlist_load(loaded,PLAYLIST_CONFIG):PLZ_PLAYLIST_IO;
 mutexLock(&d->lock);if(loaded)d->playlist=*loaded;d->playlist_ready=true;d->playlist_result=initial;
 d->playlist_writable=initial==PLZ_PLAYLIST_OK||initial==PLZ_PLAYLIST_MISSING||initial==PLZ_PLAYLIST_BACKUP;mutexUnlock(&d->lock);free(loaded);
 for(;;){
  mutexLock(&d->lock);bool stop=d->stop,refresh=d->catalog_requested,edit=d->playlist_pending,import=d->import_pending;PlzLocalCommand change=d->playlist_command;PlzLocalCommandKind request=d->import_command;d->catalog_requested=false;mutexUnlock(&d->lock);
  if(edit)playlist_edit(d,change);
  if(stop)break;
  if(import)import_work(d,request);
  if(!refresh){svcSleepThread(30000000);continue;}
  PlzLocalCatalog*c=plz_local_catalog_open(SD_ROOT);
  PlzCatalogStatus status={.state=PLZ_CATALOG_ERROR};
  if(c)do{
   status=plz_local_catalog_step(c,8);
   mutexLock(&d->lock);stop=d->stop;d->catalog_status=status;mutexUnlock(&d->lock);
   if(stop)break;
   svcSleepThread(3000000);
  }while(status.state==PLZ_CATALOG_SCANNING);
  mutexLock(&d->lock);
  if(!d->stop){d->catalog_status=status;for(size_t i=0;c&&i<status.count;i++)d->catalog[i]=*plz_local_catalog_track(c,i);project(d);d->catalog_generation++;d->catalog_busy=false;}
  mutexUnlock(&d->lock);plz_local_catalog_close(c);
 }
}
static void local_status(PlzAudioDevice*d,PlazaAudioMixer*m,PlzLocalPlayer*p,PlzLocalResult result,bool shuffle,PlzLocalRepeat repeat){
 PlazaAudioTransport t=plazaAudioTransport(m);size_t index=plz_local_current(p);const PlzLocalTrack*track=plz_local_track(p,index);
 mutexLock(&d->lock);
 d->local_active=index!=SIZE_MAX;d->local_current=index<d->queue_count?d->queue_row[index]:SIZE_MAX;d->local_paused=track&&t.paused;d->local_position=track?t.position:0;d->local_duration=track?t.duration:0;
 d->local_result=result;d->local_inflight=false;d->local_shuffle=shuffle;d->local_repeat=repeat;
 if(track){strcpy(d->local_title,track->title);strcpy(d->local_artist,track->artist);strcpy(d->local_album,track->album);strcpy(d->local_relative,track->relative);}
 else{d->local_title[0]=0;d->local_artist[0]=0;d->local_album[0]=0;d->local_relative[0]=0;}
 mutexUnlock(&d->lock);
}
static bool commands(PlzAudioDevice*d,PlazaAudioMixer*m,PlzMusicResult*selection,PlzLocalPlayer**player,uint64_t*adopted,bool*theme_dirty,PlzLocalResult*local_result,bool*shuffle,PlzLocalRepeat*repeat){
 SoundCommand e[EVENT_QUEUE];unsigned n;bool replace,gains,stop,local_valid,local_pending;PlzLocalCommand cmd={0};PlzAudioPreferences p;PlzStyle style;
 mutexLock(&d->lock);stop=d->stop;replace=d->music_pending;d->music_pending=false;gains=d->gains_pending;d->gains_pending=false;p=d->pref;style=d->style;n=d->count?1:0;memcpy(e,d->events,n*sizeof e[0]);d->count-=n;memmove(d->events,d->events+n,d->count*sizeof e[0]);
 local_pending=d->local_count!=0;if(local_pending){d->local_inflight=true;cmd=d->local_commands[0];d->local_count--;memmove(d->local_commands,d->local_commands+1,d->local_count*sizeof cmd);}
 local_valid=!d->catalog_busy&&!d->playlist_pending&&cmd.catalog_generation==d->catalog_generation&&cmd.index<visible_count(d)&&d->row_queue[cmd.index]!=SIZE_MAX;size_t play_index=local_valid?d->row_queue[cmd.index]:SIZE_MAX;
 mutexUnlock(&d->lock);
 if(stop)return false;
 bool was_active=plz_local_current(*player)!=SIZE_MAX;
 if(local_pending){
  if(!*player)*player=plz_local_create(m,SD_ROOT);
  PlzLocalPlayer*local=*player;
  if(!local)*local_result=PLZ_LOCAL_IO;
  else if(cmd.kind==PLZ_LOCAL_CMD_PLAY){
   if(!local_valid)*local_result=PLZ_LOCAL_INVALID;
   else{
    if(*adopted!=cmd.catalog_generation){
     mutexLock(&d->lock);
     bool same=!d->catalog_busy&&!d->playlist_pending&&d->catalog_generation==cmd.catalog_generation;
     *local_result=same?plz_local_adopt(local,d->queue,d->queue_count):PLZ_LOCAL_INVALID;
     mutexUnlock(&d->lock);
     if(*local_result==PLZ_LOCAL_OK)*adopted=cmd.catalog_generation;
    }
    if(*adopted==cmd.catalog_generation)*local_result=plz_local_play(local,play_index);
   }
  }else if(cmd.kind==PLZ_LOCAL_CMD_REPEAT){*repeat=(PlzLocalRepeat)(((unsigned)*repeat+1)%3);plz_local_repeat(local,*repeat);*local_result=PLZ_LOCAL_OK;}
  else if(cmd.kind==PLZ_LOCAL_CMD_SHUFFLE){*shuffle=!*shuffle;plz_local_shuffle(local,*shuffle,(uint32_t)armGetSystemTick());*local_result=PLZ_LOCAL_OK;}
  else if(was_active){
   PlazaAudioTransport t=plazaAudioTransport(m);
   switch(cmd.kind){
   case PLZ_LOCAL_CMD_STOP:*local_result=plz_local_stop(local);break;
   case PLZ_LOCAL_CMD_PAUSE:*local_result=plz_local_pause(local,!t.paused);break;
   case PLZ_LOCAL_CMD_NEXT:*local_result=plz_local_next(local);break;
   case PLZ_LOCAL_CMD_PREVIOUS:*local_result=plz_local_previous(local);break;
   case PLZ_LOCAL_CMD_SEEK_BACK:case PLZ_LOCAL_CMD_SEEK_FORWARD:{
    uint64_t step=PLAZA_AUDIO_RATE*10u,target=cmd.kind==PLZ_LOCAL_CMD_SEEK_BACK?(t.position>step?t.position-step:0):t.duration>t.position+step?t.position+step:t.duration?t.duration-1:0;
    *local_result=plz_local_seek(local,target);break;}
   default:break;
   }
  }else *local_result=PLZ_LOCAL_INVALID;
 }
 bool active=plz_local_current(*player)!=SIZE_MAX;
 if(active)*theme_dirty=true;
 if(replace){
  memset(d->sfx_checked,0,sizeof d->sfx_checked);memset(d->sfx_paths,0,sizeof d->sfx_paths);plazaAudioClearSfxCache(m);
  if(active)(void)plazaAudioSetGains(m,p.music,p.sfx);
 }
 if(!active&&(replace||*theme_dirty)){*selection=music(m,style,p);*theme_dirty=false;}
 else if(gains)(void)plazaAudioSetGains(m,p.music,p.sfx);
 if(p.sfx)for(unsigned i=0;i<n;i++)sound(d,m,e[i]);
 local_status(d,m,*player,*local_result,*shuffle,*repeat);
 return true;
}
static bool submit(PlazaAudioMixer*m,PlzLocalPlayer*p,PlzLocalResult*result,AudioOutBuffer*b,Result*rc){
 if(plz_local_current(p)!=SIZE_MAX){PlzLocalResult r=plz_local_render(p,b->buffer,AUDIO_BYTES/4);if(r!=PLZ_LOCAL_OK)*result=r;}
 else if(plazaAudioRender(m,b->buffer,AUDIO_BYTES/4)!=PLAZA_AUDIO_OK)return false;
 armDCacheFlush(b->buffer,AUDIO_BYTES);
 *rc=audoutAppendAudioOutBuffer(b);return R_SUCCEEDED(*rc);
}
static uint64_t now_ns(void){return armTicksToNs(armGetSystemTick());}
static void worker(void*context){
 PlzAudioDevice*d=context;AudioOutBuffer b[BUFFERS]={0};bool owned[BUFFERS]={0},opened=false,running=false;
 PlzMusicResult selection={.state=PLZ_MUSIC_NOT_CHECKED};PlzAudioFailure failure=PLZ_AUDIO_FAIL_NONE;Result rc=0;
 PlzLocalPlayer*player=NULL;uint64_t adopted=UINT64_MAX;bool theme_dirty=false,shuffle=false;PlzLocalRepeat repeat=PLZ_LOCAL_REPEAT_NONE;PlzLocalResult local_result=PLZ_LOCAL_END;
 PlazaAudioMixer*m=plazaAudioCreate();if(!m){failure=PLZ_AUDIO_FAIL_ALLOC;goto out;}
 /* Inspect configured files even if audio service fails: diagnose both. */
 if(!commands(d,m,&selection,&player,&adopted,&theme_dirty,&local_result,&shuffle,&repeat))goto out;
 if(R_FAILED(rc=audoutInitialize())){failure=PLZ_AUDIO_FAIL_INIT;goto out;}
 opened=true;
 if(audoutGetSampleRate()!=PLAZA_AUDIO_RATE||audoutGetChannelCount()!=2||audoutGetPcmFormat()!=PcmFormat_Int16){failure=PLZ_AUDIO_FAIL_FORMAT;goto out;}
 for(unsigned i=0;i<BUFFERS;i++){b[i].buffer=memalign(0x1000,AUDIO_BYTES);if(!b[i].buffer){failure=PLZ_AUDIO_FAIL_ALLOC;goto out;}b[i].buffer_size=AUDIO_BYTES;b[i].data_size=AUDIO_BYTES;}
 if(R_FAILED(rc=audoutStartAudioOut())){failure=PLZ_AUDIO_FAIL_START;goto out;}
 running=true;
 for(unsigned i=0;i<BUFFERS;i++){
  if(!submit(m,player,&local_result,&b[i],&rc)){failure=PLZ_AUDIO_FAIL_QUEUE;goto out;}
  owned[i]=true;
 }
 uint64_t last_release=now_ns();bool released_once=false;
 set_state(d,PLZ_DEVICE_STARTING,false,0,selection,PLZ_AUDIO_FAIL_NONE,0);
 for(;;){
  bool any_release=false;
  for(unsigned j=0;j<BUFFERS;j++){
   AudioOutBuffer*released=NULL;u32 count=0;if(R_FAILED(rc=audoutGetReleasedAudioOutBuffer(&released,&count))){failure=PLZ_AUDIO_FAIL_RELEASE;goto out;}
   if(!count)break;
   unsigned i;for(i=0;i<BUFFERS;i++)if(released==&b[i]&&owned[i])break;
   if(i==BUFFERS){failure=PLZ_AUDIO_FAIL_RELEASE;rc=0;goto out;}
   owned[i]=false;any_release=true;
   if(!submit(m,player,&local_result,&b[i],&rc)){failure=PLZ_AUDIO_FAIL_QUEUE;goto out;}
   owned[i]=true;
  }
  if(any_release){last_release=now_ns();released_once=true;}
  /* Keep the native queue full before filesystem/control work. One effect per
     cycle bounds command latency and avoids bursts of SD open/stat work. */
  if(!commands(d,m,&selection,&player,&adopted,&theme_dirty,&local_result,&shuffle,&repeat))break;
  uint64_t now=now_ns();bool stalled=now>=last_release&&now-last_release>=UINT64_C(2000000000);
  PlazaAudioStats stats=plazaAudioStats(m);
  unsigned errors=stats.stream_errors>UINT32_MAX?UINT32_MAX:(unsigned)stats.stream_errors;
  /* Missing buffer releases for ~2 s: report rather than claim sound.
     Continue polling to recover if the system audio device resumes. */
  PlzAudioDeviceState state=stalled?PLZ_DEVICE_ERROR:released_once?PLZ_DEVICE_READY:PLZ_DEVICE_STARTING;
  set_state(d,state,state==PLZ_DEVICE_READY&&stats.music_active,errors,selection,stalled?PLZ_AUDIO_FAIL_STALLED:PLZ_AUDIO_FAIL_NONE,0);
  svcSleepThread(2000000);
 }
 out:
 if(running){(void)audoutStopAudioOut();bool flushed=false;(void)audoutFlushAudioOutBuffers(&flushed);}
 if(opened)audoutExit();
 for(unsigned i=0;i<BUFFERS;i++)free(b[i].buffer);
 plz_local_destroy(player);local_status(d,m,NULL,PLZ_LOCAL_END,shuffle,repeat);plazaAudioDestroy(m);set_state(d,failure==PLZ_AUDIO_FAIL_NONE?PLZ_DEVICE_UNAVAILABLE:PLZ_DEVICE_ERROR,false,0,selection,failure,rc);
}
PlzAudioDevice*plz_audio_device_open(PlzStyle style,PlzAudioPreferences p){
 if((unsigned)style>=PLZ_STYLE_COUNT||p.music>100||p.sfx>100)return NULL;
 PlzAudioDevice*d=calloc(1,sizeof*d);if(!d)return NULL;
 mutexInit(&d->lock);d->style=style;d->pref=p;d->music_pending=true;d->status.state=PLZ_DEVICE_STARTING;d->local_current=SIZE_MAX;d->local_result=PLZ_LOCAL_END;
 if(R_FAILED(threadCreate(&d->thread,worker,d,NULL,0x10000,0x28,-2))&&
    R_FAILED(threadCreate(&d->thread,worker,d,NULL,0x10000,0x2c,-2))){free(d);return NULL;}
 if(R_FAILED(threadStart(&d->thread))){threadClose(&d->thread);free(d);return NULL;}
 d->started=true;return d;
}
void plz_audio_device_music(PlzAudioDevice*d,PlzStyle style,PlzAudioPreferences p){
 if(!d||(unsigned)style>=PLZ_STYLE_COUNT||p.music>100||p.sfx>100)return;
 mutexLock(&d->lock);d->style=style;d->pref=p;d->music_pending=true;mutexUnlock(&d->lock);
}
void plz_audio_device_gains(PlzAudioDevice*d,PlzStyle style,PlzAudioPreferences p){
 if(!d||(unsigned)style>=PLZ_STYLE_COUNT||p.music>100||p.sfx>100)return;
 mutexLock(&d->lock);if(d->pref.enabled!=p.enabled||d->pref.homebrew_channel!=p.homebrew_channel||d->style!=style)d->music_pending=true;else d->gains_pending=true;d->style=style;d->pref=p;mutexUnlock(&d->lock);
}
void plz_audio_device_event(PlzAudioDevice*d,PlzStyle style,PlzAudioEvent e){
 if(!d||(unsigned)style>=PLZ_STYLE_COUNT||(unsigned)e>=PLZ_AUDIO_EVENT_COUNT)return;
 mutexLock(&d->lock);if(d->count<EVENT_QUEUE){if(!d->count||e!=PLZ_AUDIO_SELECT||d->events[d->count-1].event!=e)d->events[d->count++]=(SoundCommand){style,e};}mutexUnlock(&d->lock);
}
PlzAudioDeviceStatus plz_audio_device_status(PlzAudioDevice*d){
 if(!d)return(PlzAudioDeviceStatus){.state=PLZ_DEVICE_UNAVAILABLE};
 mutexLock(&d->lock);PlzAudioDeviceStatus s=d->status;mutexUnlock(&d->lock);return s;
}
bool plz_audio_device_local_refresh(PlzAudioDevice*d){
 if(!d)return false;
 mutexLock(&d->lock);
 bool allowed=!d->stop&&!d->catalog_busy&&!d->playlist_pending&&d->import_stage==PLZ_IMPORT_CLOSED&&!d->local_active&&!d->local_count&&!d->local_inflight;
 if(allowed){d->catalog_busy=true;d->catalog_requested=true;d->catalog_status=(PlzCatalogStatus){.state=PLZ_CATALOG_SCANNING};}
 mutexUnlock(&d->lock);
 if(!allowed)return false;
 if(!d->catalog_started){
  Result r=threadCreate(&d->catalog_thread,catalog_worker,d,NULL,0x10000,0x2c,-2);
  if(R_SUCCEEDED(r)){r=threadStart(&d->catalog_thread);if(R_FAILED(r))threadClose(&d->catalog_thread);}
  if(R_FAILED(r)){mutexLock(&d->lock);d->catalog_busy=d->catalog_requested=false;d->catalog_status.state=PLZ_CATALOG_ERROR;mutexUnlock(&d->lock);return false;}
  d->catalog_started=true;
 }
 return true;
}
bool plz_audio_device_local_command(PlzAudioDevice*d,PlzLocalCommand cmd){
 if(!d||(unsigned)cmd.kind>PLZ_LOCAL_CMD_IMPORT_CANCEL)return false;
 mutexLock(&d->lock);
 bool ok=!d->stop&&d->status.state!=PLZ_DEVICE_ERROR&&d->status.state!=PLZ_DEVICE_UNAVAILABLE&&d->local_count<LOCAL_QUEUE;
 if(cmd.kind>=PLZ_LOCAL_CMD_IMPORT_LIST){
  PlzImportStage stage=d->import_stage;bool matched=cmd.catalog_generation==d->catalog_generation;
  if(cmd.kind==PLZ_LOCAL_CMD_IMPORT_CANCEL){
   ok=!d->stop&&stage!=PLZ_IMPORT_APPLYING;
   if(ok){if(import_busy(stage))d->import_cancelled=true;else import_reset(d);}
  }else if(cmd.kind==PLZ_LOCAL_CMD_IMPORT_LIST){
   ok=ok&&d->catalog_started&&d->playlist_ready&&!d->catalog_busy&&!d->playlist_pending&&(stage==PLZ_IMPORT_CLOSED||stage==PLZ_IMPORT_RESULT||stage==PLZ_IMPORT_FILES_READY);
   if(ok){import_reset(d);d->import_stage=PLZ_IMPORT_LISTING;}
  }else if(cmd.kind==PLZ_LOCAL_CMD_IMPORT_PREVIEW){
   ok=ok&&matched&&stage==PLZ_IMPORT_FILES_READY&&cmd.index<d->import_files.count;
   if(ok){strcpy(d->import_file,d->import_files.name[cmd.index]);d->import_stage=PLZ_IMPORT_PREVIEWING;}
  }else{
   ok=ok&&stage==PLZ_IMPORT_REVIEW&&d->import_candidate&&matched&&d->import_generation==d->catalog_generation&&d->playlist_writable&&!d->local_active&&!d->local_count&&!d->local_inflight;
   if(ok)d->import_stage=PLZ_IMPORT_APPLYING;
  }
  if(ok&&cmd.kind!=PLZ_LOCAL_CMD_IMPORT_CANCEL){d->import_pending=true;d->import_command=cmd.kind;}
  mutexUnlock(&d->lock);return ok;
 }
 if(cmd.kind>=PLZ_LOCAL_CMD_PLAYLIST_SOURCE){
  ok=ok&&d->import_stage==PLZ_IMPORT_CLOSED&&d->playlist_ready&&d->playlist_writable&&!d->catalog_busy&&!d->playlist_pending&&!d->local_active&&!d->local_count&&!d->local_inflight&&cmd.catalog_generation==d->catalog_generation;
  if(cmd.kind!=PLZ_LOCAL_CMD_PLAYLIST_SOURCE)ok=ok&&cmd.index<visible_count(d);
  if(cmd.kind==PLZ_LOCAL_CMD_PLAYLIST_UP||cmd.kind==PLZ_LOCAL_CMD_PLAYLIST_DOWN)ok=ok&&d->playlist.selected;
  if(ok){d->playlist_command=cmd;d->playlist_pending=true;}
 }else{
  if(cmd.kind==PLZ_LOCAL_CMD_PLAY)ok=ok&&d->import_stage!=PLZ_IMPORT_APPLYING&&!d->catalog_busy&&!d->playlist_pending&&cmd.catalog_generation==d->catalog_generation&&cmd.index<visible_count(d)&&d->row_queue[cmd.index]!=SIZE_MAX;
  if(ok)d->local_commands[d->local_count++]=cmd;
 }
 mutexUnlock(&d->lock);return ok;
}
static const PlzLocalTrack*browse_track(PlzAudioDevice*d,size_t row,PlzLocalTrack*missing){
 size_t ci=d->row_catalog[row];
 if(ci!=SIZE_MAX)return &d->catalog[ci];
 memset(missing,0,sizeof *missing);
 if(d->playlist.selected)strcpy(missing->relative,d->playlist.identity[row]);
 return missing;
}
static int browse_compare(PlzAudioDevice*d,size_t a,size_t b,PlzLocalSort sort){
 PlzLocalTrack left,right;
 const PlzLocalTrack*x=browse_track(d,a,&left),*y=browse_track(d,b,&right);
 return plz_local_track_compare(x,y,sort);
}
static void browse_sort(PlzAudioDevice*d,PlzLocalBrowse*b){
 size_t scratch[PLZ_LOCAL_TRACK_LIMIT];
 for(size_t width=1;width<b->count;width*=2){
  for(size_t start=0;start<b->count;start+=2*width){
   size_t mid=start+width<b->count?start+width:b->count,end=start+2*width<b->count?start+2*width:b->count,i=start,j=mid,k=start;
   while(i<mid&&j<end)scratch[k++]=browse_compare(d,b->index[i],b->index[j],b->sort)<=0?b->index[i++]:b->index[j++];
   while(i<mid)scratch[k++]=b->index[i++];
   while(j<end)scratch[k++]=b->index[j++];
  }
  memcpy(b->index,scratch,b->count*sizeof b->index[0]);
 }
}
static void browse_project(PlzAudioDevice*d,PlzLocalBrowse*b){
 b->query[sizeof b->query-1]=0;b->group_artist[127]=b->group_album[127]=0;
 if(b->valid&&b->generation==d->catalog_generation&&b->cached_sort==b->sort&&!strcmp(b->cached,b->query)&&b->group==b->cached_group&&!strcmp(b->cached_artist,b->group_artist)&&!strcmp(b->cached_album,b->group_album))return;
 b->count=0;b->cached_sort=b->sort;b->cached_group=b->group;strcpy(b->cached_artist,b->group_artist);strcpy(b->cached_album,b->group_album);strcpy(b->cached,b->query);b->generation=d->catalog_generation;b->valid=true;
 for(size_t row=0;row<visible_count(d);row++){
  size_t ci=d->row_catalog[row];
  if(ci!=SIZE_MAX){const PlzLocalTrack*t=&d->catalog[ci];
   if(plz_local_track_matches(t,b->query)&&plz_local_group_match(t,b->group,b->group_artist,b->group_album))b->index[b->count++]=row;
  }else if(d->playlist.selected&&b->group==PLZ_GROUP_NONE){
   PlzLocalTrack missing={0};strcpy(missing.relative,d->playlist.identity[row]);if(plz_local_track_matches(&missing,b->query))b->index[b->count++]=row;
  }
 }
 if(b->sort!=PLZ_LOCAL_SORT_QUEUE)browse_sort(d,b);
}
void plz_audio_device_local_browse(PlzAudioDevice*d,PlzLocalBrowse*b,size_t first,PlzLocalDeviceSnapshot*out){
 if(!out)return;
 memset(out,0,sizeof *out);out->current=SIZE_MAX;
 if(!d)return;
 mutexLock(&d->lock);
 out->available=d->status.state==PLZ_DEVICE_READY;out->catalog=d->catalog_status;out->generation=d->catalog_generation;out->busy=d->catalog_busy||d->playlist_pending;
 out->playlist_selected=d->playlist.selected;out->playlist_count=d->playlist.count;out->playlist_ready=d->playlist_ready;out->playlist_writable=d->playlist_writable;out->playlist_busy=d->playlist_pending;out->playlist_result=d->playlist_result;out->catalog_total=d->catalog_status.count;
 out->importing.stage=d->import_stage;out->importing.result=d->import_result;
 if(d->import_stage!=PLZ_IMPORT_CLOSED){
  out->importing.files=d->import_files;strcpy(out->importing.file,d->import_file);
  if(d->import_candidate){out->importing.count=d->import_candidate->count;size_t at=b?b->import_first:0;
   if(at<out->importing.count){out->importing.first=at;out->importing.rows=out->importing.count-at;if(out->importing.rows>PLZ_LOCAL_PAGE)out->importing.rows=PLZ_LOCAL_PAGE;
    for(size_t i=0;i<out->importing.rows;i++)strcpy(out->importing.row[i],d->import_candidate->identity[at+i]);}
  }
 }
 out->filtered=b&&(*b->query||b->group!=PLZ_GROUP_NONE);out->sorted=b&&b->sort>PLZ_LOCAL_SORT_QUEUE&&b->sort<PLZ_LOCAL_SORT_COUNT;
 bool projected=out->filtered||out->sorted;
 if(!d->catalog_busy){
  if(projected)browse_project(d,b);
  out->catalog.count=projected?b->count:visible_count(d);if(d->playlist.selected)out->playlist_missing=d->playlist.count-d->queue_count;
  if(b&&b->anchor_pending){
   if(b->anchor_generation==d->catalog_generation){
    for(size_t i=0;i<out->catalog.count;i++)if((projected?b->index[i]:i)==b->anchor_row){out->selection_hint=true;out->selection_position=i;break;}
   }
   b->anchor_pending=false;
  }
 }
 out->active=d->local_active;out->paused=d->local_paused;out->current=d->local_current;out->position=d->local_position;out->duration=d->local_duration;
 out->result=d->local_result;out->shuffle=d->local_shuffle;out->repeat=d->local_repeat;
 strcpy(out->title,d->local_title);strcpy(out->artist,d->local_artist);strcpy(out->album,d->local_album);strcpy(out->current_relative,d->local_relative);
 if(!d->catalog_busy&&first<out->catalog.count){
  out->first=first;out->count=out->catalog.count-first;if(out->count>PLZ_LOCAL_PAGE)out->count=PLZ_LOCAL_PAGE;
  for(size_t i=0;i<out->count;i++){size_t row=projected?b->index[first+i]:first+i,ci=d->row_catalog[row];out->row_index[i]=row;
   if(ci!=SIZE_MAX){out->row[i]=d->catalog[ci];out->row_member[i]=d->row_member[row];}
   else if(d->playlist.selected){PlzLocalTrack*t=&out->row[i];const char*id=d->playlist.identity[row];strcpy(t->relative,id);const char*name=strrchr(id,'/');snprintf(t->title,sizeof t->title,"%.*s",(int)sizeof t->title-1,name?name+1:id);out->row_missing[i]=out->row_member[i]=true;}
  }
 }
 mutexUnlock(&d->lock);
}
void plz_audio_device_local_snapshot(PlzAudioDevice*d,size_t first,PlzLocalDeviceSnapshot*out){plz_audio_device_local_browse(d,NULL,first,out);}
void plz_audio_device_close(PlzAudioDevice*d){if(!d)return;mutexLock(&d->lock);d->stop=true;mutexUnlock(&d->lock);if(d->catalog_started){(void)threadWaitForExit(&d->catalog_thread);(void)threadClose(&d->catalog_thread);}if(d->started){(void)threadWaitForExit(&d->thread);(void)threadClose(&d->thread);}free(d->import_candidate);free(d);}
