/* SPDX-License-Identifier: ISC */
#ifndef PLZ_FILE_BROWSER_H
#define PLZ_FILE_BROWSER_H
#include "library.h"
#define PLZ_FILE_BROWSER_LIMIT 1024u
#define PLZ_FILE_BROWSER_PAGE_ROWS 8u
#define PLZ_FILE_BROWSER_NAME_CAP 256u
typedef enum {PLZ_BROWSER_LOADING,PLZ_BROWSER_READY,PLZ_BROWSER_TRUNCATED,PLZ_BROWSER_UNAVAILABLE} PlzBrowserState;
typedef enum {PLZ_BROWSER_FOLDER,PLZ_BROWSER_FILE,PLZ_BROWSER_PROTECTED} PlzBrowserKind;
typedef enum {PLZ_BROWSER_STAY,PLZ_BROWSER_ENTERED,PLZ_BROWSER_INFO,PLZ_BROWSER_BLOCKED} PlzBrowserAction;
typedef struct {char name[PLZ_FILE_BROWSER_NAME_CAP],display[PLZ_FILE_BROWSER_NAME_CAP];PlzBrowserKind kind;uint64_t bytes;bool timestamp_known;int64_t modified;} PlzBrowserRow;
typedef struct {size_t visited,skipped,listed;} PlzBrowserStats;
typedef struct PlzFileBrowser PlzFileBrowser;
/* Native ordinary path is asynchronous and restricted to SD; host/recovery
 * compatibility path enumerates incrementally. Never opens regular files. */
PlzFileBrowser*plz_file_browser_open(const char*sd_root);
void plz_file_browser_close(PlzFileBrowser*b);
void plz_file_browser_tick(PlzFileBrowser*b,unsigned budget);
PlzBrowserState plz_file_browser_state(const PlzFileBrowser*b);
PlzBrowserStats plz_file_browser_stats(const PlzFileBrowser*b);
const char*plz_file_browser_path(const PlzFileBrowser*b);
const char*plz_file_browser_notice(const PlzFileBrowser*b);
size_t plz_file_browser_count(const PlzFileBrowser*b);
size_t plz_file_browser_selected(const PlzFileBrowser*b);
const PlzBrowserRow*plz_file_browser_row(const PlzFileBrowser*b,size_t row);
const PlzBrowserRow*plz_file_browser_info(const PlzFileBrowser*b);
/* Selected file info path, no filesystem access; never broadens browser scope. */
bool plz_file_browser_info_path(const PlzFileBrowser*,char*out,size_t cap);
void plz_file_browser_discovery(PlzFileBrowser*,const char*status,bool action);
const char*plz_file_browser_discovery_status(const PlzFileBrowser*);
bool plz_file_browser_discovery_action(const PlzFileBrowser*);
bool plz_file_browser_choose(PlzFileBrowser*b,size_t row);
void plz_file_browser_move(PlzFileBrowser*b,int direction);
void plz_file_browser_page(PlzFileBrowser*b,int direction);
PlzBrowserAction plz_file_browser_accept(PlzFileBrowser*b);
/* False at SD root indicates caller should close overlay. */
bool plz_file_browser_back(PlzFileBrowser*b);
bool plz_file_browser_refresh(PlzFileBrowser*b);
#endif
