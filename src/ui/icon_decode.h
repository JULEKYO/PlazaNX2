/* SPDX-License-Identifier: ISC */
#ifndef PLZ_ICON_DECODE_H
#define PLZ_ICON_DECODE_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define PLZ_ICON_EDGE 256
typedef struct {uint8_t rgba[PLZ_ICON_EDGE*PLZ_ICON_EDGE*4];unsigned w,h;} PlzIcon;
bool plz_icon_decode(const unsigned char*data,size_t size,PlzIcon*out);
#endif
