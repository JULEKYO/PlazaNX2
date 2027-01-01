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
typedef struct {bool enabled;unsigned cols,rows,gap,icon_scale,title_px,corner,border,ds3_cols,ds3_rows;PlzRect grid,info,status,actions;} PlzLayoutSpec;
typedef struct { PlzStyle style; unsigned cols,rows,capacity,visible,page,pages; size_t start,selected; PlzRect tiles[PLZ_VIEW_TILES],info,actions,grid,status; bool custom;unsigned icon_scale,title_px,corner,border;const uint8_t*background_rgba;unsigned background_w,background_h; } PlzMenuLayout;
typedef struct { const char *name; const char *kind; uint32_t icon_color; const char *symbol; bool favourite; const uint8_t *icon_rgba;unsigned icon_w,icon_h;unsigned folder_shape; } PlzVisualEntry;
typedef enum { PLZ_TEXT_LEFT,PLZ_TEXT_CENTER,PLZ_TEXT_RIGHT } PlzTextAlign;
typedef struct {void (*rect)(void *ctx,PlzRect r,int radius,uint32_t color);void (*text)(void *ctx,PlzRect r,int font_px,uint32_t color,PlzTextAlign alignment,const char *label);void *ctx;void (*image)(void *ctx,PlzRect r,int radius,const uint8_t *rgba,unsigned w,unsigned h);} PlzPaint;
const char *plz_style_name(PlzStyle style);
bool plz_custom_color_set(PlzCustomColors *colors,PlzColorSlot slot,const char *hex);
void plz_custom_color_clear(PlzCustomColors *colors,PlzColorSlot slot);
uint32_t plz_theme_color(PlzStyle style,const PlzCustomColors *colors,PlzColorSlot slot);
bool plz_layout_valid(const PlzLayoutSpec*spec);
void plz_layout_defaults(PlzLayoutSpec*spec);
bool plz_menu_layout_config(PlzStyle style,size_t count,size_t selected,const PlzLayoutSpec*spec,PlzMenuLayout*layout);
size_t plz_menu_move_config(PlzStyle style,size_t count,size_t selected,int dx,int dy,int page,const PlzLayoutSpec*spec);
bool plz_menu_layout(PlzStyle style,size_t count,size_t selected,PlzMenuLayout *layout);
size_t plz_menu_move(PlzStyle style,size_t count,size_t selected,int dx,int dy,int page);
bool plz_menu_touch(const PlzMenuLayout *layout,int x,int y,int viewport_w,int viewport_h,size_t *entry);
void plz_menu_paint_status(const PlzMenuLayout *layout,const PlzCustomColors *custom,const PlzVisualEntry *entries,size_t count,const PlzPaint *paint,const char*clock,const char*date,const char*battery);
void plz_menu_paint(const PlzMenuLayout *layout,const PlzCustomColors *custom,const PlzVisualEntry *entries,size_t count,const PlzPaint *paint);
#endif
