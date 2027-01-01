/* SPDX-License-Identifier: ISC */
#ifndef PLZ_NUP_METADATA_H
#define PLZ_NUP_METADATA_H
#include "nro_metadata.h"
/* Bounded metadata-only reader, not full NUP validation or a loader. */
bool plz_nup_metadata_read(const char*local,PlzNroMetadata*out,unsigned char*icon,size_t cap,size_t*icon_size,bool*base_present);
#endif
