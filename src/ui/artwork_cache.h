/* SPDX-License-Identifier: ISC */
#ifndef PLZ_ARTWORK_CACHE_H
#define PLZ_ARTWORK_CACHE_H
#include "library.h"
#include "icon_decode.h"
#define PLZ_ARTWORK_CACHE_LIMIT 128u
#define PLZ_ARTWORK_CACHE_BYTES_MAX ((PLZ_ARTWORK_CACHE_LIMIT+1u)*(PLZ_ICON_EDGE*PLZ_ICON_EDGE*4u+512u))
typedef struct PlzArtworkCache PlzArtworkCache;
typedef struct {bool known,complete;size_t records;uint64_t bytes;} PlzArtworkCacheStats;
typedef struct {char key[65];unsigned char source[32];} PlzArtworkToken;
typedef struct {char name[PLZ_NAME_CAP],publisher[PLZ_NAME_CAP],version[24];bool source_metadata_known,icon_available,content_only;PlzGamePlatform platform;} PlzCachedMetadata;
/* Worker only. Own cache dir under dedicated Plaza root, never user icon paths. */
PlzArtworkCache*plz_artwork_cache_open(const char*plaza_root,const char*sd_root,size_t limit);
/* Scanner-owned read-only handle; no mkdir, writes, eviction or clear. */
PlzArtworkCache*plz_artwork_cache_open_readonly(const char*plaza_root,const char*sd_root);
/* Worker-only measured owned regular cache files; no mutation. */
PlzArtworkCacheStats plz_artwork_cache_stats(PlzArtworkCache*c);
void plz_artwork_cache_close(PlzArtworkCache*c);
bool plz_artwork_cache_source(PlzArtworkCache*c,const PlzEntry*entry,PlzArtworkToken*out);
bool plz_artwork_cache_read(PlzArtworkCache*c,const PlzEntry*entry,PlzIcon*out,PlzCachedMetadata*meta);
/* Store only actual source pixels, using token computed BEFORE source read. */
bool plz_artwork_cache_store(PlzArtworkCache*c,const PlzEntry*entry,const PlzArtworkToken*before,const PlzIcon*icon);
/* Metadata-only records are optional; caller supplies current source fields
 * after real metadata read and never invents them. No fabricated artwork. */
bool plz_artwork_cache_read_metadata(PlzArtworkCache*c,const PlzEntry*entry,PlzCachedMetadata*meta);
bool plz_artwork_cache_store_metadata(PlzArtworkCache*c,const PlzEntry*entry,const PlzArtworkToken*before);
/* Explicit refresh: delete only validly identified cache-owned regular files. */
bool plz_artwork_cache_clear(PlzArtworkCache*c);
#endif
