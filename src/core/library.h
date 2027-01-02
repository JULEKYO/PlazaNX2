/* SPDX-License-Identifier: ISC */
#ifndef PLAZA_LIBRARY_H
#define PLAZA_LIBRARY_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define PLZ_PATH_CAP 1024
#define PLZ_NAME_CAP 96
#define PLZ_LIBRARY_MAX 4096
#define PLZ_FOLDER_MAX 128
#define PLZ_FOLDER_ICON_COUNT 8u
#define PLZ_FOLDER_AUTO_SWITCH1 UINT32_MAX
#define PLZ_FOLDER_AUTO_SWITCH2 (UINT32_MAX-1u)
#define PLZ_FOLDER_AUTO_UNKNOWN (UINT32_MAX-2u)
#define PLZ_FOLDER_AUTO_EMULATORS (UINT32_MAX-3u)
#define PLZ_FOLDER_PREVIEW_MAX 4u
typedef enum { PLZ_HOME_BREW=1, PLZ_NUP_INVENTORY=2, PLZ_ARCHIVE_INVENTORY=3, PLZ_INSTALLED_TITLE=4, PLZ_ROM_SHORTCUT=5 } PlzEntryKind;
typedef enum { PLZ_PLATFORM_UNKNOWN, PLZ_PLATFORM_SWITCH1, PLZ_PLATFORM_SWITCH2 } PlzGamePlatform;
typedef enum { PLZ_SORT_DISCOVERY,PLZ_SORT_NAME_ASC,PLZ_SORT_NAME_DESC,PLZ_SORT_FAVOURITES,PLZ_SORT_CATEGORY,PLZ_SORT_RECENT,PLZ_SORT_COUNT } PlzSortMode;
typedef enum { PLZ_OK, PLZ_INVALID, PLZ_EXISTS, PLZ_NOT_FOUND, PLZ_LIMIT, PLZ_NO_MEMORY } PlzResult;
typedef struct { char path[PLZ_PATH_CAP]; char name[PLZ_NAME_CAP]; PlzEntryKind kind; uint32_t folder; bool favourite,hidden,on_home; PlzGamePlatform platform; char publisher[PLZ_NAME_CAP],version[24];bool icon_available,content_only;char alias[PLZ_NAME_CAP];uint32_t manual_order,last_used;bool play_age_known;uint32_t play_age_minutes; uint16_t name_catalog; } PlzEntry;
typedef struct { uint32_t id; char name[PLZ_NAME_CAP]; uint32_t color,manual_order;unsigned icon;bool hidden; } PlzFolder;
typedef struct {size_t visible_count,hidden_count,preview_count;size_t preview[PLZ_FOLDER_PREVIEW_MAX];} PlzFolderSummary;
typedef struct PlzLibrary PlzLibrary;
/* Inventory visibility only; does not remove legacy config rows. */
typedef enum {PLZ_HB_PATH_ACCEPTED,PLZ_HB_PATH_LONG,PLZ_HB_PATH_INVALID,PLZ_HB_PATH_PROTECTED} PlzHomebrewPathPolicy;
/* Pure shared policy: candidate visibility, scanner and artwork source. No I/O. */
PlzHomebrewPathPolicy plz_homebrew_path_policy(const char*canonical);
bool plz_homebrew_path_allowed(const char*canonical);
bool plz_homebrew_internal_component(const char*relative);
bool plz_homebrew_directory_allowed(const char*relative);
bool plz_homebrew_backend_technical(const char*relative);
bool plz_homebrew_backend_nro(const char*relative);
bool plz_inventory_reserved_relative(const char*relative);
bool plz_inventory_path_allowed(const char*path);
bool plz_inventory_private_relative(const char*relative);
bool plz_nup_library_relative(const char*relative);
bool plz_nup_candidate_path(const char*path);
void plz_display_text(char*out,size_t cap,const char*in,size_t input_cap);
PlzLibrary *plz_library_new(size_t capacity);
void plz_library_free(PlzLibrary *library);
size_t plz_entry_count(const PlzLibrary *library);
size_t plz_folder_count(const PlzLibrary *library);
const PlzEntry *plz_entry_at(const PlzLibrary *library,size_t index);
const PlzFolder *plz_folder_at(const PlzLibrary *library,size_t index);
const PlzEntry *plz_entry_find(const PlzLibrary *library,const char *path);
/* Exact existing ASCII-folded identity lookup; SIZE_MAX if absent. */
size_t plz_entry_index(const PlzLibrary *library,const char *path);
bool plz_rom_shortcut_identity(const char *identity);
PlzResult plz_entry_discover(PlzLibrary *library,const char *path,const char *name,PlzEntryKind kind);
/* Platform is verified current-session metadata, never inferred from extension.
 * Installed titles have a separate, non-filesystem identity. */
