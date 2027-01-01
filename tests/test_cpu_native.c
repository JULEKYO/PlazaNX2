#define _POSIX_C_SOURCE 200809L
#include "cpu_metrics_switch2.h"
#include <switch.h>
#include <assert.h>
#include <stdatomic.h>
#include <time.h>
#include <stdio.h>
static _Thread_local int core=-1;static _Thread_local uint64_t wall,idle;static atomic_uint created,joined;
void mutexInit(Mutex*m){assert(!pthread_mutex_init(m,NULL));}
void mutexLock(Mutex*m){assert(!pthread_mutex_lock(m));}
void mutexUnlock(Mutex*m){assert(!pthread_mutex_unlock(m));}
Result svcGetInfo(u64*out,u32 type,u32 handle,u64 sub){if(type==InfoType_CoreMask){assert(handle==CUR_PROCESS_HANDLE&&sub==0);*out=7;return 0;}assert(type==InfoType_IdleTickCount&&handle==INVALID_HANDLE&&sub==TickCountInfo_Total&&core>=0&&core<3);if(core==2)return 1;idle+=core==0?60:25;*out=idle;return 0;}
u32 svcGetCurrentProcessorNumber(void){return (u32)core;}
u64 svcGetSystemTick(void){wall+=100;return wall;}
void svcSleepThread(int64_t ns){(void)ns;struct timespec t={0,1000000};nanosleep(&t,NULL);}
Result threadCreate(Thread*t,void(*fn)(void*),void*arg,void*stack,size_t bytes,int prio,int id){assert(!stack&&bytes>=0x5000&&prio==0x38&&id>=0&&id<3);t->fn=fn;t->arg=arg;t->core=id;created++;return 0;}
static void*start(void*a){Thread*t=a;core=t->core;t->fn(t->arg);return NULL;}
Result threadStart(Thread*t){return pthread_create(&t->id,NULL,start,t)?1:0;}
Result threadWaitForExit(Thread*t){if(pthread_join(t->id,NULL))return 1;joined++;return 0;}
Result threadClose(Thread*t){(void)t;return 0;}
int main(void){PlzCpuMeter*m=plz_cpu_meter_open();assert(m&&created==3);PlzCpuMetrics r=plz_cpu_meter_read(m);assert(!r.valid[0]);plz_cpu_meter_enable(m,true);
 for(unsigned i=0;i<1000;i++){r=plz_cpu_meter_read(m);if(r.valid[0]&&r.valid[1])break;svcSleepThread(0);}
 assert(r.valid[0]&&r.percent_tenths[0]==400&&r.valid[1]&&r.percent_tenths[1]==750&&!r.valid[2]&&!r.valid[3]);plz_cpu_meter_enable(m,false);r=plz_cpu_meter_read(m);assert(!r.valid[0]&&!r.valid[1]);plz_cpu_meter_close(m);assert(joined==created);puts("Native CPU sampler doubles: distinct allowed cores, idle counters, denied core, disabled/reset and joined threads PASS");}
