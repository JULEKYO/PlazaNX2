/* SPDX-License-Identifier: ISC */
#include "controller_status_switch2.h"
#include "controller_status_view.h"
#include <switch.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
static bool available=true,change_style=false;
static unsigned query,main_power,split_power,colors,rows;
static u32 styles[9],attrs[9];static bool samples[9];static HidPowerInfo powers[9],lefts[9],rights[9];
static unsigned index_of(HidNpadIdType id){unsigned i=id==HidNpadIdType_Handheld?8u:(unsigned)id;assert(i<9);return i;}
void*hidGetSharedmemAddr(void){return available?styles:NULL;}
u32 hidGetNpadStyleSet(HidNpadIdType id){query++;unsigned i=index_of(id);return styles[i];}
static size_t read(HidNpadIdType id,HidNpadCommonState*s,size_t n){assert(n==1);unsigned i=index_of(id);s->attributes=attrs[i];s->buttons=HidNpadButton_A|HidNpadButton_B;s->sampling_number=42;s->analog_stick_l=(HidAnalogStickState){-12000,5000};s->analog_stick_r=(HidAnalogStickState){300,22000};return samples[i]?1:0;}
#define READER(name) size_t name(HidNpadIdType id,HidNpadCommonState*s,size_t n){return read(id,s,n);}
READER(hidGetNpadStatesFullKey) READER(hidGetNpadStatesHandheld) READER(hidGetNpadStatesJoyDual) READER(hidGetNpadStatesJoyLeft) READER(hidGetNpadStatesJoyRight) READER(hidGetNpadStatesSystemExt) READER(hidGetNpadStatesSystem)
size_t hidGetNpadStatesGc(HidNpadIdType id,HidNpadGcState*s,size_t n){HidNpadCommonState c={0};size_t result=read(id,&c,n);s->attributes=c.attributes;s->buttons=c.buttons;s->sampling_number=c.sampling_number;s->analog_stick_l=c.analog_stick_l;s->analog_stick_r=c.analog_stick_r;return result;}
void hidGetNpadPowerInfoSingle(HidNpadIdType id,HidPowerInfo*s){unsigned i=index_of(id);main_power++;*s=powers[i];if(change_style&&i==0)styles[i]=HidNpadStyleTag_NpadJoyRight;}
void hidGetNpadPowerInfoSplit(HidNpadIdType id,HidPowerInfo*l,HidPowerInfo*r){unsigned i=index_of(id);split_power++;*l=lefts[i];*r=rights[i];}
uint32_t plz_theme_color(PlzStyle st,const PlzCustomColors*p,PlzColorSlot sl){(void)st;(void)p;return (uint32_t)sl;}
static void check_rect(PlzRect r){assert(r.x>=0&&r.y>=0&&r.w>0&&r.h>0&&r.x+r.w<=1280&&r.y+r.h<=720);}
static void rect(void*x,PlzRect r,int radius,uint32_t color){(void)x;(void)radius;(void)color;check_rect(r);colors++;}
static char text_log[4096];
static void text(void*x,PlzRect r,int size,uint32_t fg,PlzTextAlign a,const char*t){(void)x;(void)fg;(void)a;check_rect(r);assert(size>0&&size<=r.h);assert(strlen(text_log)+strlen(t)+2<sizeof text_log);strcat(text_log,t);strcat(text_log,"\n");rows++;}
int main(void){
 styles[0]=HidNpadStyleTag_NpadFullKey;attrs[0]=HidNpadAttribute_IsConnected|HidNpadAttribute_IsWired;samples[0]=true;powers[0]=(HidPowerInfo){.battery_level=3};
 styles[1]=HidNpadStyleTag_NpadJoyDual;attrs[1]=HidNpadAttribute_IsConnected|HidNpadAttribute_IsLeftConnected|HidNpadAttribute_IsLeftWired;samples[1]=true;lefts[1]=(HidPowerInfo){.is_charging=true,.battery_level=2};rights[1]=(HidPowerInfo){.battery_level=4};
 styles[2]=HidNpadStyleTag_NpadJoyRight;attrs[2]=HidNpadAttribute_IsConnected;samples[2]=true;powers[2]=(HidPowerInfo){0};
 styles[3]=HidNpadStyleTag_NpadJoyLeft;samples[3]=false;
 styles[4]=HidNpadStyleTag_NpadGc;samples[4]=true;attrs[4]=HidNpadAttribute_IsConnected;
 styles[5]=HidNpadStyleTag_NpadSystemExt;samples[5]=true;attrs[5]=0;
 styles[6]=HidNpadStyleTag_NpadFullKey|HidNpadStyleTag_NpadSystem;samples[6]=true;
 samples[8]=true;attrs[8]=HidNpadAttribute_IsConnected|HidNpadAttribute_IsRightConnected|HidNpadAttribute_IsRightWired;rights[8]=(HidPowerInfo){.is_powered=true,.battery_level=0};
 PlzControllerStatus s={0};plz_controller_status_tick(&s,100,false);assert(s.available&&s.polled&&s.slot[0].state==PLZ_CTRL_CONNECTED&&s.slot[0].wired&&s.slot[0].main.known&&s.slot[0].main.level==3);
 assert(s.slot[1].left.known&&s.slot[1].left.charging&&s.slot[1].left_wired&&!s.slot[1].right.known&&!s.slot[1].right_connected);
 assert(!s.slot[2].main.known&&s.slot[3].state==PLZ_CTRL_NO_SAMPLE&&s.slot[4].state==PLZ_CTRL_CONNECTED&&!s.slot[4].main.known&&s.slot[5].state==PLZ_CTRL_DISCONNECTED&&s.slot[6].style==PLZ_CTRL_UNKNOWN&&s.slot[7].state==PLZ_CTRL_UNREPORTED);
 assert(s.slot[8].state==PLZ_CTRL_CONNECTED&&s.slot[8].right.known&&s.slot[8].right.level==0&&s.slot[8].right_wired);
 assert(main_power==2&&split_power==2);
 PlzControllerInput input={0};plz_controller_input_read(&input,0);assert(input.available&&input.sample_number==42&&input.left_known&&input.right_known&&input.lx==-12000&&input.ry==22000&&(input.buttons&HidNpadButton_B));
 plz_controller_input_read(&input,1);assert(input.available&&input.left_known&&!input.right_known);
 plz_controller_input_read(&input,2);assert(input.available&&!input.left_known&&input.right_known);
 plz_controller_input_read(&input,4);assert(input.available&&input.left_known&&input.right_known);
 plz_controller_input_read(&input,5);assert(!input.available&&!input.buttons);
 plz_controller_input_read(&input,9);assert(!input.available);
 styles[7]=HidNpadStyleTag_NpadSystem;samples[7]=true;attrs[7]=HidNpadAttribute_IsConnected;plz_controller_input_read(&input,7);assert(input.available&&!input.left_known&&!input.right_known);styles[7]=0;samples[7]=false;
 assert(main_power==2&&split_power==2);unsigned q=query;
 plz_controller_status_tick(&s,100+PLZ_CONTROLLER_POLL_NS-1,false);assert(query==q);
 PlzControllerStatusView v={0};PlzPaint p={rect,text,NULL,NULL};plz_controller_view_paint(&v,&s,&p,PLZ_SWITCH_2,NULL);assert(strstr(text_log,"Player 1 slot")&&strstr(text_log,"3/4")&&strstr(text_log,"2/4 charging")&&strstr(text_log,"Not reported"));
 text_log[0]=0;assert(plz_controller_view_touch(&v,500,565)==PLZ_CTRL_VIEW_TEST);plz_controller_view_test(&v,true);plz_controller_view_sample(&v);
 for(int i=0;i<PLZ_STYLE_COUNT;i++){text_log[0]=0;plz_controller_view_paint(&v,&s,&p,(PlzStyle)i,NULL);assert(strstr(text_log,"Input test / Player 1")&&strstr(text_log,"X -12000")&&strstr(text_log,"B +")&&strstr(text_log,"Sample 42"));assert(strstr(text_log,"Left controls")&&strstr(text_log,"Right controls")&&strstr(text_log,"Full pad")&&strstr(text_log,"Battery: 3/4")&&!strstr(text_log,"A N/A"));}
 /* Single and half-connected input must show unavailable controls rather
   than infer device presence. Exposed invalid bits may never be painted as held. */
 v.input=(PlzControllerInput){.available=true,.style=PLZ_CTRL_LEFT,.left_known=true,.buttons=HidNpadButton_A|HidNpadButton_Left};text_log[0]=0;plz_controller_view_paint(&v,&s,&p,PLZ_SWITCH_2,NULL);assert(strstr(text_log,"A N/A")&&!strstr(text_log,"A +")&&strstr(text_log,"Left +")&&strstr(text_log,"Battery: N/A"));
 v.input=(PlzControllerInput){.available=true,.style=PLZ_CTRL_RIGHT,.right_known=true,.buttons=HidNpadButton_B|HidNpadButton_Left};text_log[0]=0;plz_controller_view_paint(&v,&s,&p,PLZ_DS,NULL);assert(strstr(text_log,"B +")&&strstr(text_log,"Left N/A")&&!strstr(text_log,"Left +"));
 v.input=(PlzControllerInput){.available=true,.style=PLZ_CTRL_DUAL,.left_known=true,.buttons=HidNpadButton_B|HidNpadButton_L};text_log[0]=0;plz_controller_view_paint(&v,&s,&p,PLZ_WII_U,NULL);assert(strstr(text_log,"L +")&&strstr(text_log,"B N/A")&&strstr(text_log,"Dual input"));
 v.input=(PlzControllerInput){.available=true,.style=PLZ_CTRL_GENERIC,.buttons=HidNpadButton_B|HidNpadButton_ZR};text_log[0]=0;plz_controller_view_paint(&v,&s,&p,PLZ_SWITCH_2,NULL);assert(strstr(text_log,"Logical HID controls")&&strstr(text_log,"B +")&&strstr(text_log,"ZR N/A")&&!strstr(text_log,"ZR +"));
 v.input=(PlzControllerInput){0};text_log[0]=0;plz_controller_view_paint(&v,&s,&p,PLZ_SWITCH_2,NULL);assert(strstr(text_log,"No connected input sample")&&strstr(text_log,"Battery: N/A")&&strstr(text_log,"B N/A"));
 assert(plz_controller_view_touch(&v,50,24)==PLZ_CTRL_VIEW_TEST_EXIT);
 plz_controller_view_test(&v,false);assert(!v.testing&&!v.input.available);
 plz_controller_view_move(&v,1);assert(v.row==1);plz_controller_view_move(&v,-1);assert(v.row==0);
 text_log[0]=0;assert(plz_controller_view_touch(&v,1080,620)==PLZ_CTRL_VIEW_NONE&&v.page==1);plz_controller_view_paint(&v,&s,&p,PLZ_DS,NULL);assert(strstr(text_log,"Player 4 slot")&&strstr(text_log,"Disconnected sample"));
 text_log[0]=0;plz_controller_view_page(&v,1);plz_controller_view_page(&v,1);assert(v.page==2);plz_controller_view_paint(&v,&s,&p,PLZ_WII_U,NULL);assert(strstr(text_log,"Player 7 slot")&&strstr(text_log,"Handheld slot")&&strstr(text_log,"0/4")&&!strstr(text_log,"100%"));
 assert(plz_controller_view_touch(&v,50,24)==PLZ_CTRL_VIEW_BACK&&plz_controller_view_touch(&v,1010,24)==PLZ_CTRL_VIEW_REFRESH);assert(plz_controller_view_touch(&v,550,200)==PLZ_CTRL_VIEW_NONE);assert(rows&&colors);
 change_style=true;plz_controller_status_tick(&s,200,true);assert(s.slot[0].state==PLZ_CTRL_CHANGED&&!s.slot[0].main.known);change_style=false;
 available=false;plz_controller_status_tick(&s,300,true);assert(!s.available&&s.slot[8].state==PLZ_CTRL_UNREPORTED);text_log[0]=0;plz_controller_view_paint(&v,&s,&p,PLZ_SWITCH_2,NULL);assert(strstr(text_log,"HID status unavailable")&&!strstr(text_log,"0/4"));
 available=true;plz_controller_status_tick(&s,300+PLZ_CONTROLLER_POLL_NS,false);assert(s.available);puts("PASS controller HID read-only status, 9 slots, coarse power, ambiguous/missing/race, pagination, bounded polling, touch, real input samples and six test layouts");return 0;
}
