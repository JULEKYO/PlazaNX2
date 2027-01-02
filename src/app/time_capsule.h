/* SPDX-License-Identifier: ISC */
#ifndef PLZ_TIME_CAPSULE_H
#define PLZ_TIME_CAPSULE_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define PLZ_HISTORY_MAX 64u
#define PLZ_HISTORY_MONTH_MAX 16u
typedef enum {
    PLZ_HISTORY_SOURCE_ALL,PLZ_HISTORY_SEEDSOW,PLZ_HISTORY_ALULA,PLZ_HISTORY_KAIHEN,
    PLZ_HISTORY_OUNCEVK,PLZ_HISTORY_TORONJA,PLZ_HISTORY_RETROARCH,
    PLZ_HISTORY_BRERUN,PLZ_HISTORY_ULTRAHAND,PLZ_HISTORY_DOLPHIN,
    PLZ_HISTORY_PLAZA,PLZ_HISTORY_NINTENDO,PLZ_HISTORY_COMMUNITY,PLZ_HISTORY_NS2JB,PLZ_HISTORY_ANIPLEX,PLZ_HISTORY_SMILEBOOM,PLZ_HISTORY_2K,PLZ_HISTORY_GEZINE,PLZ_HISTORY_SOURCE_COUNT
} PlzHistorySource;
typedef enum {PLZ_HISTORY_PLATFORM_ALL,PLZ_HISTORY_SWITCH2,PLZ_HISTORY_BOTH,PLZ_HISTORY_SWITCH1_CONTEXT,PLZ_HISTORY_PLATFORM_COUNT} PlzHistoryPlatform;
typedef enum {PLZ_HISTORY_RELEASE,PLZ_HISTORY_SOURCE_COMMIT,PLZ_HISTORY_ANNOUNCEMENT,PLZ_HISTORY_PUBLICATION,PLZ_HISTORY_COMMUNITY_REPORT,PLZ_HISTORY_ARCHIVE_GAP} PlzHistoryEvidence;
typedef struct{
    const char*id,*utc,*title,*summary,*url; /* UTC timestamp, day, or day/day; citation may be bibliographic text. */
    PlzHistorySource source;
    PlzHistoryPlatform platform;
    PlzHistoryEvidence evidence;
} PlzHistoryEntry;
typedef struct{
    PlzHistorySource source;PlzHistoryPlatform platform;
    unsigned month; /* 0 any, else YYYYMM */
    bool oldest_first;
} PlzHistoryFilter;
typedef struct{size_t count,index[PLZ_HISTORY_MAX];} PlzHistoryResults;
size_t plz_history_count(void);
const PlzHistoryEntry*plz_history_at(size_t);
const char*plz_history_source_name(PlzHistorySource);
const char*plz_history_platform_name(PlzHistoryPlatform);
const char*plz_history_evidence_name(PlzHistoryEvidence);
unsigned plz_history_month(const PlzHistoryEntry*);
/* Month values in newest-first order; 0 sentinel for all months is not emitted. */
size_t plz_history_months(unsigned out[PLZ_HISTORY_MONTH_MAX]);
bool plz_history_month_label(unsigned month,char*out,size_t cap);
/* Static immutable corpus; no network, filesystem or clock access. */
bool plz_history_filter(PlzHistoryFilter,PlzHistoryResults*);
bool plz_history_validate(void);
#endif
