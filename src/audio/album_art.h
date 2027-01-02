/* SPDX-License-Identifier: ISC */
#ifndef PLZ_ALBUM_ART_H
#define PLZ_ALBUM_ART_H
#include <stdbool.h>
#include <stdint.h>
#define PLZ_ALBUM_EDGE 96u
#define PLZ_ALBUM_PATH 512u
typedef enum {PLZ_ART_NONE,PLZ_ART_LOADING,PLZ_ART_READY,PLZ_ART_UNSUPPORTED} PlzAlbumState;
typedef struct {uint64_t generation;PlzAlbumState state;unsigned w,h;uint8_t rgba[PLZ_ALBUM_EDGE*PLZ_ALBUM_EDGE*4];char relative[PLZ_ALBUM_PATH];} PlzAlbumThumb;
/* Only local Music/ and switch/Plaza-NX2/music/ descendants are eligible.
 * Return genuine bounded embedded APIC/PICTURE thumbnail or no cover. */
bool plz_album_relative_allowed(const char*);
PlzAlbumState plz_album_read(const char*sd_root,const char*relative,PlzAlbumThumb*);
#endif
