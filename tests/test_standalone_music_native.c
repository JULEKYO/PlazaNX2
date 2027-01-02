/* SPDX-License-Identifier: ISC
 * Host-only clocked audio-service model: actual mixer + worker, no hardware claim. */
#define _POSIX_C_SOURCE 200809L
#include <switch.h>
#include "device.h"
#include "local_player_view.h"
#include <stdlib.h>
#include <assert.h>
#include <string.h>
#include <stdio.h>
#include <time.h>
#include <stdatomic.h>
#define N 6u
#define NS_PER_BLOCK UINT64_C(21333334)
static AudioOutBuffer* queue[N];static unsigned count,submits,flushes,releases,underruns,peak;
static atomic_bool saw_theme,saw_track,saw_half,saw_silence,saw_restored;static atomic_bool nonzero;
static uint64_t deadline;static bool delayed,stopped;static const void*flushed;
static uint64_t ns(void){struct timespec t;assert(!clock_gettime(CLOCK_MONOTONIC,&t));return (uint64_t)t.tv_sec*UINT64_C(1000000000)+(uint64_t)t.tv_nsec;}
static void sleepns(uint64_t n){struct timespec t={(time_t)(n/1000000000u),(long)(n%1000000000u)};nanosleep(&t,NULL);}
static void*start(void*p){Thread*t=p;t->entry(t->arg);return NULL;}
Result threadCreate(Thread*t,void(*entry)(void*),void*arg,void*stack,size_t size,int priority,int cpu){(void)stack;(void)size;(void)priority;(void)cpu;t->entry=entry;t->arg=arg;return 0;}
Result threadStart(Thread*t){return (Result)pthread_create(&t->id,NULL,start,t);}
Result threadWaitForExit(Thread*t){return (Result)pthread_join(t->id,NULL);}
Result threadClose(Thread*t){(void)t;return 0;}
void mutexInit(Mutex*m){assert(!pthread_mutex_init(m,NULL));}
void mutexLock(Mutex*m){assert(!pthread_mutex_lock(m));}
void mutexUnlock(Mutex*m){assert(!pthread_mutex_unlock(m));}
void svcSleepThread(int64_t n){if(n>0)sleepns((uint64_t)n);}
u64 armGetSystemTick(void){return ns();}u64 armTicksToNs(u64 t){return t;}
void armDCacheFlush(void*p,size_t n){assert(p&&n==4096);flushed=p;++flushes;}
Result audoutInitialize(void){return 0;}void audoutExit(void){assert(stopped);}
u32 audoutGetSampleRate(void){return 48000;}u32 audoutGetChannelCount(void){return 2;}PcmFormat audoutGetPcmFormat(void){return PcmFormat_Int16;}
Result audoutStartAudioOut(void){return 0;}Result audoutStopAudioOut(void){stopped=true;return 0;}
Result audoutAppendAudioOutBuffer(AudioOutBuffer*b){
 assert(!stopped&&count<N&&flushed==b->buffer&&b->buffer_size==4096&&b->data_size==4096);flushed=NULL;
 for(unsigned i=0;i<count;i++)assert(queue[i]!=b);
 if(!count){if(submits&&ns()>deadline)++underruns;deadline=ns()+NS_PER_BLOCK;}
 queue[count++]=b;if(count>peak)peak=count;submits++;
 int16_t*p=b->buffer;bool zero=true;for(unsigned i=0;i<2048;i++){if(p[i]){zero=false;atomic_store(&nonzero,true);}if(p[i]==1000)atomic_store(&saw_theme,true);if(p[i]==2222)atomic_store(&saw_track,true);if(p[i]==1111)atomic_store(&saw_half,true);if(p[i]==500)atomic_store(&saw_restored,true);}if(zero)atomic_store(&saw_silence,true);
 return 0;
}
Result audoutGetReleasedAudioOutBuffer(AudioOutBuffer**b,u32*n){
 /* Simulate an 80 ms worker scheduling pause during ongoing playback. */
 if(!delayed&&releases>=2){delayed=true;sleepns(UINT64_C(80000000));}
 if(!count||ns()<deadline){*b=NULL;*n=0;return 0;}
 *b=queue[0];*n=1;memmove(queue,queue+1,(--count)*sizeof queue[0]);deadline+=NS_PER_BLOCK;++releases;return 0;
}
Result audoutFlushAudioOutBuffers(bool*f){count=0;*f=true;return 0;}

