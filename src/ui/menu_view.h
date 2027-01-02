/* SPDX-License-Identifier: ISC */
#ifndef PLZ_MENU_VIEW_H
#define PLZ_MENU_VIEW_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define PLZ_VIEW_W 1280
#define PLZ_VIEW_H 720
#define PLZ_VIEW_TILES 24
typedef enum { PLZ_WII,PLZ_DS,PLZ_3DS,PLZ_WII_U,PLZ_SWITCH,PLZ_SWITCH_2,PLZ_STYLE_COUNT } PlzStyle;
typedef enum { PLZ_BG,PLZ_SURFACE,PLZ_TEXT,PLZ_ACCENT,PLZ_MUTED,PLZ_COLOR_COUNT } PlzColorSlot;
typedef struct { uint32_t color[PLZ_COLOR_COUNT]; uint32_t mask; } PlzCustomColors;
typedef struct { int x,y,w,h; } PlzRect;
typedef struct {bool enabled;unsigned cols,rows,gap,icon_scale,title_px,corner,border,ds3_cols,ds3_rows;PlzRect grid,info,status,actions;unsigned ds_cols,ds_rows;} PlzLayoutSpec;
typedef enum {PLZ_DOCK_LIBRARY,PLZ_DOCK_FOLDERS,PLZ_DOCK_THEMES,PLZ_DOCK_AUDIO,PLZ_DOCK_SETTINGS,PLZ_DOCK_GAMES,PLZ_DOCK_FAVOURITES,PLZ_DOCK_TOOLS,PLZ_DOCK_SEARCH,PLZ_DOCK_KAIHEN,PLZ_DOCK_PLAYER,PLZ_DOCK_EMULATORS,PLZ_DOCK_HISTORY,PLZ_DOCK_FILES,PLZ_DOCK_MONITOR,PLZ_DOCK_STORE,PLZ_DOCK_CONTROLLER,PLZ_DOCK_UPDATE_CENTER,PLZ_DOCK_ADDON_MANAGER,PLZ_DOCK_PC_CENTER,PLZ_DOCK_STEAM_LIBRARY} PlzDockAction;
typedef enum {PLZ_SYS_LIBRARY,PLZ_SYS_FOLDER,PLZ_SYS_THEME,PLZ_SYS_AUDIO,PLZ_SYS_SETTINGS,PLZ_SYS_GAMES,PLZ_SYS_FAVOURITE,PLZ_SYS_OPTIONS,PLZ_SYS_SEARCH,PLZ_SYS_NEW_FOLDER,PLZ_SYS_ACCESSIBILITY,PLZ_SYS_HIDDEN,PLZ_SYS_SHOW,PLZ_SYS_REFRESH,PLZ_SYS_SORT,PLZ_SYS_FILTER,PLZ_SYS_STORAGE,PLZ_SYS_PREVIOUS,PLZ_SYS_NEXT,PLZ_SYS_HELP,PLZ_SYS_EXIT,PLZ_SYS_FOLDER_OPEN,PLZ_SYS_OPEN,PLZ_SYS_STAR,PLZ_SYS_LAYOUT,PLZ_SYS_CONTROL,PLZ_SYS_CANCEL,PLZ_SYS_ICON_COUNT,PLZ_SYS_MUSEUM,PLZ_SYS_MONITOR,PLZ_SYS_STORE} PlzSystemIcon;
/* Museum, Monitor and Store are presentation-only; the existing serialized automatic-icon sentinel
 * PLZ_SYS_ICON_COUNT retains its value and all old custom icon IDs. */
#define PLZ_TOOLBAR_MAX 8u
#define PLZ_TOOLBAR_LABEL_CAP 96u
typedef struct {PlzRect rect;PlzSystemIcon icon;char label[PLZ_TOOLBAR_LABEL_CAP];bool available;} PlzToolbarVisual;
typedef struct {unsigned count;PlzToolbarVisual slot[PLZ_TOOLBAR_MAX];} PlzToolbarPresentation;
typedef enum {PLZ_SYS_NORMAL,PLZ_SYS_FOCUSED,PLZ_SYS_PRESSED,PLZ_SYS_DISABLED} PlzSystemIconState;
typedef enum {PLZ_PROGRESS_SCAN_NONE,PLZ_PROGRESS_SCAN_QUICK,PLZ_PROGRESS_SCAN_BACKGROUND,PLZ_PROGRESS_SCAN_FULL,PLZ_PROGRESS_SCAN_PARTIAL,PLZ_PROGRESS_SCAN_CAPPED} PlzProgressScan;
typedef struct {PlzProgressScan scan;uint64_t visited,candidates;bool repair,wallpaper,art_known;size_t ready,queued,loading,failed,not_requested;unsigned gpu_dropped,gpu_glyph_deferred;} PlzMenuProgress;
bool plz_menu_progress_visible(const PlzMenuProgress*);

