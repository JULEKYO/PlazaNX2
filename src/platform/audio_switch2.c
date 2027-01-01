/* SPDX-License-Identifier: ISC
 * Dedicated mixer/audio IPC thread; user files only, no protected music bundled. */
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
typedef struct {PlzStyle style;PlzAudioEvent event;} SoundCommand;
struct PlzAudioDevice {
 Thread thread;Mutex lock;bool stop,started,music_pending,gains_pending;
 PlzStyle style;PlzAudioPreferences pref;
 SoundCommand events[EVENT_QUEUE];unsigned count;
 bool sfx_checked[PLZ_STYLE_COUNT][PLZ_AUDIO_EVENT_COUNT];
 char sfx_paths[PLZ_STYLE_COUNT][PLZ_AUDIO_EVENT_COUNT][180];
 PlzAudioDeviceStatus status;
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
 d->sfx_checked[cmd.style][cmd.event]=true;
}
static bool commands(PlzAudioDevice*d,PlazaAudioMixer*m,PlzMusicResult*selection){
 SoundCommand e[EVENT_QUEUE];unsigned n;bool replace,gains,stop;PlzAudioPreferences p;PlzStyle style;
 mutexLock(&d->lock);stop=d->stop;replace=d->music_pending;d->music_pending=false;gains=d->gains_pending;d->gains_pending=false;p=d->pref;style=d->style;n=d->count?1:0;memcpy(e,d->events,n*sizeof e[0]);d->count-=n;memmove(d->events,d->events+n,d->count*sizeof e[0]);mutexUnlock(&d->lock);
 if(stop)return false;
 if(replace){*selection=music(m,style,p);memset(d->sfx_checked,0,sizeof d->sfx_checked);memset(d->sfx_paths,0,sizeof d->sfx_paths);plazaAudioClearSfxCache(m);}
 else if(gains)(void)plazaAudioSetGains(m,p.music,p.sfx);
 if(p.sfx)for(unsigned i=0;i<n;i++)sound(d,m,e[i]);
 return true;
}
static bool submit(PlazaAudioMixer*m,AudioOutBuffer*b,Result*rc){
 if(plazaAudioRender(m,b->buffer,AUDIO_BYTES/4)!=PLAZA_AUDIO_OK)return false;
 armDCacheFlush(b->buffer,AUDIO_BYTES);
 *rc=audoutAppendAudioOutBuffer(b);return R_SUCCEEDED(*rc);
}
static uint64_t now_ns(void){return armTicksToNs(armGetSystemTick());}
static void worker(void*context){
 PlzAudioDevice*d=context;AudioOutBuffer b[BUFFERS]={0};bool owned[BUFFERS]={0},opened=false,running=false;
 PlzMusicResult selection={.state=PLZ_MUSIC_NOT_CHECKED};PlzAudioFailure failure=PLZ_AUDIO_FAIL_NONE;Result rc=0;
 PlazaAudioMixer*m=plazaAudioCreate();if(!m){failure=PLZ_AUDIO_FAIL_ALLOC;goto out;}
 /* Inspect configured files even if audio service fails: diagnose both. */
 if(!commands(d,m,&selection))goto out;
 if(R_FAILED(rc=audoutInitialize())){failure=PLZ_AUDIO_FAIL_INIT;goto out;}
 opened=true;
 if(audoutGetSampleRate()!=PLAZA_AUDIO_RATE||audoutGetChannelCount()!=2||audoutGetPcmFormat()!=PcmFormat_Int16){failure=PLZ_AUDIO_FAIL_FORMAT;goto out;}
 for(unsigned i=0;i<BUFFERS;i++){b[i].buffer=memalign(0x1000,AUDIO_BYTES);if(!b[i].buffer){failure=PLZ_AUDIO_FAIL_ALLOC;goto out;}b[i].buffer_size=AUDIO_BYTES;b[i].data_size=AUDIO_BYTES;}
 if(R_FAILED(rc=audoutStartAudioOut())){failure=PLZ_AUDIO_FAIL_START;goto out;}
 running=true;
 for(unsigned i=0;i<BUFFERS;i++){
  if(!submit(m,&b[i],&rc)){failure=PLZ_AUDIO_FAIL_QUEUE;goto out;}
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
   if(!submit(m,&b[i],&rc)){failure=PLZ_AUDIO_FAIL_QUEUE;goto out;}
   owned[i]=true;
  }
  if(any_release){last_release=now_ns();released_once=true;}
  /* Keep the native queue full before filesystem/control work. One effect per
     cycle bounds command latency and avoids bursts of SD open/stat work. */
  if(!commands(d,m,&selection))break;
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
 plazaAudioDestroy(m);set_state(d,failure==PLZ_AUDIO_FAIL_NONE?PLZ_DEVICE_UNAVAILABLE:PLZ_DEVICE_ERROR,false,0,selection,failure,rc);
}
PlzAudioDevice*plz_audio_device_open(PlzStyle style,PlzAudioPreferences p){
 if((unsigned)style>=PLZ_STYLE_COUNT||p.music>100||p.sfx>100)return NULL;
 PlzAudioDevice*d=calloc(1,sizeof*d);if(!d)return NULL;
 mutexInit(&d->lock);d->style=style;d->pref=p;d->music_pending=true;d->status.state=PLZ_DEVICE_STARTING;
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
void plz_audio_device_close(PlzAudioDevice*d){if(!d)return;mutexLock(&d->lock);d->stop=true;mutexUnlock(&d->lock);if(d->started){(void)threadWaitForExit(&d->thread);(void)threadClose(&d->thread);}free(d);}
