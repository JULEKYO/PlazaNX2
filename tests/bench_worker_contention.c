/* SPDX-License-Identifier: ISC
 * Linux host experiment of actual production background worker + CPU raster.
 * Harness pins ONLY its own test threads inside already allowed host CPUs;
 * production uses ordinary app thread creation, not Linux affinity calls.
 * No hardware Switch 2 FPS inference. Run with local generated fixture root. */
#define _GNU_SOURCE
#include <switch.h>
#include "background_worker.h"
#include "raster.h"
#include <assert.h>
#include <pthread.h>
#include <sched.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#define FRAMES 30
#define DECODES 8
#define W 1920
#define H 1080
static uint64_t expected_wallpaper;static int worker_cpu;static unsigned char wall[640*360*4];static uint64_t times[FRAMES];
static void sleep_ns(uint64_t n){struct timespec t={(time_t)(n/1000000000u),(long)(n%1000000000u)};nanosleep(&t,NULL);}
static uint64_t now(void){struct timespec t;assert(!clock_gettime(CLOCK_MONOTONIC,&t));return (uint64_t)t.tv_sec*1000000000u+t.tv_nsec;}
static void pin(int core){cpu_set_t cp;CPU_ZERO(&cp);CPU_SET(core,&cp);assert(!pthread_setaffinity_np(pthread_self(),sizeof cp,&cp));assert(sched_getcpu()==core);}
static void*start(void*p){Thread*t=p;pin(worker_cpu);t->entry(t->arg);return NULL;}
Result threadCreate(Thread*t,void(*entry)(void*),void*arg,void*stack,size_t size,int priority,int cpu){(void)stack;(void)size;(void)priority;(void)cpu;t->entry=entry;t->arg=arg;return 0;}
Result threadStart(Thread*t){return (Result)pthread_create(&t->id,NULL,start,t);}
Result threadWaitForExit(Thread*t){return (Result)pthread_join(t->id,NULL);}
Result threadClose(Thread*t){(void)t;return 0;}
void mutexInit(Mutex*m){assert(!pthread_mutex_init(m,NULL));}
void mutexLock(Mutex*m){assert(!pthread_mutex_lock(m));}
void mutexUnlock(Mutex*m){assert(!pthread_mutex_unlock(m));}
void svcSleepThread(int64_t n){if(n>0)sleep_ns((uint64_t)n);}
static int cmp(const void*a,const void*b){uint64_t x=*(const uint64_t*)a,y=*(const uint64_t*)b;return (x>y)-(x<y);}
static uint64_t hash(const uint8_t*p,size_t n){uint64_t h=UINT64_C(1469598103934665603);for(size_t i=0;i<n;i++)h=(h^p[i])*UINT64_C(1099511628211);return h;}
static void render(PlzRaster*r,PlzPaint*p){plz_raster_clear(r,0x263344);p->image(p->ctx,(PlzRect){0,0,1280,720},0,wall,640,360);for(unsigned i=0;i<12;i++){int x=52+(int)(i%6)*195,y=125+(int)(i/6)*230;p->rect(p->ctx,(PlzRect){x,y,168,168},9,0xffffff);p->image(p->ctx,(PlzRect){x+8,y+8,152,152},3,wall,640,360);p->text(p->ctx,(PlzRect){x,y+175,168,32},20,0xffffff,PLZ_TEXT_CENTER,"Application name");}}
static void request(PlzBackgroundWorker*b){assert(plz_background_worker_request(b,PLZ_SWITCH_2,false,NULL,W,H,true));}
static uint64_t run(const char*root,int core,int worker,uint64_t expected){worker_cpu=worker;pin(core);PlzBackgroundWorker*b=plz_background_worker_open(root,NULL);assert(b);unsigned char*p=malloc((size_t)W*H*4);assert(p);PlzRaster raster;assert(plz_raster_init(&raster,p,W*4,W,H));PlzPaint painter=plz_raster_paint(&raster);render(&raster,&painter);uint64_t begin=now();unsigned submitted=1;request(b);
 for(unsigned i=0;i<FRAMES;i++){uint64_t t=now();render(&raster,&painter);times[i]=now()-t;PlzBackgroundWorkerStatus s=plz_background_worker_status(b);assert(s.state!=PLZ_BG_WORKER_INVALID&&s.state!=PLZ_BG_WORKER_MISSING);if(s.decodes==submitted&&submitted<DECODES){assert(plz_background_worker_get(b).rgba);request(b);submitted++;}}
 while(plz_background_worker_status(b).decodes<DECODES){PlzBackgroundWorkerStatus s=plz_background_worker_status(b);assert(s.state!=PLZ_BG_WORKER_INVALID&&s.state!=PLZ_BG_WORKER_MISSING);if(s.decodes==submitted&&submitted<DECODES){assert(plz_background_worker_get(b).rgba);request(b);submitted++;}else sleep_ns(100000);}
 uint64_t elapsed=now()-begin;assert(submitted==DECODES);PlzBackground wallpaper=plz_background_worker_get(b);assert(wallpaper.w==W&&wallpaper.h==H&&wallpaper.rgba);
 uint64_t h=hash(p,(size_t)W*H*4),bg=hash(wallpaper.rgba,(size_t)W*H*4);if(expected)assert(h==expected);if(expected_wallpaper)assert(bg==expected_wallpaper);else expected_wallpaper=bg;qsort(times,FRAMES,sizeof times[0],cmp);
 printf("%s main=%d worker=%d frames=%d decodes=%d total_ms=%.2f p50_ms=%.2f p95_ms=%.2f render_hash=%016llx wallpaper_hash=%016llx\n",core==worker?"same":"split",core,worker,FRAMES,DECODES,elapsed/1e6,times[FRAMES/2]/1e6,times[(FRAMES*95+99)/100-1]/1e6,(unsigned long long)h,(unsigned long long)bg);
 plz_background_worker_close(b);free(p);return h;}
int main(int argc,char**argv){assert(argc==2);cpu_set_t allowed;assert(!sched_getaffinity(0,sizeof allowed,&allowed));int a=-1,b=-1;for(int i=0;i<CPU_SETSIZE;i++)if(CPU_ISSET(i,&allowed)){if(a<0)a=i;else{b=i;break;}}if(b<0){puts("SKIP needs two permitted host CPUs");return 0;}for(size_t i=0;i<sizeof wall;i++)wall[i]=i%4==3?255:(uint8_t)(i*13+i/411);uint64_t expected=0;for(unsigned i=0;i<3;i++){expected=run(argv[1],a,i%2?b:a,expected);expected=run(argv[1],a,i%2?a:b,expected);}assert(!pthread_setaffinity_np(pthread_self(),sizeof allowed,&allowed));}
