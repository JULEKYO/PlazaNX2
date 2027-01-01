/* SPDX-License-Identifier: ISC */
#ifndef PLZ_NRO_METADATA_H
#define PLZ_NRO_METADATA_H
#include "library.h"
#define PLZ_ICON_BYTES_MAX (256u*1024u)
typedef struct {char name[PLZ_NAME_CAP],publisher[PLZ_NAME_CAP],version[24];bool icon_available;PlzGamePlatform platform;} PlzNroMetadata;
/* Read optional ASET metadata only. No ROMFS access or file writes.
 * Icon output is optional; if supplied, receives the original bounded bytes. */
bool plz_nro_metadata_read(const char*local,PlzNroMetadata*out,unsigned char*icon,size_t cap,size_t*icon_size);
#endif
