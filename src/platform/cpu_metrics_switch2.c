/* SPDX-License-Identifier: ISC
 * Optional per-core read-only idle tick sampling, only on permitted cores.
 * libounce's documented InfoType_IdleTickCount is local to the calling core.
 */
#include "cpu_metrics_switch2.h"
#include <stdlib.h>
#if defined(PLZ_HOST_RECORDING) && !defined(PLZ_CPU_NATIVE_TEST)
struct PlzCpuMeter {bool enabled;};
PlzCpuMeter*plz_cpu_meter_open(void){return calloc(1,sizeof(PlzCpuMeter));}
void plz_cpu_meter_enable(PlzCpuMeter*m,bool enabled){if(m)m->enabled=enabled;}
PlzCpuMetrics plz_cpu_meter_read(PlzCpuMeter*m){(void)m;return(PlzCpuMetrics){0};}
void plz_cpu_meter_close(PlzCpuMeter*m){free(m);}
#else
#include <switch.h>
#include <string.h>
typedef struct {struct PlzCpuMeter*owner;Thread thread;unsigned core;bool started;} Core;
struct PlzCpuMeter{Mutex lock;bool stop,enabled;unsigned generation;Core cores[PLZ_CPU_METRIC_CORES];PlzCpuMetrics result;};
static void sample(void*arg){
 Core*c=arg;PlzCpuMeter*m=c->owner;PlzCpuSample s={0};unsigned prior=0,steps=0,count=0,next=0;unsigned history[PLZ_CPU_HISTORY]={0};
 for(;;){
  mutexLock(&m->lock);bool stop=m->stop,enabled=m->enabled;unsigned generation=m->generation;mutexUnlock(&m->lock);if(stop)break;
  if(!enabled||generation!=prior){plz_cpu_sample_reset(&s);steps=0;count=next=0;prior=generation;}
  if(enabled&&(steps++%10==0)){u64 idle=0,time=svcGetSystemTick();
   bool ok=svcGetCurrentProcessorNumber()==c->core&&R_SUCCEEDED(svcGetInfo(&idle,InfoType_IdleTickCount,INVALID_HANDLE,TickCountInfo_Total));
   bool valid=plz_cpu_sample_update(&s,ok,time,idle);unsigned sum=0,peak=0;if(valid){history[next]=s.percent_tenths;next=(next+1)%PLZ_CPU_HISTORY;if(count<PLZ_CPU_HISTORY)count++;}for(unsigned i=0;i<count;i++){sum+=history[i];if(history[i]>peak)peak=history[i];}
   mutexLock(&m->lock);if(m->generation==generation&&m->enabled){m->result.valid[c->core]=valid;m->result.percent_tenths[c->core]=s.percent_tenths;m->result.samples[c->core]=count;m->result.average_tenths[c->core]=count?sum/count:0;m->result.peak_tenths[c->core]=peak;}mutexUnlock(&m->lock);
  }
  svcSleepThread(100000000);
 }
}
PlzCpuMeter*plz_cpu_meter_open(void){
 PlzCpuMeter*m=calloc(1,sizeof*m);if(!m)return NULL;mutexInit(&m->lock);
 u64 mask=0;if(R_FAILED(svcGetInfo(&mask,InfoType_CoreMask,CUR_PROCESS_HANDLE,0)))return m;
 m->result.mask_known=true;for(unsigned i=0;i<PLZ_CPU_METRIC_CORES;i++)m->result.permitted[i]=(mask&(UINT64_C(1)<<i))!=0;
 for(unsigned i=0;i<PLZ_CPU_METRIC_CORES;i++){if(!m->result.permitted[i])continue;Core*c=&m->cores[i];c->owner=m;c->core=i;
  if(R_FAILED(threadCreate(&c->thread,sample,c,NULL,0x6000,0x38,(int)i)))continue;
  if(R_FAILED(threadStart(&c->thread))){(void)threadClose(&c->thread);continue;}c->started=true;
 }
 return m;
}
void plz_cpu_meter_enable(PlzCpuMeter*m,bool enable){if(!m)return;mutexLock(&m->lock);if(m->enabled!=enable){m->enabled=enable;m->generation++;for(unsigned i=0;i<PLZ_CPU_METRIC_CORES;i++){m->result.valid[i]=false;m->result.percent_tenths[i]=m->result.samples[i]=m->result.average_tenths[i]=m->result.peak_tenths[i]=0;}}mutexUnlock(&m->lock);}
PlzCpuMetrics plz_cpu_meter_read(PlzCpuMeter*m){if(!m)return(PlzCpuMetrics){0};mutexLock(&m->lock);PlzCpuMetrics r=m->result;mutexUnlock(&m->lock);return r;}
void plz_cpu_meter_close(PlzCpuMeter*m){if(!m)return;mutexLock(&m->lock);m->stop=true;mutexUnlock(&m->lock);bool all=true;for(unsigned i=0;i<PLZ_CPU_METRIC_CORES;i++)if(m->cores[i].started){if(R_FAILED(threadWaitForExit(&m->cores[i].thread)))all=false;else (void)threadClose(&m->cores[i].thread);}if(all)free(m);}
#endif
