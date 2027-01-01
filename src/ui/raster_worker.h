/* SPDX-License-Identifier: ISC */
#ifndef PLZ_RASTER_WORKER_H
#define PLZ_RASTER_WORKER_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
typedef struct PlzRasterWorker PlzRasterWorker;
typedef void(*PlzRasterBand)(const void *context,int first,int end);
typedef struct {uint64_t submitted,completed;int native_core;bool available;} PlzRasterWorkerStats;
/* Persistent worker owner. Create once, close only after all synchronous
 * calls return. Only the render owner may submit/close. NULL is serial. */
PlzRasterWorker*plz_raster_worker_open(void);
void plz_raster_worker_close(PlzRasterWorker*);
PlzRasterWorkerStats plz_raster_worker_stats(PlzRasterWorker*);
/* False => nothing was dispatched; caller should draw full range serially.
 * True => both ranges completed, no pointer retained by worker after return. */
bool plz_raster_worker_run(PlzRasterWorker*,PlzRasterBand,const void*,int first,int split,int end);
#endif
