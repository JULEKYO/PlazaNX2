/* SPDX-License-Identifier: ISC */
#ifndef PLZ_HOME_TOOLBAR_H
#define PLZ_HOME_TOOLBAR_H
#include "menu_view.h"
#include "library.h"
#define PLZ_TOOLBAR_FILE "toolbar.v1"
typedef struct {bool app;PlzDockAction action;PlzSystemIcon icon;char identity[PLZ_PATH_CAP];} PlzToolbarSlot;
typedef struct {unsigned count;PlzToolbarSlot slot[PLZ_TOOLBAR_MAX];} PlzToolbarStyle;
typedef struct {PlzToolbarStyle styles[PLZ_STYLE_COUNT];} PlzHomeToolbar;
void plz_home_toolbar_defaults(PlzHomeToolbar*t);
void plz_home_toolbar_restore(PlzHomeToolbar*t,PlzStyle style);
unsigned plz_home_toolbar_capacity(PlzStyle style);
unsigned plz_home_toolbar_count(const PlzHomeToolbar*t,PlzStyle style);
bool plz_home_toolbar_item(const PlzHomeToolbar*t,PlzStyle style,unsigned index,PlzRect*r,const PlzToolbarSlot**slot);
/* Layout-aware exact stock/custom geometry; custom slots use the reserved
 * actions area only. Fit is geometry-only and safe on cached presentations. */
void plz_home_toolbar_fit(PlzToolbarPresentation*out,const PlzMenuLayout*layout);
int plz_home_toolbar_hit_layout(const PlzHomeToolbar*t,const PlzMenuLayout*layout,int x,int y);
unsigned plz_home_toolbar_step_layout(const PlzHomeToolbar*t,const PlzMenuLayout*layout,unsigned selected,int dx,int dy,bool*back);
int plz_home_toolbar_hit(const PlzHomeToolbar*t,PlzStyle style,int x,int y);
unsigned plz_home_toolbar_step(const PlzHomeToolbar*t,PlzStyle style,unsigned selected,int dx,int dy,bool*back);
typedef struct {PlzToolbarPresentation value;const PlzHomeToolbar*owner;const PlzLibrary*library;PlzStyle style;uint64_t revision;bool ready;} PlzToolbarCache;
/* Caller increments revision when the library or toolbar changes. Constant
   time on unchanged frames; first call must use a zeroed cache. */
const PlzToolbarPresentation*plz_home_toolbar_present_cached(const PlzHomeToolbar*t,PlzStyle style,const PlzLibrary*l,uint64_t revision,PlzToolbarCache*cache);
void plz_home_toolbar_present(const PlzHomeToolbar*t,PlzStyle style,const PlzLibrary*l,PlzToolbarPresentation*out);
PlzResult plz_home_toolbar_feature(PlzHomeToolbar*t,PlzStyle style,unsigned index,PlzDockAction action);
PlzResult plz_home_toolbar_app(PlzHomeToolbar*t,PlzStyle style,unsigned index,const PlzLibrary*l,const char*identity);
PlzResult plz_home_toolbar_remove(PlzHomeToolbar*t,PlzStyle style,unsigned index);
PlzResult plz_home_toolbar_move(PlzHomeToolbar*t,PlzStyle style,unsigned index,int direction);
PlzResult plz_home_toolbar_icon(PlzHomeToolbar*t,PlzStyle style,unsigned index,PlzSystemIcon icon);
PlzConfigResult plz_home_toolbar_load(PlzHomeToolbar*t,const char*config_dir);
PlzConfigResult plz_home_toolbar_save(const PlzHomeToolbar*t,const char*config_dir);
/* Modal editor: owns no source files and performs no launch. Root saves only
   when a command returns CHANGED. All edits are explicit. */
typedef enum {PLZ_TOOLBAR_CLOSED,PLZ_TOOLBAR_LIST,PLZ_TOOLBAR_ACTIONS,PLZ_TOOLBAR_FEATURE,PLZ_TOOLBAR_APPS,PLZ_TOOLBAR_ICONS,PLZ_TOOLBAR_RESTORE} PlzToolbarEditorStage;
typedef enum {PLZ_TOOLBAR_STAY,PLZ_TOOLBAR_CLOSE,PLZ_TOOLBAR_CHANGED} PlzToolbarOutcome;
typedef struct {PlzToolbarEditorStage stage;PlzStyle style;unsigned slot,selected;size_t app_row;PlzResult result;} PlzToolbarEditor;
void plz_toolbar_editor_open(PlzToolbarEditor*v,PlzStyle style);
PlzToolbarOutcome plz_toolbar_editor_command(PlzToolbarEditor*v,PlzHomeToolbar*t,const PlzLibrary*l,int dx,int dy,int page,bool accept,bool back);
PlzToolbarOutcome plz_toolbar_editor_touch(PlzToolbarEditor*v,PlzHomeToolbar*t,const PlzLibrary*l,int x,int y);
void plz_toolbar_editor_paint(const PlzToolbarEditor*v,const PlzHomeToolbar*t,const PlzLibrary*l,const PlzPaint*p,const PlzCustomColors*pal);
#endif
