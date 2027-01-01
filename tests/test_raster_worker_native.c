/* SPDX-License-Identifier: ISC
 * Pinned libounce ABI double, no device execution claimed. */
#define _POSIX_C_SOURCE 200809L
#include "raster_worker.h"
#include <switch.h>
#include <assert.h>
#include <stdatomic.h>
#include <time.h>
#include <errno.h>
#include <stdio.h>
static u64 mask=3;
static bool info_fail,create_fail,start_fail;
static atomic_bool wait_fail;
static unsigned creates,starts,joins,closes;
static int expected_core=1;
void mutexInit(Mutex*m){assert(!pthread_mutex_init(m,NULL));}
void mutexLock(Mutex*m){assert(!pthread_mutex_lock(m));}
void mutexUnlock(Mutex*m){assert(!pthread_mutex_unlock(m));}
void condvarInit(CondVar*c){assert(!pthread_cond_init(c,NULL));}
Result condvarWaitTimeout(CondVar*c,Mutex*m,u64 ns){
 if(atomic_exchange(&wait_fail,false))return 1;
 struct timespec deadline;assert(clock_gettime(CLOCK_REALTIME,&deadline)==0);
 deadline.tv_nsec+=(long)ns;if(deadline.tv_nsec>=1000000000){deadline.tv_sec++;deadline.tv_nsec-=1000000000;}
 int rc=pthread_cond_timedwait(c,m,&deadline);return rc==ETIMEDOUT?0xea01u:(Result)rc;
}
Result condvarWakeOne(CondVar*c){return (Result)pthread_cond_signal(c);}
Result svcGetInfo(u64*out,u32 type,u32 handle,u64 id){assert(type==InfoType_CoreMask&&handle==CUR_PROCESS_HANDLE&&id==0);*out=mask;return info_fail?1:0;}
u32 svcGetCurrentProcessorNumber(void){return 0;}
void svcSleepThread(int64_t ns){struct timespec t={0,ns};nanosleep(&t,NULL);}
Result threadCreate(Thread*t,void(*fn)(void*),void*a,void*stack,size_t bytes,int prio,int core){
 assert(!stack&&bytes==0x10000&&prio==0x2c&&core==expected_core);creates++;t->entry=fn;t->arg=a;return create_fail?1:0;
}
static void*entry(void*arg){Thread*t=arg;t->entry(t->arg);return NULL;}
Result threadStart(Thread*t){starts++;return start_fail?1:(Result)pthread_create(&t->id,NULL,entry,t);}
Result threadWaitForExit(Thread*t){joins++;return (Result)pthread_join(t->id,NULL);}
Result threadClose(Thread*t){(void)t;closes++;return 0;}
typedef struct {atomic_uint seen[2048];} Fixture;
static void band(const void*ctx,int first,int end){
 Fixture*f=(Fixture*)ctx;
 for(int y=first;y<end;y++)assert(atomic_fetch_add(&f->seen[y],1)==0);
}
int main(void){
 mask=1;assert(!plz_raster_worker_open()&&!creates);
 mask=UINT64_C(1)<<30;assert(!plz_raster_worker_open()&&!creates);
 mask=3;info_fail=true;assert(!plz_raster_worker_open()&&!creates);info_fail=false;
 create_fail=true;assert(!plz_raster_worker_open()&&creates==1&&!starts);create_fail=false;
 start_fail=true;assert(!plz_raster_worker_open()&&creates==2&&starts==1&&closes==1);start_fail=false;
 mask=5;expected_core=2;PlzRasterWorker*w=plz_raster_worker_open();assert(w);
 Fixture f;
 for(unsigned i=0;i<2048;i++)atomic_init(&f.seen[i],0);
 assert(plz_raster_worker_run(w,band,&f,0,1024,2048));
 for(unsigned i=0;i<2048;i++)assert(atomic_load(&f.seen[i])==1);
 PlzRasterWorkerStats s=plz_raster_worker_stats(w);assert(s.available&&s.native_core==2&&s.submitted==1&&s.completed==1);
 plz_raster_worker_close(w);assert(joins==1&&closes==2);
 /* Simulated wait failure before/at dispatch. Worker must either complete
    exactly or report no dispatch (serial fallback). No early return. */
 atomic_store(&wait_fail,true);w=plz_raster_worker_open();assert(w);
 for(unsigned i=0;i<2048;i++)atomic_store(&f.seen[i],0);
 if(!plz_raster_worker_run(w,band,&f,0,1024,2048))band(&f,0,2048);
 for(unsigned i=0;i<2048;i++)assert(atomic_load(&f.seen[i])==1);
 plz_raster_worker_close(w);assert(joins==2&&closes==3);
 puts("PASS native ABI doubles: mask/read/create/start fallback, supported alternate core, condition failure exact/serial, joined lifecycle");
}
