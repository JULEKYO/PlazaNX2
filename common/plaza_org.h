/* SPDX-License-Identifier: ISC */
#pragma once
#include <stdbool.h>
#include <stddef.h>

#define PLAZA_ORG_PATH_MAX 1024
typedef enum {
    PLAZA_SORT_AZ, PLAZA_SORT_ZA, PLAZA_SORT_AUTHOR, PLAZA_SORT_COUNT
} PlazaSort;
typedef enum {
    PLAZA_ORG_OK=0, PLAZA_ORG_INVALID, PLAZA_ORG_EXISTS,
    PLAZA_ORG_IO, PLAZA_ORG_NOT_FOUND, PLAZA_ORG_PARTIAL
} PlazaOrgResult;

/* All operations are limited to the configured Switch homebrew root.
 * selectedPath must have been returned by the scanner for currentDir. */
bool plazaOrgValidPath(const char *path);
/* Backend package/shortcut paths are not organization mutation targets. */
bool plazaOrgProtectedPath(const char *path);
bool plazaOrgSelectedObject(const char *currentDir,const char *selectedPath,char *out,size_t cap);
PlazaOrgResult plazaOrgCreateFolder(const char *currentDir,const char *name);
PlazaOrgResult plazaOrgMove(const char *currentDir,const char *selectedPath,const char *destinationDir);
PlazaOrgResult plazaOrgSetHidden(const char *folder,bool hidden);
bool plazaOrgIsHidden(const char *folder);
bool plazaOrgIsCategory(const char *folder);
const char *plazaOrgResultText(PlazaOrgResult r);
void plazaOrgSetSort(PlazaSort mode);
PlazaSort plazaOrgGetSort(void);
void plazaOrgSetReveal(bool reveal);
bool plazaOrgGetReveal(void);
/* Own preferences file, separate from upstream theme/config. */
#define PLAZA_ORG_CONFIG "sdmc:/config/plazanx2/organization.cfg"
bool plazaOrgLoad(const char *path);
bool plazaOrgSave(const char *path);
bool plazaOrgCanOrganize(const char *dir);
typedef bool (*PlazaOrgFolderVisitor)(const char *folder,void *arg);
size_t plazaOrgWalkFolders(PlazaOrgFolderVisitor visitor,void *arg,size_t limit);
