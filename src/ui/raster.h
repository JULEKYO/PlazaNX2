/* SPDX-License-Identifier: ISC */
#ifndef PLZ_RASTER_H
#define PLZ_RASTER_H
#include "menu_view.h"
#include "raster_worker.h"
/* A borrowed RGBA8 (R,G,B,A byte sequence) surface. No owned framebuffer. */
typedef struct {uint8_t *pixels; size_t stride; int width,height;
                int view_w,view_h,offset_x,offset_y;PlzRasterWorker *worker;
                bool menu_clear_pending;uint32_t menu_clear_color;} PlzRaster;
bool plz_raster_init(PlzRaster *r,void *pixels,size_t stride,int width,int height);
void plz_raster_set_worker(PlzRaster*,PlzRasterWorker*);
void plz_raster_clear(PlzRaster *r,uint32_t color);
/* Main-menu frames alone may defer the fallback clear. An exactly covering
 * first opaque rectangle subsumes it; all other paint paths resolve it
 * before writing. Letterbox surfaces retain the full original clear. */
void plz_raster_begin_menu(PlzRaster *r,uint32_t fallback);
void plz_raster_finish_menu(PlzRaster *r);
void plz_raster_overlay_rect(PlzRaster*r,PlzRect logical,uint32_t color,unsigned alpha);
PlzPaint plz_raster_paint(PlzRaster *r);
#endif