static NWindow win;
static unsigned frames,begins,ends,stage;
static bool selected_art,played_art,paused,seeked,volume_changed,stopped_track,saved_playlist;
static PlzLocalDeviceSnapshot last;static unsigned volume;
void __real_plz_local_view_paint_art(const PlzLocalView*,const PlzLocalDeviceSnapshot*,unsigned,const PlzPaint*,PlzStyle,const PlzCustomColors*,const PlzAlbumThumb*,PlzAlbumState);
void __wrap_plz_local_view_paint_art(const PlzLocalView*v,const PlzLocalDeviceSnapshot*s,unsigned vol,const PlzPaint*p,PlzStyle sty,const PlzCustomColors*c,const PlzAlbumThumb*a,PlzAlbumState state){
 assert(v->standalone);last=*s;volume=vol;
 if(s->active&&s->paused)paused=true;
 if(s->active&&s->position>=480000)seeked=true;
 if(vol==95)volume_changed=true;
 if(stage>=8&&!s->active)stopped_track=true;
 if(s->playlist_count==1&&!s->busy)saved_playlist=true;
 __real_plz_local_view_paint_art(v,s,vol,p,sty,c,a,state);
}
NWindow*nwindowGetDefault(void){return &win;}
Result framebufferCreate(Framebuffer*f,NWindow*w,u32 width,u32 height,u32 format,u32 n){assert(w==&win&&format==PIXEL_FORMAT_RGBA_8888&&n==2);f->width=width;f->height=height;f->stride=width*4+32;f->ready=true;return 0;}
Result framebufferMakeLinear(Framebuffer*f){f->pixels=malloc((size_t)f->stride*f->height);assert(f->pixels);f->linear=true;return 0;}
void*framebufferBegin(Framebuffer*f,u32*s){assert(f->ready&&f->linear&&!f->in_frame);f->in_frame=true;memset(f->pixels,0x5a,(size_t)f->stride*f->height);*s=f->stride;begins++;return f->pixels;}
void framebufferEnd(Framebuffer*f){
 assert(f->in_frame);f->in_frame=false;ends++;
 unsigned char*q=(unsigned char*)f->pixels+(size_t)(198*f->height/720)*f->stride+(size_t)(723*f->width/1280)*4;
 bool magenta=q[0]>230&&q[1]<40&&q[2]>230;
 if(magenta&&!last.active)selected_art=true;
 if(magenta&&last.active)played_art=true;
}
void framebufferClose(Framebuffer*f){assert(begins==ends&&begins>10&&selected_art&&played_art&&paused&&seeked&&volume_changed&&stopped_track&&saved_playlist&&atomic_load(&nonzero)&&stopped);free(f->pixels);printf("STANDALONE %u paired real raster frames; selected+playing cover pixels, PCM, pause, seek, volume, stop, playlist and exit observed\n",ends);}
void padConfigureInput(unsigned n,unsigned styles){assert(n==1&&styles==HidNpadStyleSet_NpadStandard);}
void padInitializeDefault(PadState*p){p->frame=0;}
void padUpdate(PadState*p){p->frame++;}
u64 padGetButtonsDown(PadState*p){(void)p;
 switch(stage){
 case 0:if(last.available&&!last.busy&&last.catalog.count==1&&selected_art){stage++;return HidNpadButton_A;}break;
 case 1:if(last.active&&played_art&&atomic_load(&nonzero)){stage++;return HidNpadButton_Right;}break;
 case 2:stage++;return HidNpadButton_A; /* pause */
 case 3:if(last.paused){stage++;return HidNpadButton_A;}break; /* resume */
 case 4:if(last.active&&!last.paused){stage++;return HidNpadButton_Right;}break;
 case 5:stage++;return HidNpadButton_Down; /* index4 seek forward */
 case 6:stage++;return HidNpadButton_A;
 case 7:if(seeked){stage++;return HidNpadButton_Down;}break; /* index7 stop */
 case 8:stage++;return HidNpadButton_A;
 case 9:if(!last.active){stage++;return HidNpadButton_Right;}break; /* index8 volume - */
 case 10:stage++;return HidNpadButton_A;
 case 11:if(volume==95){stage++;return HidNpadButton_Left;}break;
 case 12:stage++;return HidNpadButton_Left; /* index6 */
 case 13:stage++;return HidNpadButton_Down; /* index9 */
 case 14:stage++;return HidNpadButton_Down; /* index12 playlist add */
 case 15:stage++;return HidNpadButton_A;
 case 16:if(saved_playlist){stage++;return HidNpadButton_Plus;}break;
 default:break;
 }
 return 0;
}
bool appletMainLoop(void){sleepns(12000000);assert(++frames<300);return true;}
