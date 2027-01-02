/* SPDX-License-Identifier: ISC */
#ifndef PLZ_ROM_VIEW_H
#define PLZ_ROM_VIEW_H
#include "rom_catalog.h"
#include "menu_view.h"
typedef struct PlzRomView PlzRomView;
typedef enum { PLZ_ROM_VIEW_NONE, PLZ_ROM_VIEW_CHANGED, PLZ_ROM_VIEW_BACK,
    PLZ_ROM_VIEW_SEARCH, PLZ_ROM_VIEW_REFRESH, PLZ_ROM_VIEW_ENTRY, PLZ_ROM_VIEW_ASSOCIATE,
    PLZ_ROM_VIEW_SAVE_REQUIRED, PLZ_ROM_VIEW_CONSOLE_SAVE_REQUIRED } PlzRomViewAction;
typedef enum { PLZ_ROM_VIEW_UP,PLZ_ROM_VIEW_DOWN,PLZ_ROM_VIEW_PAGE_PREV,
    PLZ_ROM_VIEW_PAGE_NEXT,PLZ_ROM_VIEW_OPEN,PLZ_ROM_VIEW_CANCEL,PLZ_ROM_VIEW_FIND,
    PLZ_ROM_VIEW_FAVOURITE,PLZ_ROM_VIEW_PIN,PLZ_ROM_VIEW_LINK,PLZ_ROM_VIEW_RESCAN,
    PLZ_ROM_VIEW_LEFT,PLZ_ROM_VIEW_RIGHT,PLZ_ROM_VIEW_LAYOUT,PLZ_ROM_VIEW_SORT } PlzRomViewCommand;
PlzRomView *plz_rom_view_new(PlzRomCatalog*,PlzRomPreferences*);
void plz_rom_view_free(PlzRomView*);
/* Catalog and preferences borrowed; sync when new scan results are committed.
 * No disk I/O or scanning in paint/selection. */
bool plz_rom_view_sync(PlzRomView*,PlzRomScanState);
bool plz_rom_view_rebind(PlzRomView*,PlzRomCatalog*,PlzRomPreferences*,PlzRomScanState);
void plz_rom_view_progress(PlzRomView*,PlzRomScanState,PlzRomStats);
void plz_rom_view_notice(PlzRomView*,const char*);
bool plz_rom_view_query(PlzRomView*,const char*);
PlzRomViewAction plz_rom_view_command(PlzRomView*,PlzRomViewCommand);
PlzRomViewAction plz_rom_view_touch(PlzRomView*,int,int);
void plz_rom_view_show_apps(PlzRomView*);
PlzRomSystem plz_rom_view_console_focus(const PlzRomView*);
PlzRomSystem plz_rom_view_remembered_console(const PlzRomView*);
bool plz_rom_view_console_pinned(const PlzRomView*,PlzRomSystem);
bool plz_rom_view_focus(PlzRomView*,const char*id);
const PlzRomEntry *plz_rom_view_selected(const PlzRomView*);
size_t plz_rom_view_count(const PlzRomView*);
size_t plz_rom_view_index(const PlzRomView*);
bool plz_rom_view_grid(const PlzRomView*);
bool plz_rom_view_alphabetical(const PlzRomView*);
void plz_rom_view_paint(const PlzRomView*,const PlzPaint*,PlzStyle,const PlzCustomColors*);
#endif