typedef struct { PlzStyle style; unsigned cols,rows,capacity,visible,page,pages; size_t start,selected; PlzRect tiles[PLZ_VIEW_TILES],info,actions,grid,status; bool custom;unsigned icon_scale,title_px,corner,border;const uint8_t*background_rgba;unsigned background_w,background_h;bool dock_focus,original_grid,pointer_options_visible,pointer_options_active;unsigned dock_selected;const char*category,*notice,*page_hint_text,*search_hint_text,*footer_hint_text;
 /* Page controls share exact paint/hit geometry. Scroll layouts use column-
  * major 3DS slots or one-row carousel windows; entry indices remain contiguous. */
 const PlzToolbarPresentation*toolbar;const PlzMenuProgress*progress;
 size_t count;bool scrolling,column_major,ds_asymmetric;PlzRect page_prev,page_next,page_label,page_track,page_hint;
 unsigned text_pct,ui_pct,access_icon_pct,touch_pct;bool strong_outline,show_hints;
 unsigned motion_permille,scene_permille,feedback_permille,background_phase,toolbar_focus_permille;size_t feedback_slot;int motion_direction,motion_shift;bool animate_background,motion_window;
 } PlzMenuLayout;
typedef struct { const char *name; const char *kind; uint32_t icon_color; const char *symbol; bool favourite; const uint8_t *icon_rgba;unsigned icon_w,icon_h;unsigned folder_shape; } PlzVisualEntry;
typedef enum { PLZ_TEXT_LEFT,PLZ_TEXT_CENTER,PLZ_TEXT_RIGHT } PlzTextAlign;
/* Negative corner radius opts into edge-only antialiasing on production renderers. */
typedef struct {void (*rect)(void *ctx,PlzRect r,int radius,uint32_t color);void (*text)(void *ctx,PlzRect r,int font_px,uint32_t color,PlzTextAlign alignment,const char *label);void *ctx;void (*image)(void *ctx,PlzRect r,int radius,const uint8_t *rgba,unsigned w,unsigned h);} PlzPaint;
typedef enum { PLZ_CARD_BADGE_NONE,PLZ_CARD_BADGE_PRESENT,PLZ_CARD_BADGE_MISSING,PLZ_CARD_BADGE_UNKNOWN } PlzCardBadge;
void plz_folder_grid_paint(const PlzPaint*,PlzRect,uint32_t color,const char*name);
void plz_card_badge_paint(const PlzPaint*,PlzRect,PlzCardBadge);
#define PLZ_POLISHED_ART_SIDE 96u
#define PLZ_POLISHED_ART_COUNT 12u
#define PLZ_CONSOLE_ART_COUNT 16u
#define PLZ_IMMUTABLE_ART_COUNT (PLZ_POLISHED_ART_COUNT+PLZ_CONSOLE_ART_COUNT)
/* Console-family index follows atlas row-major order, category maps explicitly. */
const uint8_t*plz_console_icon_art(unsigned id);

