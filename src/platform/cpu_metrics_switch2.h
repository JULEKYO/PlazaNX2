/* SPDX-License-Identifier: ISC */
#ifndef PLZ_CPU_METRICS_SWITCH2_H
#define PLZ_CPU_METRICS_SWITCH2_H
#include "cpu_metrics.h"
#define PLZ_CPU_METRIC_CORES 8
#define PLZ_CPU_HISTORY 120u
typedef struct {bool mask_known,permitted[PLZ_CPU_METRIC_CORES],valid[PLZ_CPU_METRIC_CORES];unsigned percent_tenths[PLZ_CPU_METRIC_CORES],samples[PLZ_CPU_METRIC_CORES],average_tenths[PLZ_CPU_METRIC_CORES],peak_tenths[PLZ_CPU_METRIC_CORES];} PlzCpuMetrics;
typedef struct PlzCpuMeter PlzCpuMeter;
PlzCpuMeter*plz_cpu_meter_open(void);
void plz_cpu_meter_enable(PlzCpuMeter*,bool);
PlzCpuMetrics plz_cpu_meter_read(PlzCpuMeter*);
void plz_cpu_meter_close(PlzCpuMeter*);
#endif
