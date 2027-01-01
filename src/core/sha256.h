/* SPDX-License-Identifier: ISC */
#ifndef PLZ_SHA256_H
#define PLZ_SHA256_H
#include <stdint.h>
#include <stddef.h>
typedef struct {uint32_t h[8];uint64_t bytes;unsigned char block[64];size_t used;} PlzSha256;
void plz_sha256_init(PlzSha256*s);
void plz_sha256_update(PlzSha256*s,const void*data,size_t size);
void plz_sha256_final(PlzSha256*s,unsigned char out[32]);
#endif
