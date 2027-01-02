/* SPDX-License-Identifier: ISC */
#ifndef PLZ_ICON_DECODE_H
#define PLZ_ICON_DECODE_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define PLZ_ICON_EDGE 256
typedef struct {uint8_t rgba[PLZ_ICON_EDGE*PLZ_ICON_EDGE*4];unsigned w,h;} PlzIcon;
/* Bounded metadata helpers share the existing image decoder/inflater. */
bool plz_icon_dimensions(const unsigned char*,size_t,unsigned*,unsigned*);
bool plz_icon_encoded_valid(const unsigned char*data,size_t size,bool full);
bool plz_nacp_inflate_titles(const unsigned char*data,size_t size,unsigned char*out,size_t cap);
bool plz_icon_decode(const unsigned char*data,size_t size,PlzIcon*out);
#endif
