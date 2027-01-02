/* SPDX-License-Identifier: ISC
 * Host-only clocked audio-service model: actual mixer + worker, no hardware claim. */
#define _POSIX_C_SOURCE 200809L
#include <switch.h>
#include "device.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#define N 6u
#define NS_PER_BLOCK UINT64_C(21333334)
static AudioOutBuffer* queue[N];static unsigned count,submits,flushes,releases,underruns,peak;
static uint64_t deadline;static bool delayed,stopped;static const void*flushed;
static int expected_sfx,other_sfx;static bool seen_sfx,seen_other;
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
 int16_t*p=b->buffer;if(expected_sfx){for(unsigned i=0;i<2048;i++){if(p[i]==expected_sfx)seen_sfx=true;if(p[i]==other_sfx)seen_other=true;}}if(submits>6){bool nonzero=false;for(unsigned i=0;i<2048;i++)if(p[i])nonzero=true;assert(nonzero);}
 return 0;
}
Result audoutGetReleasedAudioOutBuffer(AudioOutBuffer**b,u32*n){
 /* Simulate an 80 ms worker scheduling pause during ongoing playback. */
 if(!delayed&&releases>=2){delayed=true;sleepns(UINT64_C(80000000));}
 if(!count||ns()<deadline){*b=NULL;*n=0;return 0;}
 *b=queue[0];*n=1;memmove(queue,queue+1,(--count)*sizeof queue[0]);deadline+=NS_PER_BLOCK;++releases;return 0;
}
Result audoutFlushAudioOutBuffers(bool*f){count=0;*f=true;return 0;}
int main(void){
 const char*e=getenv("PLZ_EXPECT_SFX");if(e){expected_sfx=atoi(e);other_sfx=expected_sfx==1500?1800:1500;}
 PlzAudioDevice*d=plz_audio_device_open((PlzStyle)0,(PlzAudioPreferences){100,100,true,false});assert(d);
 if(expected_sfx){sleepns(UINT64_C(400000000));plz_audio_device_event(d,(PlzStyle)0,PLZ_AUDIO_SELECT);sleepns(UINT64_C(400000000));plz_audio_device_close(d);assert(seen_sfx&&!seen_other&&stopped);printf("PASS actual SFX PCM priority %d; other source absent\n",expected_sfx);return 0;}
 for(unsigned i=0;i<120;i++){plz_audio_device_event(d,(PlzStyle)0,PLZ_AUDIO_SELECT);sleepns(UINT64_C(4000000));}
 PlzAudioDeviceStatus status=plz_audio_device_status(d);assert(status.state==PLZ_DEVICE_READY&&status.music_active&&!status.stream_errors);
 plz_audio_device_close(d);
 assert(delayed&&peak==N&&releases>=12&&submits==flushes&&!underruns&&stopped);
 printf("PASS 80 ms delayed releases under event burst: %u submissions, %u releases, %u underruns, matching cache flushes\n",submits,releases,underruns);
}
