/* SPDX-License-Identifier: ISC */
#ifndef PLZ_POINTER_SWITCH2_H
#define PLZ_POINTER_SWITCH2_H
#include <switch.h>
#include "pointer_input.h"
typedef struct {PadPointer joy;bool joy_ok,joy_engaged,usb_connected,touch_ok,touch_down,touch_cancel;uint64_t usb_sample,touch_sample;uint32_t usb_buttons;int width,height,usb_x,usb_y,touch_x,touch_y,start_x,start_y;PlzPointerSource drag_source;PlzPointerDragEvent drag;} PlzPointerDevice;
void plz_pointer_device_open(PlzPointerDevice*d,int width,int height);
PlzPointerEvent plz_pointer_device_poll(PlzPointerDevice*d,const PadState*pad);
PlzPointerDragEvent plz_pointer_device_drag(const PlzPointerDevice*d);
void plz_pointer_device_close(PlzPointerDevice*d);
#endif
