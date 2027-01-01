/* SPDX-License-Identifier: ISC */
#include "cpu_metrics.h"
void plz_cpu_sample_reset(PlzCpuSample*s){if(s)*s=(PlzCpuSample){0};}
bool plz_cpu_sample_update(PlzCpuSample*s,bool available,uint64_t time,uint64_t idle){
 if(!s)return false;
 if(!available){plz_cpu_sample_reset(s);return false;}
 bool valid=s->baseline&&time>s->time&&idle>=s->total_idle&&idle-s->total_idle<=time-s->time;
 unsigned p=0;if(valid){uint64_t elapsed=time-s->time,busy=elapsed-(idle-s->total_idle);/* Avoid integer multiplication overflow for long intervals. */p=(unsigned)((long double)busy*1000.0L/(long double)elapsed+0.5L);if(p>1000)p=1000;}
 *s=(PlzCpuSample){.time=time,.total_idle=idle,.baseline=true,.valid=valid,.percent_tenths=p};return valid;
}
