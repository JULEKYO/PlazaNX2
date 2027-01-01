/* SPDX-License-Identifier: ISC
 * Host-only clocked audio-service model: actual mixer + worker, no hardware claim. */
#define _POSIX_C_SOURCE 200809L
#include <switch.h>
#include "device.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
#include <time.h>
#include <stdatomic.h>
#define N 6u
#define NS_PER_BLOCK UINT64_C(21333334)
static AudioOutBuffer* queue[N];static unsigned count,submits,flushes,releases,underruns,peak;
static atomic_bool saw_theme,saw_track,saw_half,saw_silence,saw_restored;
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
 int16_t*p=b->buffer;bool zero=true;for(unsigned i=0;i<2048;i++){if(p[i])zero=false;if(p[i]==1000)atomic_store(&saw_theme,true);if(p[i]==2222)atomic_store(&saw_track,true);if(p[i]==1111)atomic_store(&saw_half,true);if(p[i]==500)atomic_store(&saw_restored,true);}if(zero)atomic_store(&saw_silence,true);
 return 0;
}
Result audoutGetReleasedAudioOutBuffer(AudioOutBuffer**b,u32*n){
 /* Simulate an 80 ms worker scheduling pause during ongoing playback. */
 if(!delayed&&releases>=2){delayed=true;sleepns(UINT64_C(80000000));}
 if(!count||ns()<deadline){*b=NULL;*n=0;return 0;}
 *b=queue[0];*n=1;memmove(queue,queue+1,(--count)*sizeof queue[0]);deadline+=NS_PER_BLOCK;++releases;return 0;
}
Result audoutFlushAudioOutBuffers(bool*f){count=0;*f=true;return 0;}

static PlzLocalDeviceSnapshot snap(PlzAudioDevice*d){PlzLocalDeviceSnapshot s;plz_audio_device_local_snapshot(d,0,&s);return s;}
static bool wait_for(PlzAudioDevice*d,int condition){
 uint64_t until=ns()+UINT64_C(3000000000);
 do{
  PlzLocalDeviceSnapshot s=snap(d);
  bool ok=condition==0?s.available:condition==1?!s.busy&&s.catalog.state==PLZ_CATALOG_DONE:condition==2?s.active&&s.current==0:condition==3?s.paused:condition==4?s.active&&!s.paused:condition==5?s.position>=480000:condition==6?s.repeat==PLZ_LOCAL_REPEAT_ALL:condition==7?s.shuffle:condition==8?!s.active:condition==9?s.active&&s.current==1:false;
  if(ok)return true;
  sleepns(10000000);
 }while(ns()<until);
 return false;
}
static void command(PlzAudioDevice*d,PlzLocalCommandKind c){assert(plz_audio_device_local_command(d,(PlzLocalCommand){.kind=c}));}
int main(void){
 PlzAudioDevice*d=plz_audio_device_open((PlzStyle)0,(PlzAudioPreferences){100,100,true,false});assert(d);
 assert(wait_for(d,0));sleepns(350000000);assert(plz_audio_device_local_refresh(d));assert(wait_for(d,1));
 PlzLocalDeviceSnapshot s=snap(d);assert(s.catalog.count==2&&s.count==2&&s.catalog.rejected>=2);
 assert(!strcmp(s.row[0].title,"A track")&&!strcmp(s.row[1].title,"B track"));
 assert(!plz_audio_device_local_command(d,(PlzLocalCommand){.kind=PLZ_LOCAL_CMD_PLAY,.index=0,.catalog_generation=s.generation+1}));
 assert(plz_audio_device_local_command(d,(PlzLocalCommand){.kind=PLZ_LOCAL_CMD_PLAY,.index=0,.catalog_generation=s.generation}));
 assert(wait_for(d,2));assert(!plz_audio_device_local_refresh(d));sleepns(200000000);
 command(d,PLZ_LOCAL_CMD_PAUSE);assert(wait_for(d,3));uint64_t position=snap(d).position;sleepns(200000000);assert(snap(d).position==position);
 command(d,PLZ_LOCAL_CMD_PAUSE);assert(wait_for(d,4));
 plz_audio_device_gains(d,(PlzStyle)1,(PlzAudioPreferences){50,100,true,false});
 sleepns(200000000);assert(snap(d).active); /* theme change may not interrupt local track */
 command(d,PLZ_LOCAL_CMD_SEEK_FORWARD);assert(wait_for(d,5));command(d,PLZ_LOCAL_CMD_REPEAT);assert(wait_for(d,6));
 command(d,PLZ_LOCAL_CMD_NEXT);assert(wait_for(d,9));command(d,PLZ_LOCAL_CMD_SHUFFLE);assert(wait_for(d,7));
 command(d,PLZ_LOCAL_CMD_STOP);assert(wait_for(d,8));sleepns(400000000);assert(plz_audio_device_status(d).music_active);
 assert(plz_audio_device_local_refresh(d));assert(wait_for(d,1));assert(snap(d).generation!=s.generation);
 assert(!plz_audio_device_local_command(d,(PlzLocalCommand){.kind=PLZ_LOCAL_CMD_PLAY,.index=0,.catalog_generation=s.generation}));
 plz_audio_device_close(d);
 printf("samples theme=%d local=%d half=%d silence=%d\n",atomic_load(&saw_theme),atomic_load(&saw_track),atomic_load(&saw_half),atomic_load(&saw_silence));fflush(stdout);assert(atomic_load(&saw_theme)&&atomic_load(&saw_track)&&atomic_load(&saw_half)&&atomic_load(&saw_silence)&&atomic_load(&saw_restored));
 assert(peak==N&&submits==flushes&&!underruns&&stopped);
 printf("PASS device worker catalog, stale generation, actual PCM, pause/seek/next/repeat/shuffle/gains, theme preservation, stop/restore, %u underruns\n",underruns);
}
