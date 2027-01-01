/* SPDX-License-Identifier: ISC */
#ifndef PLZ_RASTER_H
#define PLZ_RASTER_H
#include "menu_view.h"
#include "raster_worker.h"
/* A borrowed RGBA8 (R,G,B,A byte sequence) surface. No owned framebuffer. */
typedef struct {uint8_t *pixels; size_t stride; int width,height;
                int view_w,view_h,offset_x,offset_y;PlzRasterWorker *worker;} PlzRaster;
bool plz_raster_init(PlzRaster *r,void *pixels,size_t stride,int width,int height);
void plz_raster_set_worker(PlzRaster*,PlzRasterWorker*);
void plz_raster_clear(PlzRaster *r,uint32_t color);
void plz_raster_overlay_rect(PlzRaster*r,PlzRect logical,uint32_t color,unsigned alpha);
PlzPaint plz_raster_paint(PlzRaster *r);
#endif
