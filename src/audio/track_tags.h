/* SPDX-License-Identifier: ISC */
#ifndef PLZ_TRACK_TAGS_H
#define PLZ_TRACK_TAGS_H
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#define PLZ_TRACK_TAG_CAP 128u
typedef struct {char title[PLZ_TRACK_TAG_CAP],artist[PLZ_TRACK_TAG_CAP],album[PLZ_TRACK_TAG_CAP];} PlzTrackTags;
typedef enum {PLZ_TAG_MP3,PLZ_TAG_FLAC,PLZ_TAG_VORBIS} PlzTagFormat;
/* Read optional metadata from the same validated descriptor. No writes, no
 * image decode, no new path opens; restores the original file position.
 * On malformed or unsupported metadata all output fields remain empty. */
bool plz_track_tags(FILE*,long size,PlzTagFormat,PlzTrackTags*);
#endif
