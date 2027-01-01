/* SPDX-License-Identifier: ISC */
#ifndef PLZ_ADDON_PACKAGE_H
#define PLZ_ADDON_PACKAGE_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define PLZ_ADDON_ID_CAP 48
#define PLZ_ADDON_VERSION_CAP 32
#define PLZ_ADDON_PATH_CAP 160
#define PLZ_ADDON_HASH_CAP 65
#define PLZ_ADDON_MAX_FILES 64
#define PLZ_ADDON_MAX_DEPS 8
#define PLZ_ADDON_MAX_BYTES (64u * 1024u * 1024u)
typedef enum {
    PLZ_ADDON_OK, PLZ_ADDON_NOT_FOUND, PLZ_ADDON_INVALID, PLZ_ADDON_IO,
    PLZ_ADDON_CONFIRM_REQUIRED, PLZ_ADDON_CHANGED, PLZ_ADDON_CONFLICT,
    PLZ_ADDON_DEPENDENCY, PLZ_ADDON_DISABLED, PLZ_ADDON_TOO_LARGE
} PlzAddonResult;
typedef struct { char id[PLZ_ADDON_ID_CAP], version[PLZ_ADDON_VERSION_CAP]; } PlzAddonDependency;
typedef struct {
    char path[PLZ_ADDON_PATH_CAP], sha256[PLZ_ADDON_HASH_CAP];
    uint64_t size, offset;
} PlzAddonFile;
typedef struct {
    char id[PLZ_ADDON_ID_CAP], version[PLZ_ADDON_VERSION_CAP], name[96], description[240];
    char sha256[PLZ_ADDON_HASH_CAP]; /* Entire package digest; compare with trusted source. */
    size_t files, deps;uint64_t package_bytes;
    PlzAddonFile file[PLZ_ADDON_MAX_FILES];
    PlzAddonDependency dependency[PLZ_ADDON_MAX_DEPS];
} PlzAddonInfo;
typedef struct { char current[PLZ_ADDON_HASH_CAP], previous[PLZ_ADDON_HASH_CAP]; bool enabled; } PlzAddonState;
/* Packages are bounded, non-executable virtual archives. No arbitrary extraction paths.
 * root must be a dedicated app-owned addons directory, not an SD root. Single writer. */
PlzAddonResult plz_addon_inspect(const char *package, PlzAddonInfo *out);
PlzAddonResult plz_addon_state(const char *root, const char *id, PlzAddonState *out);
typedef struct {
    char id[PLZ_ADDON_ID_CAP], version[PLZ_ADDON_VERSION_CAP], name[96];
    PlzAddonState state;
    PlzAddonResult status;
} PlzAddonListing;
/* Populate caller-owned bounded storage, including disabled/reversibly removed
 * and invalid entries. A missing root is an empty list. No implicit creation. */
PlzAddonResult plz_addon_list(const char *root, PlzAddonListing *rows, size_t cap, size_t *count);
PlzAddonResult plz_addon_active_info(const char *root,const char *id,PlzAddonInfo *out);
PlzAddonResult plz_addon_install(const char *root, const char *package,
    const char *expected_sha256, bool confirmed);
PlzAddonResult plz_addon_set_enabled(const char *root, const char *id, bool enabled, bool confirmed);
/* Undo swaps current/previous; remove logically uninstalls but retains previous generation. */
PlzAddonResult plz_addon_rollback(const char *root, const char *id, bool confirmed);
PlzAddonResult plz_addon_remove(const char *root, const char *id, bool confirmed);
/* No auto execution. Validate the entire active package before reading a member. */
PlzAddonResult plz_addon_read(const char *root, const char *id, const char *member,
    void *buffer, size_t cap, size_t *written);
const char *plz_addon_result_name(PlzAddonResult result);
#endif
