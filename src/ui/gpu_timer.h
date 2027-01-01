/* SPDX-License-Identifier: ISC */
#ifndef PLZ_GPU_TIMER_H
#define PLZ_GPU_TIMER_H
#include <stdbool.h>
#include <stdint.h>
typedef struct PlzGpuTimer PlzGpuTimer;
typedef struct {bool supported,valid;uint64_t elapsed_ns;unsigned frames_ago;} PlzGpuTiming;
/* Current GLES context required. No blocking GPU synchronization. */
PlzGpuTimer*plz_gpu_timer_open(void);
void plz_gpu_timer_begin(PlzGpuTimer*,bool enabled);
void plz_gpu_timer_end(PlzGpuTimer*);
PlzGpuTiming plz_gpu_timer_read(const PlzGpuTimer*);
void plz_gpu_timer_close(PlzGpuTimer*);
#endif