PlzResult plz_entry_game_platform(PlzLibrary *library,const char *identity,PlzGamePlatform platform);
/* Advisory name catalog for freshly discovered NUP inventory only. Never
 * modifies verified platform, source identity, or launch eligibility. */
PlzGamePlatform plz_entry_suggested_platform(const PlzEntry*entry);
PlzGamePlatform plz_entry_organization_platform(const PlzEntry*entry);
const char *plz_entry_name_match(const PlzEntry*entry);
/* Optional stable local cover filename stem; never a network identifier. */
const char *plz_entry_catalog_icon_key(const PlzEntry*entry);
PlzResult plz_entry_content_only(PlzLibrary*library,const char*identity,bool value);
PlzResult plz_entry_metadata(PlzLibrary *library,const char *identity,const char *publisher,const char *version,bool icon_available);
PlzResult plz_entry_discover_installed(PlzLibrary *library,uint64_t title_id,const char *name,PlzGamePlatform platform);
PlzResult plz_folder_create(PlzLibrary *library,const char *name,uint32_t color,uint32_t *id);
PlzResult plz_folder_rename(PlzLibrary *library,uint32_t id,const char *name);
unsigned plz_library_folder_style(const PlzLibrary*library);
PlzResult plz_library_set_folder_style(PlzLibrary*library,unsigned style);
PlzResult plz_folder_icon(PlzLibrary*library,uint32_t id,unsigned icon);
PlzResult plz_folder_color(PlzLibrary*library,uint32_t id,uint32_t color);
PlzSortMode plz_library_sort_mode(const PlzLibrary*library);
PlzResult plz_library_set_sort(PlzLibrary*library,PlzSortMode mode);
PlzResult plz_folder_hidden(PlzLibrary*library,uint32_t id,bool hidden);
PlzResult plz_folder_move_order(PlzLibrary*library,uint32_t id,int direction,bool include_hidden);
bool plz_folder_summary(const PlzLibrary*library,uint32_t id,PlzFolderSummary*out);
PlzResult plz_folder_swap_order(PlzLibrary*library,uint32_t a,uint32_t b);
PlzResult plz_entry_swap_order(PlzLibrary*library,const char*a,const char*b);
/* Current-session OS play history; not serialized. */
PlzResult plz_entry_play_age(PlzLibrary*library,const char*identity,bool known,uint32_t minutes);
PlzResult plz_entry_record_launch(PlzLibrary*library,const char*identity);
PlzResult plz_folder_delete(PlzLibrary *library,uint32_t id);
/* Explicit atomic user move. Folder 0 returns eligible games to Home too. */
PlzResult plz_entries_move_to_folder(PlzLibrary*library,const char*const*identities,size_t count,uint32_t folder);
PlzResult plz_entry_folder(PlzLibrary *library,const char *path,uint32_t folder);
PlzResult plz_entry_favourite(PlzLibrary *library,const char *path,bool favourite);
const char *plz_entry_display_name(const PlzEntry*entry);
PlzResult plz_entry_alias(PlzLibrary*library,const char*identity,const char*alias);
/* Explicit game shortcut; never changes virtual folder or source files. */
PlzResult plz_entry_on_home(PlzLibrary*library,const char*identity,bool value);
PlzResult plz_entry_hidden(PlzLibrary *library,const char *path,bool hidden);
/* Only fixed library configuration files inside an existing, trusted
 * config directory are touched. No operation on discovered SD paths. */
typedef enum { PLZ_CONFIG_OK, PLZ_CONFIG_BACKUP, PLZ_CONFIG_MISSING,
               PLZ_CONFIG_INVALID, PLZ_CONFIG_IO, PLZ_CONFIG_CAPACITY,
               PLZ_CONFIG_NO_MEMORY } PlzConfigResult;
PlzConfigResult plz_library_save(const PlzLibrary *library,const char *config_dir);
PlzConfigResult plz_library_load(PlzLibrary *library,const char *config_dir);
#endif
