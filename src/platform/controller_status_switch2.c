/* SPDX-License-Identifier: ISC */
#include "controller_status_switch2.h"
#include <switch.h>
#include <string.h>

static PlzControllerStyle style(u32 bits){
 switch(bits){
 case HidNpadStyleTag_NpadFullKey:return PLZ_CTRL_FULL;
 case HidNpadStyleTag_NpadHandheld:return PLZ_CTRL_HANDHELD;
 case HidNpadStyleTag_NpadJoyDual:return PLZ_CTRL_DUAL;
 case HidNpadStyleTag_NpadJoyLeft:return PLZ_CTRL_LEFT;
 case HidNpadStyleTag_NpadJoyRight:return PLZ_CTRL_RIGHT;
 case HidNpadStyleTag_NpadGc:return PLZ_CTRL_GC;
 case HidNpadStyleTag_NpadSystemExt:return PLZ_CTRL_EXTERNAL;
 case HidNpadStyleTag_NpadSystem:return PLZ_CTRL_GENERIC;
 default:return PLZ_CTRL_UNKNOWN;
 }
}
static bool read_state(HidNpadIdType id,PlzControllerStyle type,HidNpadCommonState*out){
 HidNpadCommonState state={0};size_t n=0;
 switch(type){
 case PLZ_CTRL_FULL:n=hidGetNpadStatesFullKey(id,&state,1);break;
 case PLZ_CTRL_HANDHELD:n=hidGetNpadStatesHandheld(id,&state,1);break;
 case PLZ_CTRL_DUAL:n=hidGetNpadStatesJoyDual(id,&state,1);break;
 case PLZ_CTRL_LEFT:n=hidGetNpadStatesJoyLeft(id,&state,1);break;
 case PLZ_CTRL_RIGHT:n=hidGetNpadStatesJoyRight(id,&state,1);break;
 case PLZ_CTRL_EXTERNAL:n=hidGetNpadStatesSystemExt(id,&state,1);break;
 case PLZ_CTRL_GENERIC:n=hidGetNpadStatesSystem(id,&state,1);break;
 case PLZ_CTRL_GC:{HidNpadGcState gc={0};n=hidGetNpadStatesGc(id,&gc,1);state.attributes=gc.attributes;state.buttons=gc.buttons;state.sampling_number=gc.sampling_number;state.analog_stick_l=gc.analog_stick_l;state.analog_stick_r=gc.analog_stick_r;break;}
 default:return false;
 }
 if(n!=1)return false;
 *out=state;return true;
}
static bool read_attributes(HidNpadIdType id,PlzControllerStyle type,u32*out){HidNpadCommonState state={0};if(!read_state(id,type,&state))return false;*out=state.attributes;return true;}
void plz_controller_input_read(PlzControllerInput*out,unsigned slot){
 if(!out)return;
 memset(out,0,sizeof *out);if(slot>=PLZ_CONTROLLER_SLOTS||!hidGetSharedmemAddr())return;
 HidNpadIdType id=slot==8?HidNpadIdType_Handheld:(HidNpadIdType)(HidNpadIdType_No1+slot);
 u32 before=hidGetNpadStyleSet(id);PlzControllerStyle st=style(before);
 if(!before&&slot==8)st=PLZ_CTRL_HANDHELD;
 if(!before&&slot!=8)return;
 HidNpadCommonState a={0};
 if(!read_state(id,st,&a)||!(a.attributes&HidNpadAttribute_IsConnected)||hidGetNpadStyleSet(id)!=before)return;
 out->available=true;out->style=st;out->sample_number=a.sampling_number;out->buttons=a.buttons;
 /* Generic SDK samples have synthetic zero axes; a single Joy only exposes
  * its own stick. Split/handheld flags must explicitly report that side. */
 out->left_known=st==PLZ_CTRL_FULL||st==PLZ_CTRL_GC||st==PLZ_CTRL_LEFT||((st==PLZ_CTRL_DUAL||st==PLZ_CTRL_HANDHELD)&&(a.attributes&HidNpadAttribute_IsLeftConnected));
 out->right_known=st==PLZ_CTRL_FULL||st==PLZ_CTRL_GC||st==PLZ_CTRL_RIGHT||((st==PLZ_CTRL_DUAL||st==PLZ_CTRL_HANDHELD)&&(a.attributes&HidNpadAttribute_IsRightConnected));
 if(out->left_known){out->lx=a.analog_stick_l.x;out->ly=a.analog_stick_l.y;}
 if(out->right_known){out->rx=a.analog_stick_r.x;out->ry=a.analog_stick_r.y;}
}
static PlzControllerPower power(HidPowerInfo p){
 /* No Result from SDK; zero-filled unknown is indistinguishable from an
  * unpowered level-zero peripheral. Prefer unavailable over invented charge. */
 bool known=p.battery_level<=4&&(p.battery_level||p.is_powered||p.is_charging);
 return (PlzControllerPower){known,known&&p.is_charging,known?p.battery_level:0};
}
static PlzControllerSlot read_slot(HidNpadIdType id){
 PlzControllerSlot s={0};u32 before=hidGetNpadStyleSet(id);s.style_bits=before;s.style=style(before);
 /* The standard SDK pad wrapper reads handheld state even without its style
  * bit. A positive handheld state is an observation, not an inferred device. */
 if(!before&&id==HidNpadIdType_Handheld)s.style=PLZ_CTRL_HANDHELD;
 if(!before&&id!=HidNpadIdType_Handheld)return s;
 u32 attrs=0;
 if(!read_attributes(id,s.style,&attrs)){s.state=before?PLZ_CTRL_NO_SAMPLE:PLZ_CTRL_UNREPORTED;return s;}
 if(!(attrs&HidNpadAttribute_IsConnected)){s.state=before?PLZ_CTRL_DISCONNECTED:PLZ_CTRL_UNREPORTED;return s;}
 s.state=PLZ_CTRL_CONNECTED;s.wired=(attrs&HidNpadAttribute_IsWired)!=0;
 s.left_connected=(attrs&HidNpadAttribute_IsLeftConnected)!=0;s.right_connected=(attrs&HidNpadAttribute_IsRightConnected)!=0;
 s.left_wired=s.left_connected&&(attrs&HidNpadAttribute_IsLeftWired);s.right_wired=s.right_connected&&(attrs&HidNpadAttribute_IsRightWired);
 if(s.style==PLZ_CTRL_DUAL||s.style==PLZ_CTRL_HANDHELD){
  HidPowerInfo l={0},r={0};if(s.left_connected||s.right_connected){hidGetNpadPowerInfoSplit(id,&l,&r);if(s.left_connected)s.left=power(l);if(s.right_connected)s.right=power(r);}
 }else if(s.style==PLZ_CTRL_FULL||s.style==PLZ_CTRL_LEFT||s.style==PLZ_CTRL_RIGHT){HidPowerInfo p={0};hidGetNpadPowerInfoSingle(id,&p);s.main=power(p);}
 /* Style or connectivity change during independent SDK reads invalidates this
  * result, rather than pairing a cached battery with a newly attached pad. */
 u32 after_attrs=0;if(hidGetNpadStyleSet(id)!=before||!read_attributes(id,s.style,&after_attrs)||after_attrs!=attrs){s=(PlzControllerSlot){.state=PLZ_CTRL_CHANGED};}
 return s;
}
void plz_controller_status_tick(PlzControllerStatus*s,uint64_t now_ns,bool refresh){
 if(!s)return;
 if(!refresh&&s->polled&&now_ns>=s->last_ns&&now_ns-s->last_ns<PLZ_CONTROLLER_POLL_NS)return;
 memset(s,0,sizeof*s);s->polled=true;s->last_ns=now_ns;
 if(!hidGetSharedmemAddr())return;
 s->available=true;for(unsigned i=0;i<PLZ_CONTROLLER_SLOTS;i++)s->slot[i]=read_slot(i==8?HidNpadIdType_Handheld:(HidNpadIdType)(HidNpadIdType_No1+i));
}
const char*plz_controller_style_name(PlzControllerStyle s){
 switch(s){case PLZ_CTRL_FULL:return "Full controller style";case PLZ_CTRL_HANDHELD:return "Handheld style";case PLZ_CTRL_DUAL:return "Dual Joy style";case PLZ_CTRL_LEFT:return "Left Joy style";case PLZ_CTRL_RIGHT:return "Right Joy style";case PLZ_CTRL_GC:return "GameCube style";case PLZ_CTRL_EXTERNAL:return "External style";case PLZ_CTRL_GENERIC:return "Generic style";default:return "Unknown style";}
}
const char*plz_controller_state_name(PlzControllerState s){
 switch(s){case PLZ_CTRL_CONNECTED:return "Connected";case PLZ_CTRL_DISCONNECTED:return "Disconnected sample";case PLZ_CTRL_NO_SAMPLE:return "Style reported; no sample";case PLZ_CTRL_CHANGED:return "Changing; wait for refresh";default:return "Not reported to Plaza";}
}