/* Renderer identifies exact immutable builtin art by address and dimensions. */
int plz_polished_art_index(const uint8_t*,unsigned w,unsigned h);
void plz_system_icon_paint(const PlzPaint*p,PlzSystemIcon icon,PlzRect r,uint32_t color,uint32_t surface,PlzSystemIconState state);
const char *plz_style_name(PlzStyle style);
bool plz_custom_color_set(PlzCustomColors *colors,PlzColorSlot slot,const char *hex);
void plz_custom_color_clear(PlzCustomColors *colors,PlzColorSlot slot);
uint32_t plz_theme_color(PlzStyle style,const PlzCustomColors *colors,PlzColorSlot slot);
bool plz_layout_valid(const PlzLayoutSpec*spec);
void plz_layout_defaults(PlzLayoutSpec*spec);
void plz_layout_original_grid(PlzLayoutSpec*spec);
bool plz_layout_is_original_grid(const PlzLayoutSpec*spec);
unsigned plz_dock_count(PlzStyle style);
bool plz_dock_item(PlzStyle style,unsigned index,PlzRect*rect,PlzDockAction*action);
const char*plz_dock_name(PlzDockAction action);
bool plz_menu_layout_config(PlzStyle style,size_t count,size_t selected,const PlzLayoutSpec*spec,PlzMenuLayout*layout);
size_t plz_menu_move_config(PlzStyle style,size_t count,size_t selected,int dx,int dy,int page,const PlzLayoutSpec*spec);
bool plz_menu_layout(PlzStyle style,size_t count,size_t selected,PlzMenuLayout *layout);
size_t plz_menu_move(PlzStyle style,size_t count,size_t selected,int dx,int dy,int page);
void plz_menu_apply_accessibility(PlzMenuLayout*l,unsigned text_pct,unsigned ui_pct,unsigned icon_pct,unsigned touch_pct,bool strong_outline,bool show_hints);
void plz_menu_apply_motion(PlzMenuLayout*l,size_t previous_selected,uint64_t elapsed_ms,unsigned duration_ms,bool reduced_motion);
/* Frame-independent progress. No input blocking, no animation on reduced motion. */
unsigned plz_motion_progress(uint64_t elapsed_ms,unsigned duration_ms,bool reduced_motion);
void plz_menu_apply_scene_motion(PlzMenuLayout*l,uint64_t elapsed_ms,unsigned duration_ms,bool reduced_motion);
/* Fixed-hitbox toolbar focus transition. State is independent from layout
 * rebuilds, so art discovery does not restart a settled focus animation. */
typedef struct {bool active,settled;PlzStyle style;unsigned slot;uint64_t started_ms;} PlzToolbarFocusMotion;
void plz_menu_toolbar_focus_step(PlzToolbarFocusMotion*,PlzMenuLayout*,uint64_t now_ms,unsigned duration_ms,bool reduced);

void plz_menu_apply_feedback_motion(PlzMenuLayout*l,size_t slot,uint64_t elapsed_ms,unsigned duration_ms,bool reduced_motion);
void plz_menu_background_phase(PlzMenuLayout*l,uint64_t elapsed_ms,bool enabled);
/* Primary pointer options control, outside tile and toolbar hit regions. */
PlzRect plz_menu_options_bounds(const PlzMenuLayout*);
bool plz_menu_options_touch(const PlzMenuLayout*,int x,int y);
bool plz_menu_page_touch(const PlzMenuLayout*l,int x,int y,int viewport_w,int viewport_h,int*direction);
bool plz_menu_down_to_dock(const PlzMenuLayout*l);
bool plz_menu_enter_dock(const PlzMenuLayout*l,int dx,int dy);
unsigned plz_menu_dock_step(PlzStyle style,unsigned selected,int dx,int dy,bool*back_to_tiles);
PlzRect plz_menu_visual_tile_rect(const PlzMenuLayout *layout,unsigned local);
PlzRect plz_menu_progress_bounds(const PlzMenuLayout*);
/* Badge and up to four real miniature covers, bounded to the tile/icon. */
typedef struct {PlzRect badge,preview[4];} PlzFolderDecorations;
bool plz_menu_folder_decorations(const PlzMenuLayout*,unsigned local,size_t count,PlzFolderDecorations*);
bool plz_menu_touch(const PlzMenuLayout *layout,int x,int y,int viewport_w,int viewport_h,size_t *entry);
/* Actual frame-local icon/folder art for the floating virtual move tile. */
void plz_menu_drag_preview_paint(const PlzPaint*,PlzRect,const PlzVisualEntry*,PlzStyle,const PlzCustomColors*,unsigned lift_permille);
void plz_menu_paint_status(const PlzMenuLayout *layout,const PlzCustomColors *custom,const PlzVisualEntry *entries,size_t count,const PlzPaint *paint,const char*clock,const char*date,const char*battery);
void plz_menu_paint(const PlzMenuLayout *layout,const PlzCustomColors *custom,const PlzVisualEntry *entries,size_t count,const PlzPaint *paint);
#endif
