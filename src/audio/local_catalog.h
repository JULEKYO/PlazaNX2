/* SPDX-License-Identifier: ISC */
#ifndef PLZ_LOCAL_CATALOG_H
#define PLZ_LOCAL_CATALOG_H
#include "local_player.h"
/* Worker-owned directory cursor. Only Music/ and switch/Plaza-NX2/music/,
   never writes or traverses symlinks. Count includes only decoder-probed tracks. */
typedef enum {PLZ_CATALOG_IDLE,PLZ_CATALOG_SCANNING,PLZ_CATALOG_DONE,
 PLZ_CATALOG_PARTIAL,PLZ_CATALOG_FULL,PLZ_CATALOG_ERROR} PlzCatalogState;
typedef struct {PlzCatalogState state;size_t count;uint64_t visited,rejected,errors;} PlzCatalogStatus;
typedef struct PlzLocalCatalog PlzLocalCatalog;
PlzLocalCatalog*plz_local_catalog_open(const char*sd_root);
void plz_local_catalog_close(PlzLocalCatalog*);
PlzCatalogStatus plz_local_catalog_step(PlzLocalCatalog*,unsigned budget);
PlzCatalogStatus plz_local_catalog_status(const PlzLocalCatalog*);
const PlzLocalTrack*plz_local_catalog_track(const PlzLocalCatalog*,size_t index);
/* Match available local metadata or relative filename, ASCII-case-insensitive. */
typedef enum {PLZ_LOCAL_SORT_QUEUE,PLZ_LOCAL_SORT_TITLE,PLZ_LOCAL_SORT_ARTIST,PLZ_LOCAL_SORT_ALBUM,PLZ_LOCAL_SORT_COUNT} PlzLocalSort;
/* Missing metadata sorts after present values; equivalent keys retain source order. */
int plz_local_track_compare(const PlzLocalTrack*,const PlzLocalTrack*,PlzLocalSort);
bool plz_local_track_matches(const PlzLocalTrack*,const char*query);
#endif
