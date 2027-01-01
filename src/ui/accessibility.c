/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "accessibility.h"
#include "../core/config_replace.h"
#include <string.h>
#define ACC_FIELDS 14
#define ACC_SIZE (8u+2u*ACC_FIELDS+4u)
#define PATH_CAP 2048
static const char*const labels[ACC_FIELDS]={"Text size","Interface scale","Icon size","High contrast","Strong selection outlines","Accessible accent","Reduced motion","Background animations","Animation speed","Controller repeat","Navigation sound effects","Touch target size","Persistent button hints","Simplified navigation"};
PlzAccessibility plz_accessibility_defaults(void){
 return(PlzAccessibility){.text_scale=100,.ui_scale=100,.icon_scale=100,.high_contrast=false,.strong_outlines=false,.accent=PLZ_ACCENT_THEME,.reduced_motion=false,.background_animations=true,.animation_speed=100,.repeat_ms=160,.navigation_sfx=true,.touch_scale=100,.show_hints=true,.simplified_navigation=false};
}
static bool bounded(unsigned x,unsigned lo,unsigned hi){return x>=lo&&x<=hi;}
bool plz_accessibility_valid(const PlzAccessibility*p){
 return p&&bounded(p->text_scale,100,140)&&bounded(p->ui_scale,80,125)&&bounded(p->icon_scale,70,120)&&
        (unsigned)p->accent<PLZ_ACCENT_COUNT&&bounded(p->animation_speed,25,200)&&bounded(p->repeat_ms,80,350)&&bounded(p->touch_scale,100,150);
}
static unsigned field(const PlzAccessibility*p,size_t i){
 switch(i){case 0:return p->text_scale;case 1:return p->ui_scale;case 2:return p->icon_scale;case 3:return p->high_contrast;case 4:return p->strong_outlines;case 5:return(unsigned)p->accent;case 6:return p->reduced_motion;case 7:return p->background_animations;case 8:return p->animation_speed;case 9:return p->repeat_ms;case 10:return p->navigation_sfx;case 11:return p->touch_scale;case 12:return p->show_hints;case 13:return p->simplified_navigation;default:return 0;}
}
static bool bool_field(size_t i){return i==3||i==4||i==6||i==7||i==10||i==12||i==13;}
static bool set_field(PlzAccessibility*p,size_t i,unsigned v){
 if(bool_field(i)&&v>1)return false;
 switch(i){case 0:p->text_scale=v;break;case 1:p->ui_scale=v;break;case 2:p->icon_scale=v;break;case 3:p->high_contrast=v!=0;break;case 4:p->strong_outlines=v!=0;break;case 5:if(v>=PLZ_ACCENT_COUNT)return false;p->accent=(PlzAccessibleAccent)v;break;case 6:p->reduced_motion=v!=0;break;case 7:p->background_animations=v!=0;break;case 8:p->animation_speed=v;break;case 9:p->repeat_ms=v;break;case 10:p->navigation_sfx=v!=0;break;case 11:p->touch_scale=v;break;case 12:p->show_hints=v!=0;break;case 13:p->simplified_navigation=v!=0;break;default:return false;}
 return true;
}
size_t plz_accessibility_field_count(void){return ACC_FIELDS;}
const char*plz_accessibility_field_name(size_t i){return i<ACC_FIELDS?labels[i]:"";}
bool plz_accessibility_adjust(PlzAccessibility*p,size_t i,int direction){
 if(!plz_accessibility_valid(p)||i>=ACC_FIELDS||!direction)return false;
 unsigned v=field(p,i);
 if(bool_field(i))v=!v;
 else if(i==5)v=(v+PLZ_ACCENT_COUNT+(direction>0?1u:PLZ_ACCENT_COUNT-1u))%PLZ_ACCENT_COUNT;
 else{
  static const unsigned lo[ACC_FIELDS]={100,80,70,0,0,0,0,0,25,80,0,100,0,0};
  static const unsigned hi[ACC_FIELDS]={140,125,120,1,1,3,1,1,200,350,1,150,1,1};
  static const unsigned step[ACC_FIELDS]={10,5,10,1,1,1,1,1,25,30,1,10,1,1};
  unsigned n=step[i];
  v=direction>0?(hi[i]-v<n?hi[i]:v+n):(v-lo[i]<n?lo[i]:v-n);
 }
 return set_field(p,i,v)&&plz_accessibility_valid(p);
}
size_t plz_accessibility_move(size_t selected,int direction){
 if(selected>=ACC_FIELDS)selected=0;
 if(direction>0)return(selected+1)%ACC_FIELDS;
 if(direction<0)return(selected+ACC_FIELDS-1)%ACC_FIELDS;
 return selected;
}
static uint32_t crc(const unsigned char*b,size_t n){uint32_t c=UINT32_MAX;for(size_t i=0;i<n;i++){c^=b[i];for(unsigned j=0;j<8;j++)c=(c>>1)^((0u-(c&1u))&0xedb88320u);}return c^UINT32_MAX;}
static void encode(const PlzAccessibility*p,unsigned char*b){
 memcpy(b,"PLZACC01",8);
 for(size_t i=0;i<ACC_FIELDS;i++){unsigned v=field(p,i);b[8+i*2]=(unsigned char)v;b[9+i*2]=(unsigned char)(v>>8);}
 uint32_t sum=crc(b,ACC_SIZE-4);for(unsigned i=0;i<4;i++)b[ACC_SIZE-4+i]=(unsigned char)(sum>>(i*8));
}
static bool decode(const unsigned char*b,PlzAccessibility*out){
 if(memcmp(b,"PLZACC01",8))return false;
 uint32_t sum=0;for(unsigned i=0;i<4;i++)sum|=(uint32_t)b[ACC_SIZE-4+i]<<(i*8);
 if(sum!=crc(b,ACC_SIZE-4))return false;
 PlzAccessibility p=plz_accessibility_defaults();
 for(size_t i=0;i<ACC_FIELDS;i++)if(!set_field(&p,i,(unsigned)b[8+i*2]|((unsigned)b[9+i*2]<<8)))return false;
 if(!plz_accessibility_valid(&p))return false;
 *out=p;return true;
}
static bool path(char*out,const char*d,const char*n){
 if(!d||!*d)return false;
#ifdef __SWITCH__
 if(strcmp(d,"sdmc:/switch/Plaza-NX2/config"))return false;
#endif
 struct stat st;if(plz_config_stat(d,&st)||!S_ISDIR(st.st_mode))return false;
 int len=snprintf(out,PATH_CAP,"%s/%s",d,n);return len>0&&len<PATH_CAP;
}
static PlzAccessResult read_pref(const char*p,PlzAccessibility*out){
 struct stat st;if(plz_config_stat(p,&st))return errno==ENOENT?PLZ_ACCESS_MISSING:PLZ_ACCESS_IO;
 if(!S_ISREG(st.st_mode)||st.st_size!=ACC_SIZE)return PLZ_ACCESS_INVALID;
 FILE*f=fopen(p,"rb");if(!f)return PLZ_ACCESS_IO;
 unsigned char b[ACC_SIZE];bool ok=fread(b,1,sizeof b,f)==sizeof b&&fgetc(f)==EOF;
 bool io=ferror(f);if(fclose(f))io=true;
 if(io)return PLZ_ACCESS_IO;
 return ok&&decode(b,out)?PLZ_ACCESS_OK:PLZ_ACCESS_INVALID;
}
static PlzReplaceState validator(const char*p){
 PlzAccessibility x;PlzAccessResult r=read_pref(p,&x);
 return r==PLZ_ACCESS_OK?PLZ_REPLACE_VALID:r==PLZ_ACCESS_MISSING?PLZ_REPLACE_MISSING:r==PLZ_ACCESS_INVALID?PLZ_REPLACE_INVALID:PLZ_REPLACE_IO;
}
PlzAccessResult plz_accessibility_load(const char*d,PlzAccessibility*out){
 char p[PATH_CAP],bak[PATH_CAP],tmp[PATH_CAP];if(!out||!path(p,d,"accessibility.v1")||!path(bak,d,"accessibility.v1.bak")||!path(tmp,d,"accessibility.v1.tmp"))return PLZ_ACCESS_IO;
 PlzAccessResult r=read_pref(p,out);if(r!=PLZ_ACCESS_INVALID&&r!=PLZ_ACCESS_MISSING)return r;
 PlzAccessResult b=read_pref(bak,out);if(b==PLZ_ACCESS_OK)return b;
 if(r==PLZ_ACCESS_MISSING&&b==PLZ_ACCESS_MISSING&&read_pref(tmp,out)==PLZ_ACCESS_OK)return PLZ_ACCESS_OK;
 return b==PLZ_ACCESS_MISSING?r:b;
}
PlzAccessResult plz_accessibility_save(const char*d,const PlzAccessibility*prefs){
 if(!plz_accessibility_valid(prefs))return PLZ_ACCESS_INVALID;
 char p[PATH_CAP],bak[PATH_CAP],tmp[PATH_CAP],q[PATH_CAP];
 if(!path(p,d,"accessibility.v1")||!path(bak,d,"accessibility.v1.bak")||!path(tmp,d,"accessibility.v1.tmp")||!path(q,d,"accessibility.v1.corrupt"))return PLZ_ACCESS_IO;
 PlzReplaceState prepared=plz_config_prepare(d,p,bak,tmp,q,validator);
 if(prepared!=PLZ_REPLACE_VALID)return prepared==PLZ_REPLACE_INVALID?PLZ_ACCESS_INVALID:PLZ_ACCESS_IO;
 unsigned char b[ACC_SIZE];encode(prefs,b);
 FILE*f=fopen(tmp,"wbx");if(!f)return PLZ_ACCESS_IO;
 bool ok=fwrite(b,1,sizeof b,f)==sizeof b&&fflush(f)==0;
 if(ok&&fsync(fileno(f)))ok=false;
 if(fclose(f))ok=false;
 if(!ok){remove(tmp);return PLZ_ACCESS_IO;}
 return plz_config_commit(d,p,bak,tmp,q,validator)?PLZ_ACCESS_OK:PLZ_ACCESS_IO;
}
void plz_accessibility_effective_palette(PlzStyle style,const PlzCustomColors*original,const PlzAccessibility*p,PlzCustomColors*out){
 (void)style;if(!out)return;
 PlzCustomColors base={0};if(original)base=*original;*out=base;
 if(!plz_accessibility_valid(p))return;
 if(p->high_contrast){
  out->mask=(1u<<PLZ_COLOR_COUNT)-1u;
  out->color[PLZ_BG]=0x000000;out->color[PLZ_SURFACE]=0x202020;out->color[PLZ_TEXT]=0xffffff;out->color[PLZ_MUTED]=0xe2e2e2;out->color[PLZ_ACCENT]=0xffdd44;
 }
 if(p->accent!=PLZ_ACCENT_THEME){
  static const uint32_t accents[PLZ_ACCENT_COUNT]={0,0x56b4e9,0xe69f00,0xcc79a7}; /* Color-deficiency-friendly distinct choices, not color-only signals. */
  out->mask|=1u<<PLZ_ACCENT;out->color[PLZ_ACCENT]=accents[p->accent];
 }
}
unsigned plz_accessibility_text_px(const PlzAccessibility*p,unsigned base_px,unsigned max_px){
 unsigned scale=plz_accessibility_valid(p)?p->text_scale:100;
 uint64_t n=((uint64_t)base_px*scale+50)/100;
 return n>max_px?max_px:(unsigned)n;
}
unsigned plz_accessibility_animation_ms(const PlzAccessibility*p,unsigned base_ms){
 if(!plz_accessibility_valid(p))return base_ms;
 if(p->reduced_motion)return 0;
 uint64_t n=((uint64_t)base_ms*100+p->animation_speed/2)/p->animation_speed;
 return n>UINT32_MAX?UINT32_MAX:(unsigned)n;
}
unsigned plz_accessibility_repeat_delay_ms(const PlzAccessibility*p){
 unsigned interval=plz_accessibility_valid(p)?p->repeat_ms:160;return interval*2;
}
bool plz_accessibility_background_enabled(const PlzAccessibility*p){return !plz_accessibility_valid(p)||(!p->reduced_motion&&p->background_animations);}
static void rect(const PlzPaint*p,int x,int y,int w,int h,int radius,uint32_t c){p->rect(p->ctx,(PlzRect){x,y,w,h},radius,c);}
static void txt(const PlzPaint*p,int x,int y,int w,int h,unsigned px,uint32_t c,const char*s){p->text(p->ctx,(PlzRect){x,y,w,h},(int)px,c,PLZ_TEXT_LEFT,s);}
void plz_accessibility_field_value_text(const PlzAccessibility*p,size_t i,char*out,size_t cap){
 if(!out||!cap)return;
 out[0]=0;if(!plz_accessibility_valid(p)||i>=ACC_FIELDS)return;
 unsigned v=field(p,i);
 if(bool_field(i))snprintf(out,cap,"%s",v?"On":"Off");
 else if(i==5){static const char*const names[]={"Theme","Sky blue","Amber","Purple"};snprintf(out,cap,"%s",names[v]);}
 else if(i==9)snprintf(out,cap,"%u ms",v);
 else snprintf(out,cap,"%u%%",v);
}
void plz_accessibility_paint(const PlzAccessibility*p,size_t selected,const PlzPaint*paint,PlzStyle style,const PlzCustomColors*pal,const char*notice){
 if(!paint||!paint->rect||!paint->text||!plz_accessibility_valid(p)||selected>=ACC_FIELDS)return;
 PlzCustomColors effective;plz_accessibility_effective_palette(style,pal,p,&effective);
 uint32_t bg=plz_theme_color(style,&effective,PLZ_BG),surface=plz_theme_color(style,&effective,PLZ_SURFACE),text=plz_theme_color(style,&effective,PLZ_TEXT),accent=plz_theme_color(style,&effective,PLZ_ACCENT);
 rect(paint,0,0,1280,720,0,bg);
 txt(paint,64,16,1152,55,plz_accessibility_text_px(p,29,39),text,"Settings / Accessibility");
 size_t first=(selected/7)*7;
 for(size_t j=first;j<first+7&&j<ACC_FIELDS;j++){
  int y=86+(int)(j-first)*66;bool active=j==selected;int border=active?(p->strong_outlines?6:3):0;
  if(border)rect(paint,64,y,1152,60,12,accent);
  rect(paint,64+border,y+border,1152-border*2,60-border*2,10,surface);
  char value[32];plz_accessibility_field_value_text(p,j,value,sizeof value);
  unsigned px=plz_accessibility_text_px(p,20,28);
  txt(paint,85,y+5,35,50,px,text,active?">":"");
  txt(paint,122,y+5,805,50,px,text,labels[j]);
  txt(paint,936,y+5,242,50,px,text,value);
 }
 char page[64];snprintf(page,sizeof page,"Page %zu of 2  |  %zu / %u",first/7+1,selected+1,ACC_FIELDS);
 txt(paint,64,553,1152,34,plz_accessibility_text_px(p,18,23),text,page);
 txt(paint,64,590,1152,31,plz_accessibility_text_px(p,16,22),text,notice&&*notice?notice:"Narration unavailable on this backend. Music and SFX volumes are in Audio.");
 /* Editor controls never hidden: the hints setting affects normal browsing. */
 txt(paint,64,637,1152,48,plz_accessibility_text_px(p,18,23),text,"D-pad  Select / Adjust     A  Save     B  Cancel     X  Restore defaults");
}
