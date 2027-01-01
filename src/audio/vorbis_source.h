/* SPDX-License-Identifier: ISC */
#ifndef PLZ_VORBIS_SOURCE_H
#define PLZ_VORBIS_SOURCE_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
typedef enum {PLZ_OGG_UNKNOWN,PLZ_OGG_OPUS,PLZ_OGG_VORBIS} PlzOggKind;
/* Inspect only the bounded BOS first packet; never infer codec by extension. */
PlzOggKind plz_ogg_identify(FILE*,long size);
typedef struct PlzVorbis PlzVorbis;
PlzVorbis*plz_vorbis_open(FILE*,long,unsigned*,unsigned*,uint64_t*);
void plz_vorbis_close(PlzVorbis*);
size_t plz_vorbis_read(PlzVorbis*,int16_t*,size_t);
bool plz_vorbis_seek(PlzVorbis*,uint64_t);
#endif
