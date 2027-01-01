/* SPDX-License-Identifier: ISC
 * Event-driven queue wakeups for native workers; predicates stay under the
 * caller's existing mutex. Rare bounded timeout is a lost-signal backstop. */
#ifndef PLZ_WORKER_SIGNAL_H
#define PLZ_WORKER_SIGNAL_H
#include <switch.h>
#if (defined(__SWITCH__) || defined(__SWITCH2__)) && !defined(PLZ_HOST_RECORDING)
typedef CondVar PlzWorkerSignal;
static inline bool plz_worker_signal_init(PlzWorkerSignal*s){condvarInit(s);return true;}
static inline void plz_worker_signal_drop(PlzWorkerSignal*s){(void)s;}
static inline void plz_worker_signal_notify(PlzWorkerSignal*s){(void)condvarWakeOne(s);}
static inline void plz_worker_signal_wait(PlzWorkerSignal*s,Mutex*m){
 Result r=condvarWaitTimeout(s,m,UINT64_C(1000000000));
 /* Verified libounce reacquires the mutex on timeout. A rare native error
  * backs off instead of turning a denied wait into a busy loop. */
 if(R_FAILED(r)&&R_VALUE(r)!=0xEA01){mutexUnlock(m);svcSleepThread(10000000);mutexLock(m);}
}
#else
#include <pthread.h>
#include <time.h>
#include <errno.h>
typedef pthread_cond_t PlzWorkerSignal;
static inline bool plz_worker_signal_init(PlzWorkerSignal*s){return !pthread_cond_init(s,NULL);}
static inline void plz_worker_signal_drop(PlzWorkerSignal*s){(void)pthread_cond_destroy(s);}
static inline void plz_worker_signal_notify(PlzWorkerSignal*s){(void)pthread_cond_signal(s);}
static inline void plz_worker_signal_wait(PlzWorkerSignal*s,Mutex*m){
 struct timespec until;int r=clock_gettime(CLOCK_REALTIME,&until);
 if(!r){++until.tv_sec;r=pthread_cond_timedwait(s,m,&until);}
 if(r&&r!=ETIMEDOUT){mutexUnlock(m);svcSleepThread(10000000);mutexLock(m);}
}
#endif
#endif
