/* SPDX-License-Identifier: ISC */
#ifndef PLZ_CARTRIDGE_H
#define PLZ_CARTRIDGE_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define PLZ_CARD_LIMIT 64u
#define PLZ_CARD_HISTORY_LIMIT 512u
typedef enum { PLZ_CARD_UNCHECKED, PLZ_CARD_EMPTY, PLZ_CARD_PRESENT, PLZ_CARD_UNAVAILABLE } PlzCardPresence;
typedef enum { PLZ_CARD_SOURCE_UNKNOWN, PLZ_CARD_SOURCE_PHYSICAL, PLZ_CARD_SOURCE_INSTALLED, PLZ_CARD_SOURCE_BOTH } PlzCardSource;
typedef enum { PLZ_CARD_AVAIL_UNKNOWN, PLZ_CARD_AVAIL_PRESENT, PLZ_CARD_AVAIL_MISSING, PLZ_CARD_AVAIL_DIFFERENT, PLZ_CARD_AVAIL_INSTALLED } PlzCardAvailability;
typedef struct { PlzCardPresence presence; size_t count; uint64_t ids[PLZ_CARD_LIMIT]; } PlzCardSnapshot;
typedef struct { size_t count; uint64_t ids[PLZ_CARD_HISTORY_LIMIT]; } PlzCardHistory;
typedef struct { PlzCardSnapshot card; PlzCardHistory history; bool dirty; } PlzCartridge;
typedef struct { PlzCardSource source; PlzCardAvailability availability; bool block_launch; } PlzCardStatus;
typedef enum { PLZ_CARD_CONFIG_OK, PLZ_CARD_CONFIG_MISSING, PLZ_CARD_CONFIG_INVALID, PLZ_CARD_CONFIG_IO } PlzCardConfigResult;
typedef bool(*PlzCardRead)(void*,PlzCardSnapshot*);
typedef PlzCardSource(*PlzCardReadSource)(void*,uint64_t);
void plz_card_init(PlzCartridge*);
/* Query one snapshot, exact application IDs; no scanning library or files. */
bool plz_card_refresh(PlzCartridge*,PlzCardRead,void*);
bool plz_card_remember(PlzCartridge*,uint64_t);
bool plz_card_known(const PlzCartridge*,uint64_t);
PlzCardStatus plz_card_status(const PlzCartridge*,uint64_t,PlzCardSource);
/* Fresh read before any OS handoff. An unverified title blocks even without prior physical-card history. */
PlzCardStatus plz_card_recheck(PlzCartridge*,uint64_t,PlzCardRead,PlzCardReadSource,void*);
PlzCardConfigResult plz_card_load(const char*,PlzCartridge*);
PlzCardConfigResult plz_card_save(const char*,PlzCartridge*);
#endif
