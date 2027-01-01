/* SPDX-License-Identifier: ISC */
#ifndef PLZ_CARTRIDGE_NS_H
#define PLZ_CARTRIDGE_NS_H
#include "../app/cartridge.h"
/* Existing initialized NS context required. No extra service initialization or privileges. */
bool plz_card_ns_snapshot(void*,PlzCardSnapshot*);
PlzCardSource plz_card_ns_source(void*,uint64_t);
#endif
