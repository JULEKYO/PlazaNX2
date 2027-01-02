/* SPDX-License-Identifier: ISC */
#ifndef PLZ_ALBUM_ART_WORKER_H
#define PLZ_ALBUM_ART_WORKER_H
#include "album_art.h"
typedef struct PlzAlbumWorker PlzAlbumWorker;
PlzAlbumWorker*plz_album_worker_open(const char*root);
/* Requests must have a nonzero consumer generation. A different request or
 * cancel invalidates older pending/results without blocking on file I/O. */
bool plz_album_worker_request(PlzAlbumWorker*,const char*relative,uint64_t generation);
void plz_album_worker_cancel(PlzAlbumWorker*);
/* Immutable result ownership transfers to caller, free after GPU forget. */
PlzAlbumThumb*plz_album_worker_take(PlzAlbumWorker*);
bool plz_album_worker_failed(PlzAlbumWorker*,uint64_t generation);
void plz_album_worker_close(PlzAlbumWorker*);
#endif
