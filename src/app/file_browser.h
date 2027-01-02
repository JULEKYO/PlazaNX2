/* SPDX-License-Identifier: ISC */
#ifndef PLZ_FILE_BROWSER_H
#define PLZ_FILE_BROWSER_H
#include "library.h"
#define PLZ_FILE_BROWSER_LIMIT 1024u
#define PLZ_FILE_BROWSER_PAGE_ROWS 8u
#define PLZ_FILE_BROWSER_NAME_CAP 256u
#define PLZ_BROWSER_QUERY_CAP 64u
#define PLZ_BROWSER_KEY_COLS 8u
#define PLZ_BROWSER_KEY_COUNT 48u
typedef enum {PLZ_BROWSER_LOADING,PLZ_BROWSER_READY,PLZ_BROWSER_TRUNCATED,PLZ_BROWSER_UNAVAILABLE} PlzBrowserState;
typedef enum {PLZ_BROWSER_FOLDER,PLZ_BROWSER_FILE,PLZ_BROWSER_PROTECTED} PlzBrowserKind;
typedef enum {PLZ_BROWSER_STAY,PLZ_BROWSER_ENTERED,PLZ_BROWSER_INFO,PLZ_BROWSER_BLOCKED} PlzBrowserAction;
typedef struct {char name[PLZ_FILE_BROWSER_NAME_CAP],display[PLZ_FILE_BROWSER_NAME_CAP];PlzBrowserKind kind;uint64_t bytes,inode,device;bool timestamp_known;int64_t modified;} PlzBrowserRow;
typedef struct {size_t visited,skipped,listed;} PlzBrowserStats;
typedef enum {PLZ_BROWSER_FILTER_ALL,PLZ_BROWSER_FILTER_FOLDERS,PLZ_BROWSER_FILTER_FILES,PLZ_BROWSER_FILTER_COUNT} PlzBrowserFilter;
typedef enum {PLZ_BROWSER_SORT_NAME_ASC,PLZ_BROWSER_SORT_NAME_DESC,PLZ_BROWSER_SORT_SIZE,PLZ_BROWSER_SORT_MODIFIED,PLZ_BROWSER_SORT_COUNT} PlzBrowserSort;
typedef struct PlzFileBrowser PlzFileBrowser;
/* Native ordinary path is asynchronous and restricted to SD; host/recovery
 * compatibility path enumerates incrementally. Never opens regular files.
 * Explicit workspace creation is the only mutation. */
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
bool plz_file_browser_root(PlzFileBrowser*b);
size_t plz_file_browser_listed(const PlzFileBrowser*b);
const char*plz_file_browser_query(const PlzFileBrowser*b);
bool plz_file_browser_set_query(PlzFileBrowser*b,const char*query);
PlzBrowserFilter plz_file_browser_filter(const PlzFileBrowser*b);
PlzBrowserSort plz_file_browser_sort(const PlzFileBrowser*b);
void plz_file_browser_filter_step(PlzFileBrowser*b,int direction);
void plz_file_browser_sort_step(PlzFileBrowser*b,int direction);
const char*plz_file_browser_filter_name(PlzBrowserFilter f);
const char*plz_file_browser_sort_name(PlzBrowserSort s);
/* + opens Plaza's own directory, or initiates explicit workspace creation.
 * The two-stage editor/confirmation never overwrites or touches a regular file. */
bool plz_file_browser_rename_available(const PlzFileBrowser*b);
bool plz_file_browser_rename_open(PlzFileBrowser*b);
bool plz_file_browser_renaming(const PlzFileBrowser*b);
const char*plz_file_browser_rename_source(const PlzFileBrowser*b);
bool plz_file_browser_workspace_here(const PlzFileBrowser*b);
bool plz_file_browser_workspace_exists(const PlzFileBrowser*b);
bool plz_file_browser_workspace_pending(const PlzFileBrowser*b);
bool plz_file_browser_workspace_open(PlzFileBrowser*b);
bool plz_file_browser_creating(const PlzFileBrowser*b);
bool plz_file_browser_create_confirming(const PlzFileBrowser*b);
bool plz_file_browser_create_name_valid(const PlzFileBrowser*b);
/* Local directory filename keyboard; this is not a recursive scan. */
bool plz_file_browser_search_open(PlzFileBrowser*b);
bool plz_file_browser_search_active(const PlzFileBrowser*b);
size_t plz_file_browser_search_key(const PlzFileBrowser*b);
const char*plz_file_browser_search_draft(const PlzFileBrowser*b);
const char*plz_file_browser_key_name(size_t key);
void plz_file_browser_search_move(PlzFileBrowser*b,int dx,int dy);
void plz_file_browser_search_press(PlzFileBrowser*b,size_t key);
void plz_file_browser_search_backspace(PlzFileBrowser*b);
void plz_file_browser_search_done(PlzFileBrowser*b,bool apply);
#endif
