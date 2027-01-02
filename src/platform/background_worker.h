/* SPDX-License-Identifier: ISC */
#ifndef PLZ_BACKGROUND_WORKER_H
#define PLZ_BACKGROUND_WORKER_H
#include "background.h"
#define PLZ_BACKGROUND_CACHE_SLOTS 2u
#define PLZ_BACKGROUND_CACHE_BYTES (16u*1024u*1024u)
typedef enum {PLZ_BG_WORKER_IDLE,PLZ_BG_WORKER_LOADING,PLZ_BG_WORKER_READY,PLZ_BG_WORKER_MISSING,PLZ_BG_WORKER_INVALID} PlzBackgroundWorkerState;
typedef enum {PLZ_BG_SOURCE_NONE,PLZ_BG_SOURCE_EXPLICIT,PLZ_BG_SOURCE_CUSTOM,PLZ_BG_SOURCE_STYLE,PLZ_BG_SOURCE_GLOBAL,PLZ_BG_SOURCE_LEGACY} PlzBackgroundSource;
typedef struct {
 PlzBackgroundSource source;bool rejected_candidate;
 PlzBackgroundWorkerState state;uint64_t generation;bool cache_hit;
 unsigned cached_count;size_t cached_bytes;uint64_t decodes,discarded;
} PlzBackgroundWorkerStatus;
typedef struct PlzBackgroundWorker PlzBackgroundWorker;
/* root and legacy wallpaper are trusted caller-owned configuration paths.
 * Their strings are copied. NULL legacy disables the old-location fallback. */
PlzBackgroundWorker *plz_background_worker_open(const char *root,const char *legacy_wallpaper);
/* Render-thread-only. No file I/O. A new valid key immediately unbinds the old
 * image unless already cached. force_reload bypasses and invalidates all cached keys,
 * because themes can share a global/legacy wallpaper. custom_relative_path is optional, root-relative PNG/JPEG;
 * NULL uses existing Custom -> style -> global -> legacy priority. */
bool plz_background_worker_request(PlzBackgroundWorker*w,PlzStyle style,bool custom,const char*custom_relative_path,unsigned target_w,unsigned target_h,bool force_reload);
/* Fixed inbox slot. strict preview never substitutes a fallback image; applied
 * user selection falls back to stock if the file disappears or fails validation. */
bool plz_background_worker_inbox(PlzBackgroundWorker*,PlzStyle,bool custom,unsigned slot,bool strict,unsigned target_w,unsigned target_h,bool force);
/* Borrowed immutable image; never free its rgba. Valid until the next request
 * or close on the render thread. A loading/missing/invalid key returns zeros. */
PlzBackground plz_background_worker_get(PlzBackgroundWorker*w);
PlzBackgroundWorkerStatus plz_background_worker_status(PlzBackgroundWorker*w);
/* Join before filesystem/service reload or app exit. One in-progress bounded
 * image decode can finish; pending work is discarded. */
void plz_background_worker_close(PlzBackgroundWorker*w);
#endif
