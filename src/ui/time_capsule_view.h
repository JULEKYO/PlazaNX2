/* SPDX-License-Identifier: ISC */
#ifndef PLZ_TIME_CAPSULE_VIEW_H
#define PLZ_TIME_CAPSULE_VIEW_H
#include "time_capsule.h"
#include "menu_view.h"
#define PLZ_HISTORY_VIEW_ROWS 5u
#define PLZ_HISTORY_ROOMS 4u /* room==ROOMS denotes the whole archive */
typedef struct{
    bool active,source_details,entrance;
    unsigned room,entrance_focus,visited_rooms;
    PlzHistoryFilter filter;
    PlzHistoryResults results;
    size_t selected,month_index,month_count;
    unsigned months[PLZ_HISTORY_MONTH_MAX];
} PlzHistoryView;
typedef enum {PLZ_HVIEW_STAY,PLZ_HVIEW_CLOSE} PlzHistoryViewResult;
typedef enum {PLZ_HVIEW_UP,PLZ_HVIEW_DOWN,PLZ_HVIEW_PAGE_PREV,PLZ_HVIEW_PAGE_NEXT,
 PLZ_HVIEW_SOURCE_PREV,PLZ_HVIEW_SOURCE_NEXT,PLZ_HVIEW_PLATFORM_NEXT,
 PLZ_HVIEW_MONTH_PREV,PLZ_HVIEW_MONTH_NEXT,PLZ_HVIEW_ORDER_TOGGLE,
 PLZ_HVIEW_ACCEPT,PLZ_HVIEW_BACK,PLZ_HVIEW_RESET} PlzHistoryViewCommand;
bool plz_history_view_open(PlzHistoryView*);
const PlzHistoryEntry*plz_history_view_selected(const PlzHistoryView*);
PlzHistoryViewResult plz_history_view_command(PlzHistoryView*,PlzHistoryViewCommand);
PlzHistoryViewResult plz_history_view_touch(PlzHistoryView*,int,int);
void plz_history_view_paint(const PlzHistoryView*,const PlzPaint*,PlzStyle,const PlzCustomColors*);
/* Wrap ASCII descriptions at word breaks; long source URLs split exactly.
 * The input is not modified and every non-separator character is retained. */
size_t plz_history_wrap(const char*,size_t max_columns,char out[][64],size_t line_capacity,bool word_wrap);
#endif
