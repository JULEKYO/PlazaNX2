/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "raster_worker.h"
#include <stdlib.h>
#include <string.h>
#if defined(__SWITCH__) || (defined(__SWITCH2__) && !defined(PLZ_HOST_RECORDING)) || defined(PLZ_RASTER_NATIVE_TEST)
#include <switch.h>
typedef Thread WorkerThread;
typedef Mutex WorkerLock;
typedef CondVar WorkerCond;
static bool lock_init(WorkerLock*m){mutexInit(m);return true;}
static void lock_drop(WorkerLock*m){(void)m;}
static void lock(WorkerLock*m){mutexLock(m);}
static void unlock(WorkerLock*m){mutexUnlock(m);}
static bool cond_init(WorkerCond*c){condvarInit(c);return true;}
static void cond_drop(WorkerCond*c){(void)c;}
static bool cond_wait(WorkerCond*c,WorkerLock*m){
 /* Native signal helper returns no useful error status. A bounded timed
    wait also rechecks predicates if a wake is missed. Libounce explicitly
    reacquires the mutex on timeout (0xEA01). */
 Result rc=condvarWaitTimeout(c,m,UINT64_C(5000000));
 return R_SUCCEEDED(rc)||R_VALUE(rc)==0xEA01;
}
static void cond_signal(WorkerCond*c){(void)condvarWakeOne(c);}
static void wait_after_error(void){svcSleepThread(100000);}
#else
#include <pthread.h>
#include <time.h>
typedef pthread_t WorkerThread;
typedef pthread_mutex_t WorkerLock;
typedef pthread_cond_t WorkerCond;
static bool lock_init(WorkerLock*m){return pthread_mutex_init(m,NULL)==0;}
static void lock_drop(WorkerLock*m){(void)pthread_mutex_destroy(m);}
static void lock(WorkerLock*m){(void)pthread_mutex_lock(m);}
static void unlock(WorkerLock*m){(void)pthread_mutex_unlock(m);}
static bool cond_init(WorkerCond*c){return pthread_cond_init(c,NULL)==0;}
static void cond_drop(WorkerCond*c){(void)pthread_cond_destroy(c);}
static bool cond_wait(WorkerCond*c,WorkerLock*m){return pthread_cond_wait(c,m)==0;}
static void cond_signal(WorkerCond*c){(void)pthread_cond_signal(c);}
static void wait_after_error(void){struct timespec t={0,100000};(void)nanosleep(&t,NULL);}
#endif
struct PlzRasterWorker {
 WorkerThread thread;WorkerLock mutex;WorkerCond work,done;
 bool stop,pending,busy,failed;
 PlzRasterBand band;const void*ctx;int first,end;
 uint64_t submitted,completed;int core;
};
static void main_worker(void*arg){
 PlzRasterWorker*w=arg;lock(&w->mutex);
 for(;;){
  while(!w->pending&&!w->stop){
   if(!cond_wait(&w->work,&w->mutex)){
    /* No borrowed pointers pending; future submissions fall back serial. */
    w->failed=true;
    if(w->pending)break;
    cond_signal(&w->done);unlock(&w->mutex);return;
   }
  }
  if(w->stop&&!w->pending){unlock(&w->mutex);return;}
  PlzRasterBand fn=w->band;const void*ctx=w->ctx;int first=w->first,end=w->end;w->pending=false;
  unlock(&w->mutex);fn(ctx,first,end);lock(&w->mutex);
  w->band=NULL;w->ctx=NULL;w->busy=false;w->completed++;cond_signal(&w->done);
  if(w->failed){unlock(&w->mutex);return;}
 }
}
#if defined(__SWITCH__) || (defined(__SWITCH2__) && !defined(PLZ_HOST_RECORDING)) || defined(PLZ_RASTER_NATIVE_TEST)
static bool native_core(int*out){
 u64 mask=0;
 if(R_FAILED(svcGetInfo(&mask,InfoType_CoreMask,CUR_PROCESS_HANDLE,0)))return false;
 u32 current=svcGetCurrentProcessorNumber();
 /* libounce's documented threadCreate interface explicitly names IDs 0..3.
    Pick only a reported valid distinct core; no affinity change or guessing
    beyond the interface. Process restrictions can still make creation fail. */
 for(unsigned i=0;i<4;i++)if(i!=current&&(mask&(UINT64_C(1)<<i))){*out=(int)i;return true;}
 return false;
}
static bool launch_thread(PlzRasterWorker*w){
 if(!native_core(&w->core))return false;
 if(R_FAILED(threadCreate(&w->thread,main_worker,w,NULL,0x10000,0x2c,w->core)))return false;
 if(R_FAILED(threadStart(&w->thread))){(void)threadClose(&w->thread);return false;}
 return true;
}
static bool join_thread(PlzRasterWorker*w){if(R_FAILED(threadWaitForExit(&w->thread)))return false;return R_SUCCEEDED(threadClose(&w->thread));}
#else
static void*host_entry(void*ctx){main_worker(ctx);return NULL;}
static bool launch_thread(PlzRasterWorker*w){w->core=-1;return pthread_create(&w->thread,NULL,host_entry,w)==0;}
static bool join_thread(PlzRasterWorker*w){return pthread_join(w->thread,NULL)==0;}
#endif
PlzRasterWorker*plz_raster_worker_open(void){
 PlzRasterWorker*w=calloc(1,sizeof*w);if(!w)return NULL;
 if(!lock_init(&w->mutex)){free(w);return NULL;}
 if(!cond_init(&w->work)){lock_drop(&w->mutex);free(w);return NULL;}
 if(!cond_init(&w->done)){cond_drop(&w->work);lock_drop(&w->mutex);free(w);return NULL;}
 if(!launch_thread(w)){cond_drop(&w->done);cond_drop(&w->work);lock_drop(&w->mutex);free(w);return NULL;}
 return w;
}
bool plz_raster_worker_run(PlzRasterWorker*w,PlzRasterBand fn,const void*ctx,int first,int split,int end){
 if(!w||!fn||!ctx||first>=split||split>=end)return false;
 lock(&w->mutex);
 if(w->stop||w->failed||w->busy){unlock(&w->mutex);return false;}
 w->band=fn;w->ctx=ctx;w->first=split;w->end=end;w->busy=w->pending=true;w->submitted++;
 cond_signal(&w->work);unlock(&w->mutex);
 fn(ctx,first,split);
 lock(&w->mutex);
 while(w->busy){
  /* A condition wait error must NEVER permit early return while the worker
     still owns a borrowed stack context/framebuffer. Poll only on error,
     mark future calls serial, and wait for the bounded in-flight band. */
  if(!cond_wait(&w->done,&w->mutex)){w->failed=true;unlock(&w->mutex);wait_after_error();lock(&w->mutex);}
 }
 unlock(&w->mutex);return true;
}
PlzRasterWorkerStats plz_raster_worker_stats(PlzRasterWorker*w){
 if(!w)return(PlzRasterWorkerStats){.native_core=-1};
 lock(&w->mutex);PlzRasterWorkerStats s={w->submitted,w->completed,w->core,!w->failed&&!w->stop};unlock(&w->mutex);return s;
}
void plz_raster_worker_close(PlzRasterWorker*w){
 if(!w)return;
 lock(&w->mutex);w->stop=true;cond_signal(&w->work);unlock(&w->mutex);
 /* Never free live thread state on an unexpected kernel/join failure.
    The bounded stopped pool may leak until application exit, not race. */
 if(!join_thread(w))return;
 cond_drop(&w->done);cond_drop(&w->work);lock_drop(&w->mutex);free(w);
}
