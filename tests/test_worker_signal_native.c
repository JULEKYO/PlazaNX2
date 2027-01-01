/* SPDX-License-Identifier: ISC
 * Actual native branch of worker_signal.h exercised with ABI host doubles. */
#define _POSIX_C_SOURCE 200809L
#include "worker_signal.h"
#include <assert.h>
#include <stdatomic.h>
#include <stdio.h>
#include <time.h>
#include <errno.h>
static atomic_uint waits,signals,backoffs;static atomic_bool fail_once,timeout_once;
void mutexInit(Mutex*m){assert(!pthread_mutex_init(m,NULL));}
void mutexLock(Mutex*m){assert(!pthread_mutex_lock(m));}
void mutexUnlock(Mutex*m){assert(!pthread_mutex_unlock(m));}
void condvarInit(CondVar*c){assert(!pthread_cond_init(c,NULL));}
Result condvarWaitTimeout(CondVar*c,Mutex*m,u64 ns){
 assert(ns==UINT64_C(1000000000));atomic_fetch_add(&waits,1);
 if(atomic_exchange(&fail_once,false))return 1;
 if(atomic_exchange(&timeout_once,false))return 0xea01u;
 struct timespec deadline;assert(!clock_gettime(CLOCK_REALTIME,&deadline));deadline.tv_sec++;
 int r=pthread_cond_timedwait(c,m,&deadline);return r==ETIMEDOUT?0xea01u:(Result)r;
}
Result condvarWakeOne(CondVar*c){atomic_fetch_add(&signals,1);return (Result)pthread_cond_signal(c);}
void svcSleepThread(int64_t ns){assert(ns==10000000);atomic_fetch_add(&backoffs,1);struct timespec t={0,ns};nanosleep(&t,NULL);}
static Mutex lock;static PlzWorkerSignal signal;static bool pending,stop;static unsigned complete;
static void*worker(void*unused){(void)unused;mutexLock(&lock);for(;;){while(!pending&&!stop)plz_worker_signal_wait(&signal,&lock);if(stop)break;pending=false;++complete;plz_worker_signal_notify(&signal);}mutexUnlock(&lock);return NULL;}
int main(void){
 mutexInit(&lock);assert(plz_worker_signal_init(&signal));atomic_store(&fail_once,true);atomic_store(&timeout_once,true);
 pthread_t t;assert(!pthread_create(&t,NULL,worker,NULL));struct timespec delay={0,30000000};nanosleep(&delay,NULL);
 assert(atomic_load(&backoffs)==1&&atomic_load(&waits)>=3);
 for(unsigned i=0;i<100;i++){mutexLock(&lock);pending=true;plz_worker_signal_notify(&signal);while(pending)plz_worker_signal_wait(&signal,&lock);assert(complete==i+1);mutexUnlock(&lock);}
 mutexLock(&lock);stop=true;plz_worker_signal_notify(&signal);mutexUnlock(&lock);assert(!pthread_join(t,NULL));plz_worker_signal_drop(&signal);assert(complete==100&&atomic_load(&signals)==201);puts("PASS native ABI signal wait/timeout/error-backoff, 100 exact jobs, joined stop and wake");
}
