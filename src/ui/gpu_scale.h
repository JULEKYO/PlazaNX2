/* SPDX-License-Identifier: ISC
 * Experimental cooperative Plaza-only renderer scaling. Native by default. */
#ifndef PLZ_GPU_SCALE_H
#define PLZ_GPU_SCALE_H
#include "menu_view.h"
typedef enum {PLZ_GPU_SCALE_NATIVE=0,PLZ_GPU_SCALE_QUALITY,PLZ_GPU_SCALE_TRAVEL,PLZ_GPU_SCALE_COUNT} PlzGpuScaleMode;
typedef struct {PlzGpuScaleMode requested,active;int output_w,output_h,render_w,render_h;PlzRect output_viewport;unsigned render_percent;size_t offscreen_bytes;bool fallback;} PlzGpuScaleInfo;
typedef struct PlzGpuScale PlzGpuScale;
const char*plz_gpu_scale_name(PlzGpuScaleMode mode);
/* Pure geometry. Native mode returns original surface size and no allocation.
 * Reduced presets render exact 16:9 content; small displays stay native. */
bool plz_gpu_scale_geometry(PlzGpuScaleMode mode,int w,int h,PlzGpuScaleInfo*out);
/* All GL calls require current GLES3 context on same render thread. New is CPU
 * only; FBO/shader are lazily allocated for a requested non-native preset. */
PlzGpuScale*plz_gpu_scale_new(void);
void plz_gpu_scale_free(PlzGpuScale*);
/* Caller has bound intended draw framebuffer. Begins a frame by binding
 * an offscreen color FBO only when scaled. On allocation failure uses native
 * and reports fallback. Actual renderer must draw into returned render dims. */
bool plz_gpu_scale_begin(PlzGpuScale*s,PlzGpuScaleMode mode,int w,int h,uint32_t clear,PlzGpuScaleInfo*out);
/* Finish AFTER rendering, before presentation. No readback, waits or frame
 * generation. Native is a no-op; scaled mode composites and restores original
 * draw/read framebuffer bindings. Next painter begins normal state setup. */
bool plz_gpu_scale_finish(PlzGpuScale*s,float sharpness);
#endif
