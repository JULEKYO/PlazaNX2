/* SPDX-License-Identifier: ISC */
#ifndef PLZ_FILE_BROWSER_VIEW_H
#define PLZ_FILE_BROWSER_VIEW_H
#include "file_browser.h"
#include "menu_view.h"
typedef enum {PLZ_BROWSER_TOUCH_NONE,PLZ_BROWSER_TOUCH_SELECTED,PLZ_BROWSER_TOUCH_ACCEPT,PLZ_BROWSER_TOUCH_BACK,PLZ_BROWSER_TOUCH_REFRESH,PLZ_BROWSER_TOUCH_PREV,PLZ_BROWSER_TOUCH_NEXT} PlzBrowserTouch;
void plz_file_browser_paint_mode(const PlzFileBrowser*,const PlzPaint*,PlzStyle,const PlzCustomColors*,bool read_only_app);
void plz_file_browser_paint(const PlzFileBrowser*b,const PlzPaint*p,PlzStyle style,const PlzCustomColors*pal);
/* First tap selects a row; a tap on the already selected row returns ACCEPT.
 * Caller performs only the metadata-only folder/file action. */
PlzBrowserTouch plz_file_browser_touch(PlzFileBrowser*b,int x,int y);
PlzBrowserTouch plz_file_browser_touch_mode(PlzFileBrowser*b,int x,int y,bool read_only_app);
#endif
