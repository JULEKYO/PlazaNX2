#include "cpu_metrics.h"
#include <assert.h>
#include <stdio.h>
int main(void){PlzCpuSample s={0};assert(!plz_cpu_sample_update(&s,true,100,10));assert(plz_cpu_sample_update(&s,true,200,70)&&s.percent_tenths==400);assert(plz_cpu_sample_update(&s,true,300,70)&&s.percent_tenths==1000);assert(plz_cpu_sample_update(&s,true,400,170)&&s.percent_tenths==0);assert(!plz_cpu_sample_update(&s,true,401,190));assert(!plz_cpu_sample_update(&s,true,400,190));assert(!plz_cpu_sample_update(&s,false,0,0));assert(!s.valid&&!s.baseline);assert(!plz_cpu_sample_update(&s,true,1,1));assert(plz_cpu_sample_update(&s,true,UINT64_MAX,UINT64_MAX/2)&&s.percent_tenths==500);puts("CPU idle tick baseline, utilization, denied/reset/wrap and overflow tests PASS");}
