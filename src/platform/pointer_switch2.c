/* SPDX-License-Identifier: ISC */
#include "pointer_switch2.h"
#include <string.h>
#include <stdint.h>
static int clamp64(int64_t v,int max){return v<0?0:v>=max?max-1:(int)v;}
void plz_pointer_device_open(PlzPointerDevice*d,int w,int h){
 if(!d)return;
 memset(d,0,sizeof*d);if(w<=0||h<=0)return;
 d->width=w;d->height=h;d->usb_x=w/2;d->usb_y=h/2;
 hidInitializeMouse();
 d->joy_ok=R_SUCCEEDED(padPointerInitialize(&d->joy,w,h));
 d->touch_ok=R_SUCCEEDED(hidSetTouchScreenOutputRanges(w,h));
 if(d->touch_ok)hidInitializeTouchScreen();
}
PlzPointerEvent plz_pointer_device_poll(PlzPointerDevice*d,const PadState*pad){
 PlzPointerEvent e={0},joy={0},usb={0},touch={0};if(!d||!pad||d->width<=0||d->height<=0)return e;
 if(d->joy_ok){padPointerUpdate(&d->joy,pad);bool engaged=d->joy.engaged;
  if(engaged){u32 pressed=d->joy_engaged?padPointerGetButtonsDown(&d->joy):0;
   joy=(PlzPointerEvent){PLZ_POINTER_JOYCON,true,d->joy.delta_x||d->joy.delta_y,!!(pressed&HidMouseButton_Left),!!(pressed&HidMouseButton_Right),clamp64(d->joy.x,d->width),clamp64(d->joy.y,d->height),d->joy.wheel_delta_y};
  }
  d->joy_engaged=engaged;
 }
 HidMouseState m={0};
 if(hidGetMouseStates(&m,1)&&(m.attributes&HidMouseAttribute_IsConnected)){
  bool fresh=!d->usb_connected||m.sampling_number!=d->usb_sample;u32 pressed=fresh&&d->usb_connected?m.buttons&~d->usb_buttons:0;
  if(fresh){d->usb_x=clamp64((int64_t)d->usb_x+m.delta_x,d->width);d->usb_y=clamp64((int64_t)d->usb_y+m.delta_y,d->height);}
  usb=(PlzPointerEvent){PLZ_POINTER_USB,true,fresh&&(m.delta_x||m.delta_y),!!(pressed&HidMouseButton_Left),!!(pressed&HidMouseButton_Right),d->usb_x,d->usb_y,fresh?m.wheel_delta_y:0};
  d->usb_connected=true;d->usb_sample=m.sampling_number;d->usb_buttons=m.buttons;
 }else{d->usb_connected=false;d->usb_buttons=0;}
 if(d->touch_ok){HidTouchScreenState t={0};if(hidGetTouchScreenStates(&t,1)&&t.sampling_number!=d->touch_sample){
   d->touch_sample=t.sampling_number;
   if(t.count==1){
    const HidTouchState*p=&t.touches[0];int x=clamp64(p->x,d->width),y=clamp64(p->y,d->height);
    if(!d->touch_down){d->touch_down=true;d->touch_cancel=false;d->start_x=x;d->start_y=y;}
    d->touch_x=x;d->touch_y=y;
   }else if(t.count>1){d->touch_cancel=true;d->touch_down=true;}
   else if(d->touch_down){
    int dx=d->touch_x-d->start_x,dy=d->touch_y-d->start_y;
    bool swipe=dx>=80||dx<=-80;bool tap=!swipe&&dy<40&&dy>-40&&dx<40&&dx>-40;
    if(!d->touch_cancel)touch=(PlzPointerEvent){PLZ_POINTER_TOUCH,false,false,tap,false,d->touch_x,d->touch_y,swipe?(dx>0?1:-1):0};
    d->touch_down=false;d->touch_cancel=false;
   }
  }}
 if(touch.left||touch.wheel)return touch;
 if(joy.moved||joy.left||joy.right||joy.wheel)return joy;
 if(usb.moved||usb.left||usb.right||usb.wheel)return usb;
 if(joy.active)return joy;
 if(usb.active)return usb;
 return e;
}
void plz_pointer_device_close(PlzPointerDevice*d){if(!d)return;if(d->joy_ok)padPointerExit(&d->joy);memset(d,0,sizeof*d);}
