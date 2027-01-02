/* SPDX-License-Identifier: ISC */
#ifndef PLZ_COMPRESSED_SOURCE_H
#define PLZ_COMPRESSED_SOURCE_H
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stddef.h>
#include "track_tags.h"
typedef struct PlzCompressed PlzCompressed;
typedef enum {PLZ_COMPRESSED_MP3,PLZ_COMPRESSED_FLAC,PLZ_COMPRESSED_VORBIS} PlzCompressedKind;
/* Decoder owns the FILE only after success; caller closes it on failure. */
PlzCompressed*plz_compressed_open(FILE*,long,PlzCompressedKind,unsigned*,unsigned*,uint64_t*);
void plz_compressed_close(PlzCompressed*);
bool plz_compressed_seek(PlzCompressed*,uint64_t);
size_t plz_compressed_read(PlzCompressed*,int16_t*,size_t);
bool plz_compressed_tags(PlzCompressed*,PlzTrackTags*);
bool plz_compressed_failed(const PlzCompressed*);
#endif
