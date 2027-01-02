/* SPDX-License-Identifier: ISC */
#ifndef PLZ_GPU_PAINT_H
#define PLZ_GPU_PAINT_H
#include "menu_view.h"
typedef struct PlzGpuPaint PlzGpuPaint;
typedef struct {unsigned draws,quads,uploads,dropped,glyph_uploads,glyph_deferred,fused_clears;bool error;} PlzGpuStats;
/* Current GLES 3 context required for all calls. Creates no window and no CPU framebuffer. */
PlzGpuPaint *plz_gpu_paint_new(void);
void plz_gpu_paint_free(PlzGpuPaint*);
bool plz_gpu_begin(PlzGpuPaint*,int width,int height,uint32_t clear);
/* Own complete window target only, dimensions must be the actual full
 * framebuffer extent (not a subviewport or cropped/offscreen target).
 * Exact 16:9 + first full logical opaque rect can replace default clear.
 * Unexpected first draw and empty/non-16:9 frames keep fallback clear. */
bool plz_gpu_begin_menu(PlzGpuPaint*,int width,int height,uint32_t fallback);
void plz_gpu_overlay_rect(PlzGpuPaint*,PlzRect,uint32_t color,unsigned alpha);
PlzPaint plz_gpu_paint_callbacks(PlzGpuPaint*);
PlzGpuStats plz_gpu_end(PlzGpuPaint*);
/* Register only immutable RGBA sources whose lifetime is owned by caller.
 * Call forget BEFORE freeing or changing source memory (or re-register with
 * a new generation). Repeated frames then need no source read or upload. */
bool plz_gpu_image_register(PlzGpuPaint*,const uint8_t*,unsigned w,unsigned h,uint64_t generation);
bool plz_gpu_font_has_codepoint(uint32_t cp);
void plz_gpu_image_forget(PlzGpuPaint*,const uint8_t*);
#endif
