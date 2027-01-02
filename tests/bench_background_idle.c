/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include <switch.h>
#include "background_worker.h"
#include <assert.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
static atomic_uint wakes;
static void sleep_ns(uint64_t n){struct timespec t={(time_t)(n/1000000000u),(long)(n%1000000000u)};nanosleep(&t,NULL);}
static void *start(void*p){Thread*t=p;t->entry(t->arg);return NULL;}
Result threadCreate(Thread*t,void(*entry)(void*),void*arg,void*stack,size_t size,int priority,int cpu){(void)stack;(void)size;(void)priority;(void)cpu;t->entry=entry;t->arg=arg;return 0;}
Result threadStart(Thread*t){return (Result)pthread_create(&t->id,NULL,start,t);}
Result threadWaitForExit(Thread*t){return (Result)pthread_join(t->id,NULL);}
Result threadClose(Thread*t){(void)t;return 0;}
void mutexInit(Mutex*m){assert(!pthread_mutex_init(m,NULL));}
void mutexLock(Mutex*m){assert(!pthread_mutex_lock(m));}
void mutexUnlock(Mutex*m){assert(!pthread_mutex_unlock(m));}
void svcSleepThread(int64_t n){atomic_fetch_add(&wakes,1);if(n>0)sleep_ns((uint64_t)n);}
void plz_background_free(PlzBackground*b){free(b->rgba);*b=(PlzBackground){0};}
bool plz_background_load(PlzBackground*b,const char*path,unsigned width,unsigned height){
 if(strstr(path,".png")==NULL)return false;
 size_t n=(size_t)width*height*4;uint8_t*p=malloc(n);assert(p);memset(p,strstr(path,"Wii")?1:2,n);*b=(PlzBackground){p,width,height};return true;
}
bool plz_background_load_inbox(PlzBackground*b,const char*root,unsigned slot,unsigned w,unsigned h){(void)b;(void)root;(void)slot;(void)w;(void)h;return false;}
static uint64_t now(void){struct timespec t;assert(!clock_gettime(CLOCK_MONOTONIC,&t));return (uint64_t)t.tv_sec*UINT64_C(1000000000)+(uint64_t)t.tv_nsec;}
int main(void){
 PlzBackgroundWorker*w=plz_background_worker_open("/fixture",NULL);assert(w);sleep_ns(100000000);
 atomic_store(&wakes,0);sleep_ns(500000000);unsigned idle=atomic_load(&wakes);uint64_t sum=0,worst=0;
 for(unsigned i=0;i<50;i++){
  uint64_t a=now();assert(plz_background_worker_request(w,i%2?PLZ_WII:PLZ_DS,false,NULL,320,180,true));
  for(unsigned j=0;;j++){PlzBackgroundWorkerStatus s=plz_background_worker_status(w);if(s.state==PLZ_BG_WORKER_READY)break;assert(j<10000);sleep_ns(100000);}
  uint64_t ns=now()-a;sum+=ns;if(ns>worst)worst=ns;
  PlzBackground b=plz_background_worker_get(w);assert(b.rgba&&b.w==320&&b.h==180&&b.rgba[0]==(i%2?1:2));sleep_ns(1000000);
 }
 printf("500 ms idle periodic wake count: %u; 50 actual worker request-to-ready mean %.3f ms max %.3f ms\n",idle,(double)sum/50e6,(double)worst/1e6);
#ifdef PLZ_EXPECT_SIGNAL
 assert(idle==0);
#endif
 plz_background_worker_close(w);
}
