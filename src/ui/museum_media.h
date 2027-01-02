/* SPDX-License-Identifier: ISC */
#ifndef PLZ_MUSEUM_MEDIA_H
#define PLZ_MUSEUM_MEDIA_H
#include "time_capsule.h"
#include "menu_view.h"
#define PLZ_MUSEUM_ARTICLE_LIMIT 8192u
#define PLZ_MUSEUM_PAGE_LINES 12u
#define PLZ_MUSEUM_MAX_PAGES 64u
#define PLZ_MUSEUM_LOCAL_SLOTS 3u
typedef enum {PLZ_MM_ARTICLE,PLZ_MM_GALLERY,PLZ_MM_VIDEO,PLZ_MM_TAB_COUNT} PlzMuseumTab;
typedef enum {PLZ_MM_UNOPENED,PLZ_MM_ORIGINAL,PLZ_MM_LOCAL,PLZ_MM_MISSING,PLZ_MM_INVALID} PlzMuseumImageState;
typedef enum {PLZ_MM_PREVIOUS_TAB,PLZ_MM_NEXT_TAB,PLZ_MM_PREVIOUS,PLZ_MM_NEXT,
 PLZ_MM_ZOOM_IN,PLZ_MM_ZOOM_OUT,PLZ_MM_PAN_LEFT,PLZ_MM_PAN_RIGHT,
 PLZ_MM_PAN_UP,PLZ_MM_PAN_DOWN,PLZ_MM_RESET,PLZ_MM_SELECT,PLZ_MM_BACK} PlzMuseumCommand;
typedef void (*PlzMuseumImageObserve)(void*,const uint8_t*,unsigned,unsigned,bool);
typedef struct{
 PlzMuseumImageObserve observer;void*observer_ctx;
 bool active,full_article;
 const PlzHistoryEntry*entry;
 const char*article;
 size_t offsets[PLZ_MUSEUM_MAX_PAGES],page_count,page;
 PlzMuseumTab tab;
 unsigned slot,zoom,pan_x,pan_y;
 PlzMuseumImageState image_state;
 char root[160],filename[80];
 uint8_t*image,*crop;
 unsigned image_w,image_h,crop_w,crop_h;
} PlzMuseumMedia;
/* Open empty, previously closed state. No file read until Gallery selected. */
bool plz_museum_media_open(PlzMuseumMedia*,const PlzHistoryEntry*,const char*root);
void plz_museum_media_close(PlzMuseumMedia*);
/* Configure on Article tab before opening Gallery. Publish immutable pixels
 * once; forget before releasing/replacing so a GPU texture cannot go stale. */
void plz_museum_media_observer(PlzMuseumMedia*,PlzMuseumImageObserve,void*);
/* true while viewer remains open */
bool plz_museum_media_command(PlzMuseumMedia*,PlzMuseumCommand);
bool plz_museum_media_touch(PlzMuseumMedia*,int,int);
void plz_museum_media_paint(const PlzMuseumMedia*,const PlzPaint*,PlzStyle,const PlzCustomColors*);
#endif
