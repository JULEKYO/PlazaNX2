/* SPDX-License-Identifier: ISC */
#ifndef PLZ_CPU_METRICS_H
#define PLZ_CPU_METRICS_H
#include <stdbool.h>
#include <stdint.h>
typedef struct {uint64_t time,total_idle;bool baseline,valid;unsigned percent_tenths;} PlzCpuSample;
void plz_cpu_sample_reset(PlzCpuSample*);
bool plz_cpu_sample_update(PlzCpuSample*,bool available,uint64_t time,uint64_t idle);
#endif
