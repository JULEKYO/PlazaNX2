/* SPDX-License-Identifier: ISC */
#ifndef PLZ_POINTER_INPUT_H
#define PLZ_POINTER_INPUT_H
#include "menu_view.h"
typedef enum {PLZ_POINTER_NONE,PLZ_POINTER_USB,PLZ_POINTER_JOYCON,PLZ_POINTER_TOUCH} PlzPointerSource;
typedef struct {PlzPointerSource source;bool active,moved,left,right;int x,y,wheel;} PlzPointerEvent;
/* Independent held-pointer stream for explicit edit modes. Legacy click/tap
 * events remain unchanged; disconnect/multitouch cancel a capture. */
typedef struct {PlzPointerSource source;bool down,pressed,released,cancelled,moved;int x,y;} PlzPointerDragEvent;
typedef struct {bool pending;size_t last;uint64_t time_ms;PlzPointerSource source;} PlzPointerClick;
typedef struct {bool hit,activate,context;size_t index;int page;} PlzPointerAction;
bool plz_pointer_map(int x,int y,int w,int h,int*lx,int*ly);
PlzPointerAction plz_pointer_action(PlzPointerClick*c,const PlzMenuLayout*l,const PlzPointerEvent*e,int width,int height,int band,uint64_t time_ms);
void plz_pointer_reset(PlzPointerClick*c);
void plz_pointer_feedback_paint(const PlzPaint*,const PlzMenuLayout*,size_t slot,int x,int y,bool down,uint32_t accent);
#endif
