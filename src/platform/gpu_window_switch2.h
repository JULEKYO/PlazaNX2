/* SPDX-License-Identifier: ISC */
#ifndef PLZ_GPU_WINDOW_SWITCH2_H
#define PLZ_GPU_WINDOW_SWITCH2_H
#include "gpu_paint.h"
#include "gpu_timer.h"
typedef struct PlzGpuWindow PlzGpuWindow;
/* Separate renderer build. Failure returns before session/config open. */
PlzGpuWindow *plz_gpu_window_open(int*width,int*height);
PlzGpuPaint *plz_gpu_window_paint(PlzGpuWindow*);
bool plz_gpu_window_present(PlzGpuWindow*);
void plz_gpu_window_timer_begin(PlzGpuWindow*,bool);
void plz_gpu_window_timer_end(PlzGpuWindow*);
PlzGpuTiming plz_gpu_window_timing(const PlzGpuWindow*);
const char *plz_gpu_window_renderer(const PlzGpuWindow*);
void plz_gpu_window_close(PlzGpuWindow*);
#endif
