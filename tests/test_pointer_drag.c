/* SPDX-License-Identifier: ISC
 * Native pointer binding recording test, not physical hardware. */
#include "pointer_switch2.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static unsigned sample;static int touch_count,touch_x,touch_y;static bool usb,joy;static unsigned usb_buttons,joy_buttons;
Result padPointerInitialize(PadPointer*p,s32 w,s32 h){(void)w;(void)h;memset(p,0,sizeof*p);return 0;}
void padPointerUpdate(PadPointer*p,const PadState*pad){(void)pad;p->buttons_old=p->buttons_cur;p->buttons_cur=joy_buttons;p->engaged=joy;p->active=joy;p->x=500;p->y=300;}
u32 padPointerGetButtonsDown(const PadPointer*p){return p->buttons_cur&~p->buttons_old;}
void padPointerExit(PadPointer*p){(void)p;}
void hidInitializeMouse(void){}size_t hidGetMouseStates(HidMouseState*m,size_t n){assert(n==1);memset(m,0,sizeof*m);m->sampling_number=sample;m->attributes=usb?HidMouseAttribute_IsConnected:0;m->buttons=usb_buttons;return 1;}
Result hidSetTouchScreenOutputRanges(s32 w,s32 h){(void)w;(void)h;return 0;}
void hidInitializeTouchScreen(void){}size_t hidGetTouchScreenStates(HidTouchScreenState*t,size_t n){assert(n==1);memset(t,0,sizeof*t);t->sampling_number=sample;t->count=touch_count;t->touches[0].x=touch_x;t->touches[0].y=touch_y;return 1;}
static PlzPointerEvent poll(PlzPointerDevice*d,bool fresh){if(fresh)sample++;PadState p={0};return plz_pointer_device_poll(d,&p);}
int main(void){
 PlzPointerDevice d;plz_pointer_device_open(&d,1280,720);poll(&d,true);assert(!plz_pointer_device_drag(&d).down);
 touch_count=1;touch_x=200;touch_y=300;PlzPointerEvent old=poll(&d,true);PlzPointerDragEvent e=plz_pointer_device_drag(&d);assert(e.source==PLZ_POINTER_TOUCH&&e.pressed&&e.down&&!e.released&&!old.left);
 poll(&d,false);e=plz_pointer_device_drag(&d);assert(e.down&&!e.pressed&&!e.released&&e.x==200);
 touch_x=400;poll(&d,true);e=plz_pointer_device_drag(&d);assert(e.down&&e.moved&&e.x==400);
 touch_count=0;old=poll(&d,true);e=plz_pointer_device_drag(&d);assert(e.released&&!e.down&&e.x==400&&old.wheel==1); /* old swipe preserved */
 touch_count=1;poll(&d,true);assert(plz_pointer_device_drag(&d).pressed);touch_count=2;poll(&d,true);assert(plz_pointer_device_drag(&d).cancelled);touch_count=1;poll(&d,true);assert(plz_pointer_device_drag(&d).source==PLZ_POINTER_NONE);touch_count=0;old=poll(&d,true);assert(!old.left&&!old.wheel);
 /* Connecting with a held button must not produce a new drag. */
 usb=true;usb_buttons=HidMouseButton_Left;poll(&d,true);assert(plz_pointer_device_drag(&d).source==PLZ_POINTER_NONE);usb_buttons=0;poll(&d,true);usb_buttons=HidMouseButton_Left;old=poll(&d,true);assert(old.left&&plz_pointer_device_drag(&d).pressed);poll(&d,false);assert(plz_pointer_device_drag(&d).down&&!plz_pointer_device_drag(&d).pressed);
 /* Competing touch cannot steal USB capture. */
 touch_count=1;poll(&d,true);assert(plz_pointer_device_drag(&d).source==PLZ_POINTER_USB);usb_buttons=0;poll(&d,true);assert(plz_pointer_device_drag(&d).released&&plz_pointer_device_drag(&d).source==PLZ_POINTER_USB);touch_count=0;poll(&d,true);assert(plz_pointer_device_drag(&d).source==PLZ_POINTER_NONE);
 usb_buttons=HidMouseButton_Left;poll(&d,true);assert(plz_pointer_device_drag(&d).pressed);usb=false;poll(&d,true);assert(plz_pointer_device_drag(&d).cancelled);
 joy=true;joy_buttons=0;poll(&d,true);joy_buttons=HidMouseButton_Left;old=poll(&d,true);assert(old.left&&plz_pointer_device_drag(&d).pressed&&plz_pointer_device_drag(&d).source==PLZ_POINTER_JOYCON);poll(&d,true);assert(plz_pointer_device_drag(&d).down&&!plz_pointer_device_drag(&d).pressed);joy_buttons=0;poll(&d,true);assert(plz_pointer_device_drag(&d).released);joy_buttons=HidMouseButton_Left;poll(&d,true);joy=false;poll(&d,true);assert(plz_pointer_device_drag(&d).cancelled);
 plz_pointer_device_close(&d);assert(plz_pointer_device_drag(&d).source==PLZ_POINTER_NONE);
 puts("PASS native recording touch hold/release/multitouch cancel, legacy swipe, USB/Joy-Con held capture, disconnect and no source stealing");
}
