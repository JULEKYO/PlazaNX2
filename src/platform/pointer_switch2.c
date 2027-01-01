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
 PlzPointerDragEvent jd={0},ud={0},td={0};d->drag=(PlzPointerDragEvent){0};
 if(d->joy_ok){bool was=d->joy_engaged,old_held=!!(d->joy.buttons_cur&HidMouseButton_Left);padPointerUpdate(&d->joy,pad);bool engaged=d->joy.engaged,held=!!(d->joy.buttons_cur&HidMouseButton_Left);
  jd=(PlzPointerDragEvent){.source=PLZ_POINTER_JOYCON,.down=engaged&&held,.pressed=was&&engaged&&!old_held&&held,.released=was&&engaged&&old_held&&!held,.cancelled=was&&!engaged&&old_held,.moved=d->joy.delta_x||d->joy.delta_y,.x=clamp64(d->joy.x,d->width),.y=clamp64(d->joy.y,d->height)};
  if(engaged){u32 pressed=d->joy_engaged?padPointerGetButtonsDown(&d->joy):0;
   joy=(PlzPointerEvent){PLZ_POINTER_JOYCON,true,d->joy.delta_x||d->joy.delta_y,!!(pressed&HidMouseButton_Left),!!(pressed&HidMouseButton_Right),clamp64(d->joy.x,d->width),clamp64(d->joy.y,d->height),d->joy.wheel_delta_y};
  }
  d->joy_engaged=engaged;
 }
 HidMouseState m={0};
 if(hidGetMouseStates(&m,1)&&(m.attributes&HidMouseAttribute_IsConnected)){
  bool fresh=!d->usb_connected||m.sampling_number!=d->usb_sample;u32 pressed=fresh&&d->usb_connected?m.buttons&~d->usb_buttons:0;bool old_held=!!(d->usb_buttons&HidMouseButton_Left),held=!!(m.buttons&HidMouseButton_Left);
  if(fresh){d->usb_x=clamp64((int64_t)d->usb_x+m.delta_x,d->width);d->usb_y=clamp64((int64_t)d->usb_y+m.delta_y,d->height);}
  usb=(PlzPointerEvent){PLZ_POINTER_USB,true,fresh&&(m.delta_x||m.delta_y),!!(pressed&HidMouseButton_Left),!!(pressed&HidMouseButton_Right),d->usb_x,d->usb_y,fresh?m.wheel_delta_y:0};
  ud=(PlzPointerDragEvent){.source=PLZ_POINTER_USB,.down=held,.pressed=!!(pressed&HidMouseButton_Left),.released=fresh&&d->usb_connected&&old_held&&!held,.moved=fresh&&(m.delta_x||m.delta_y),.x=d->usb_x,.y=d->usb_y};
  d->usb_connected=true;d->usb_sample=m.sampling_number;d->usb_buttons=m.buttons;
 }else{if(d->usb_connected&&(d->usb_buttons&HidMouseButton_Left))ud=(PlzPointerDragEvent){.source=PLZ_POINTER_USB,.cancelled=true,.x=d->usb_x,.y=d->usb_y};d->usb_connected=false;d->usb_buttons=0;}
 if(d->touch_ok){HidTouchScreenState t={0};if(hidGetTouchScreenStates(&t,1)&&t.sampling_number!=d->touch_sample){
   d->touch_sample=t.sampling_number;
   if(t.count==1){
    const HidTouchState*p=&t.touches[0];int x=clamp64(p->x,d->width),y=clamp64(p->y,d->height);
    bool pressed=!d->touch_down;int old_x=d->touch_x,old_y=d->touch_y;
    if(pressed){d->touch_down=true;d->touch_cancel=false;d->start_x=x;d->start_y=y;}
    d->touch_x=x;d->touch_y=y;if(!d->touch_cancel)td=(PlzPointerDragEvent){.source=PLZ_POINTER_TOUCH,.down=true,.pressed=pressed,.moved=!pressed&&(x!=old_x||y!=old_y),.x=x,.y=y};
   }else if(t.count>1){if(d->touch_down&&!d->touch_cancel)td=(PlzPointerDragEvent){.source=PLZ_POINTER_TOUCH,.cancelled=true,.x=d->touch_x,.y=d->touch_y};d->touch_cancel=true;d->touch_down=true;}
   else if(d->touch_down){
    int dx=d->touch_x-d->start_x,dy=d->touch_y-d->start_y;
    bool swipe=dx>=80||dx<=-80;bool tap=!swipe&&dy<40&&dy>-40&&dx<40&&dx>-40;
    if(!d->touch_cancel){touch=(PlzPointerEvent){PLZ_POINTER_TOUCH,false,false,tap,false,d->touch_x,d->touch_y,swipe?(dx>0?1:-1):0};td=(PlzPointerDragEvent){.source=PLZ_POINTER_TOUCH,.released=true,.x=d->touch_x,.y=d->touch_y};}
    d->touch_down=false;d->touch_cancel=false;
   }
  }
  if(td.source==PLZ_POINTER_NONE&&d->touch_down&&!d->touch_cancel)td=(PlzPointerDragEvent){.source=PLZ_POINTER_TOUCH,.down=true,.x=d->touch_x,.y=d->touch_y};
 }
 /* Drag capture is independent from the old tap/swipe event. Once a pointer
    starts a held gesture, other sources cannot steal it. */
 if(d->drag_source==PLZ_POINTER_NONE){if(td.pressed)d->drag_source=PLZ_POINTER_TOUCH;else if(jd.pressed)d->drag_source=PLZ_POINTER_JOYCON;else if(ud.pressed)d->drag_source=PLZ_POINTER_USB;}
 if(d->drag_source!=PLZ_POINTER_NONE){d->drag=d->drag_source==PLZ_POINTER_TOUCH?td:d->drag_source==PLZ_POINTER_JOYCON?jd:ud;
  if(d->drag.source==PLZ_POINTER_NONE)d->drag=(PlzPointerDragEvent){.source=d->drag_source,.cancelled=true};
  if(d->drag.released||d->drag.cancelled)d->drag_source=PLZ_POINTER_NONE;
 }
 if(touch.left||touch.wheel)return touch;
 if(joy.moved||joy.left||joy.right||joy.wheel)return joy;
 if(usb.moved||usb.left||usb.right||usb.wheel)return usb;
 if(joy.active)return joy;
 if(usb.active)return usb;
 return e;
}
PlzPointerDragEvent plz_pointer_device_drag(const PlzPointerDevice*d){return d?d->drag:(PlzPointerDragEvent){0};}
void plz_pointer_device_close(PlzPointerDevice*d){if(!d)return;if(d->joy_ok)padPointerExit(&d->joy);memset(d,0,sizeof*d);}
