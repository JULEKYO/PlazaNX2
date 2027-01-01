/* SPDX-License-Identifier: ISC */
#ifndef PLZ_STREAM_VIEW_H
#define PLZ_STREAM_VIEW_H
#include "stream_worker.h"
#include "menu_view.h"
typedef struct {size_t selected;bool confirming,verifying;uint64_t generation;} PlzStreamView;
typedef enum {PLZ_STREAM_ACT_NONE,PLZ_STREAM_ACT_REFRESH,PLZ_STREAM_ACT_CONFIRM,
 PLZ_STREAM_ACT_CANCEL_VERIFY,PLZ_STREAM_ACT_BACK} PlzStreamActionKind;
typedef struct {PlzStreamActionKind kind;size_t index;uint64_t generation;} PlzStreamAction;
void plz_stream_view_open(PlzStreamView*);
PlzStreamAction plz_stream_view_key(PlzStreamView*,const PlzStreamSnapshot*,int dy,bool accept,bool back,bool refresh);
PlzStreamAction plz_stream_view_touch(PlzStreamView*,const PlzStreamSnapshot*,int x,int y);
void plz_stream_view_paint(const PlzStreamView*,const PlzStreamSnapshot*,const PlzPaint*,PlzStyle,const PlzCustomColors*,const char*notice);
#endif
