/* SPDX-License-Identifier: ISC */
#ifndef PLZ_HPAK_CATALOG_H
#define PLZ_HPAK_CATALOG_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define PLZ_HPAK_JSON_MAX (2u*1024u*1024u)
#define PLZ_HPAK_CAP 512
typedef enum { PLZ_HPAK_CORE, PLZ_HPAK_COMMUNITY } PlzHpakRepo;
typedef enum { PLZ_HPAK_NRO,PLZ_HPAK_ZIP,PLZ_HPAK_OTHER } PlzHpakKind;
typedef struct {
    char name[64],version[48],title[128],author[96],description[256],category[64];
    char file[128],sha256[65],download_url[384];
    uint64_t size;
    PlzHpakKind kind;
    unsigned repo_mask;
    bool conflict;
} PlzHpakEntry;
typedef struct { size_t count,rejected;PlzHpakEntry row[PLZ_HPAK_CAP]; } PlzHpakCatalog;
const char *plz_hpak_index_url(PlzHpakRepo repo);
/* Parse only the published Ouncebrew repo.json schema. No network or installation.
 * On malformed JSON, duplicate relevant fields, or cap exhaustion, return false
 * and keep prior catalog unchanged. Invalid entry values are counted/rejected. */
bool plz_hpak_parse(PlzHpakCatalog *catalog,PlzHpakRepo repo,const char *json,size_t bytes);
bool plz_hpak_matches(const PlzHpakEntry *row,const char *query,const char *category);
/* Validate exact local bytes against the chosen catalog hash/length; no execution,
 * no extraction, no implication that a matching payload runs on Switch 2. */
bool plz_hpak_verify(const PlzHpakEntry *row,const char *local);
#endif
