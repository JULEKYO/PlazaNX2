/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "controls.h"
#include "../core/config_replace.h"
#include <string.h>
#define CTRL_SIZE (8u+PLZ_CONTROL_ACTION_COUNT+4u)
#define PATH_CAP 2048
PlzControls plz_controls_defaults(void){return(PlzControls){{PLZ_BUTTON_A,PLZ_BUTTON_B,PLZ_BUTTON_X,PLZ_BUTTON_Y,PLZ_BUTTON_L,PLZ_BUTTON_R,PLZ_BUTTON_PLUS,PLZ_BUTTON_MINUS}};}
bool plz_controls_valid(const PlzControls*p){
 if(!p)return false;
 unsigned used=0;for(size_t i=0;i<PLZ_CONTROL_ACTION_COUNT;i++){unsigned b=(unsigned)p->button[i];if(b>=PLZ_BUTTON_COUNT||(used&(1u<<b)))return false;used|=1u<<b;}return true;
}
bool plz_controls_preset(PlzControls*p,PlzControlPreset preset){
 if(!p||(unsigned)preset>PLZ_CONTROL_PRESET_ALTERNATE)return false;
 *p=plz_controls_defaults();if(preset==PLZ_CONTROL_PRESET_ALTERNATE){p->button[PLZ_CONTROL_OPEN]=PLZ_BUTTON_X;p->button[PLZ_CONTROL_BACK]=PLZ_BUTTON_Y;p->button[PLZ_CONTROL_FAVOURITE]=PLZ_BUTTON_A;p->button[PLZ_CONTROL_OPTIONS]=PLZ_BUTTON_B;}return true;
}
bool plz_controls_assign(PlzControls*p,PlzControlAction a,PlzControlButton b){
 if(!plz_controls_valid(p)||(unsigned)a>=PLZ_CONTROL_ACTION_COUNT||(unsigned)b>=PLZ_BUTTON_COUNT)return false;
 for(size_t i=0;i<PLZ_CONTROL_ACTION_COUNT;i++)if(i!=(size_t)a&&p->button[i]==b)return false;
 p->button[a]=b;return true;
}
bool plz_controls_swap(PlzControls*p,PlzControlAction a,PlzControlAction b){
 if(!plz_controls_valid(p)||(unsigned)a>=PLZ_CONTROL_ACTION_COUNT||(unsigned)b>=PLZ_CONTROL_ACTION_COUNT)return false;
 PlzControlButton temp=p->button[a];p->button[a]=p->button[b];p->button[b]=temp;return true;
}
bool plz_controls_cycle(PlzControls*p,PlzControlAction a,int d){
 if(!plz_controls_valid(p)||(unsigned)a>=PLZ_CONTROL_ACTION_COUNT||!d)return false;
 unsigned b=(unsigned)p->button[a];for(unsigned i=0;i<PLZ_BUTTON_COUNT;i++){b=(b+PLZ_BUTTON_COUNT+(d>0?1u:PLZ_BUTTON_COUNT-1u))%PLZ_BUTTON_COUNT;if(plz_controls_assign(p,a,(PlzControlButton)b))return true;}return false;
}
const char*plz_controls_button_name(PlzControlButton b){static const char*const names[]={"A","B","X","Y","L","R","ZL","ZR","+","-"};return (unsigned)b<PLZ_BUTTON_COUNT?names[b]:"?";}
const char*plz_controls_action_name(PlzControlAction a){static const char*const names[]={"Open","Back","Favourite","Options","Previous page / fast scroll","Next page / fast scroll","Settings","Search"};return (unsigned)a<PLZ_CONTROL_ACTION_COUNT?names[a]:"";}
const char*plz_controls_action_button_name(const PlzControls*p,PlzControlAction a){return plz_controls_valid(p)&&(unsigned)a<PLZ_CONTROL_ACTION_COUNT?plz_controls_button_name(p->button[a]):"?";}
uint32_t plz_controls_normalize(uint64_t raw,const uint64_t masks[PLZ_BUTTON_COUNT]){
 if(!masks)return 0;
 uint32_t result=0;
 for(unsigned i=0;i<PLZ_BUTTON_COUNT;i++)if(masks[i]&&(raw&masks[i]))result|=1u<<i;
 return result;
}
PlzControlAction plz_controls_action(const PlzControls*p,uint32_t pressed){
 if(!plz_controls_valid(p))return PLZ_CONTROL_NONE;
 /* Cancel has highest precedence, opening an application the lowest. */
 static const PlzControlAction priority[]={PLZ_CONTROL_BACK,PLZ_CONTROL_SETTINGS,PLZ_CONTROL_SEARCH,PLZ_CONTROL_OPTIONS,PLZ_CONTROL_FAVOURITE,PLZ_CONTROL_PREVIOUS,PLZ_CONTROL_NEXT,PLZ_CONTROL_OPEN};
 for(size_t i=0;i<sizeof priority/sizeof priority[0];i++){PlzControlAction a=priority[i];if(pressed&(1u<<(unsigned)p->button[a]))return a;}return PLZ_CONTROL_NONE;
}
uint32_t plz_controls_canonical_mask(PlzControlAction a){PlzControls d=plz_controls_defaults();return (unsigned)a<PLZ_CONTROL_ACTION_COUNT?1u<<d.button[a]:0;}
static uint32_t crc(const unsigned char*b,size_t n){uint32_t c=UINT32_MAX;for(size_t i=0;i<n;i++){c^=b[i];for(unsigned j=0;j<8;j++)c=(c>>1)^((0u-(c&1u))&0xedb88320u);}return c^UINT32_MAX;}
static bool path(char*out,const char*d,const char*n){
 if(!d||!*d)return false;
#ifdef __SWITCH__
 if(strcmp(d,"sdmc:/switch/Plaza-NX2/config"))return false;
#endif
 struct stat st;if(plz_config_stat(d,&st)||!S_ISDIR(st.st_mode))return false;
 int len=snprintf(out,PATH_CAP,"%s/%s",d,n);return len>0&&len<PATH_CAP;
}
static void encode(const PlzControls*p,unsigned char*b){
 memcpy(b,"PLZCTR01",8);for(unsigned i=0;i<PLZ_CONTROL_ACTION_COUNT;i++)b[8+i]=(unsigned char)p->button[i];
 uint32_t sum=crc(b,CTRL_SIZE-4);for(unsigned i=0;i<4;i++)b[CTRL_SIZE-4+i]=(unsigned char)(sum>>(i*8));
}
static bool decode(const unsigned char*b,PlzControls*out){
 if(memcmp(b,"PLZCTR01",8))return false;
 uint32_t sum=0;for(unsigned i=0;i<4;i++)sum|=(uint32_t)b[CTRL_SIZE-4+i]<<(i*8);
 if(sum!=crc(b,CTRL_SIZE-4))return false;
 PlzControls p;for(unsigned i=0;i<PLZ_CONTROL_ACTION_COUNT;i++)p.button[i]=(PlzControlButton)b[8+i];
 if(!plz_controls_valid(&p))return false;
 *out=p;return true;
}
static PlzControlsResult read_pref(const char*p,PlzControls*out){
 struct stat st;if(plz_config_stat(p,&st))return errno==ENOENT?PLZ_CONTROLS_MISSING:PLZ_CONTROLS_IO;
 if(!S_ISREG(st.st_mode)||st.st_size!=CTRL_SIZE)return PLZ_CONTROLS_INVALID;
 FILE*f=fopen(p,"rb");if(!f)return PLZ_CONTROLS_IO;
 unsigned char b[CTRL_SIZE];bool ok=fread(b,1,sizeof b,f)==sizeof b&&fgetc(f)==EOF;
 bool io=ferror(f);if(fclose(f))io=true;if(io)return PLZ_CONTROLS_IO;
 return ok&&decode(b,out)?PLZ_CONTROLS_OK:PLZ_CONTROLS_INVALID;
}
static PlzReplaceState validator(const char*p){PlzControls x;PlzControlsResult r=read_pref(p,&x);return r==PLZ_CONTROLS_OK?PLZ_REPLACE_VALID:r==PLZ_CONTROLS_MISSING?PLZ_REPLACE_MISSING:r==PLZ_CONTROLS_INVALID?PLZ_REPLACE_INVALID:PLZ_REPLACE_IO;}
PlzControlsResult plz_controls_load(const char*d,PlzControls*out){
 char p[PATH_CAP],bak[PATH_CAP],tmp[PATH_CAP];if(!out||!path(p,d,"controls.v1")||!path(bak,d,"controls.v1.bak")||!path(tmp,d,"controls.v1.tmp"))return PLZ_CONTROLS_IO;
 PlzControlsResult r=read_pref(p,out);if(r!=PLZ_CONTROLS_INVALID&&r!=PLZ_CONTROLS_MISSING)return r;
 PlzControlsResult b=read_pref(bak,out);if(b==PLZ_CONTROLS_OK)return b;
 if(r==PLZ_CONTROLS_MISSING&&b==PLZ_CONTROLS_MISSING&&read_pref(tmp,out)==PLZ_CONTROLS_OK)return PLZ_CONTROLS_OK;
 return b==PLZ_CONTROLS_MISSING?r:b;
}
PlzControlsResult plz_controls_save(const char*d,const PlzControls*prefs){
 if(!plz_controls_valid(prefs))return PLZ_CONTROLS_INVALID;
 char p[PATH_CAP],bak[PATH_CAP],tmp[PATH_CAP],q[PATH_CAP];
 if(!path(p,d,"controls.v1")||!path(bak,d,"controls.v1.bak")||!path(tmp,d,"controls.v1.tmp")||!path(q,d,"controls.v1.corrupt"))return PLZ_CONTROLS_IO;
 PlzReplaceState prepared=plz_config_prepare(d,p,bak,tmp,q,validator);
 if(prepared!=PLZ_REPLACE_VALID)return prepared==PLZ_REPLACE_INVALID?PLZ_CONTROLS_INVALID:PLZ_CONTROLS_IO;
 unsigned char b[CTRL_SIZE];encode(prefs,b);FILE*f=fopen(tmp,"wbx");if(!f)return PLZ_CONTROLS_IO;
 bool ok=fwrite(b,1,sizeof b,f)==sizeof b&&fflush(f)==0;if(ok&&fsync(fileno(f)))ok=false;if(fclose(f))ok=false;
 if(!ok){remove(tmp);return PLZ_CONTROLS_IO;}
 return plz_config_commit(d,p,bak,tmp,q,validator)?PLZ_CONTROLS_OK:PLZ_CONTROLS_IO;
}
static void rect(const PlzPaint*p,int x,int y,int w,int h,int r,uint32_t c){p->rect(p->ctx,(PlzRect){x,y,w,h},r,c);}
static void txt(const PlzPaint*p,int x,int y,int w,int h,int px,uint32_t c,const char*s){p->text(p->ctx,(PlzRect){x,y,w,h},px,c,PLZ_TEXT_LEFT,s);}
void plz_controls_paint(const PlzControls*p,size_t selected,const PlzPaint*paint,PlzStyle style,const PlzCustomColors*pal,const char*notice){
 if(!paint||!paint->rect||!paint->text||!plz_controls_valid(p)||selected>=PLZ_CONTROL_ACTION_COUNT)return;
 uint32_t bg=plz_theme_color(style,pal,PLZ_BG),surface=plz_theme_color(style,pal,PLZ_SURFACE),text=plz_theme_color(style,pal,PLZ_TEXT),accent=plz_theme_color(style,pal,PLZ_ACCENT);
 rect(paint,0,0,1280,720,0,bg);txt(paint,64,16,1152,55,32,text,"Settings / Controls");
 for(unsigned i=0;i<PLZ_CONTROL_ACTION_COUNT;i++){
  int y=82+(int)i*58;bool active=i==selected;
  if(active)rect(paint,64,y,1152,54,10,accent);
  int border=active?4:0;rect(paint,64+border,y+border,1152-border*2,54-border*2,8,surface);
  txt(paint,82,y+6,30,42,22,text,active?">":"");
  txt(paint,114,y+6,780,42,23,text,plz_controls_action_name((PlzControlAction)i));
  txt(paint,930,y+6,248,42,23,text,plz_controls_button_name(p->button[i]));
 }
 txt(paint,64,548,1152,31,18,text,notice&&*notice?notice:"Choose an unused button. D-pad and analog direction stay fixed.");
 txt(paint,64,586,1152,31,18,text,"The editor uses fixed physical buttons, so remapping cannot lock you out.");
 txt(paint,64,638,1152,46,19,text,"D-pad  Select / Adjust     A  Save     B  Cancel     X  Restore defaults");
}
