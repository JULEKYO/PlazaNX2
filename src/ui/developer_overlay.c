/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "developer_overlay.h"
#include "../core/config_replace.h"
#include <string.h>
#define OVERLAY_SIZE (8u+2u*PLZ_OVERLAY_FIELDS+4u)
#define PATH_CAP 2048
PlzDeveloperOverlay plz_overlay_defaults(void){return(PlzDeveloperOverlay){false,PLZ_OVERLAY_TOP_LEFT,100,50,0,10};}
bool plz_overlay_valid(const PlzDeveloperOverlay*p){return p&&(unsigned)p->position<PLZ_OVERLAY_POSITION_COUNT&&p->scale>=75&&p->scale<=150&&p->opacity<=100&&p->x<=100&&p->y<=100;}
static unsigned field(const PlzDeveloperOverlay*p,size_t i){switch(i){case 0:return p->enabled;case 1:return p->position;case 2:return p->scale;case 3:return p->opacity;case 4:return p->x;case 5:return p->y;default:return 0;}}
static bool set_field(PlzDeveloperOverlay*p,size_t i,unsigned v){switch(i){case 0:if(v>1)return false;p->enabled=v!=0;break;case 1:if(v>=PLZ_OVERLAY_POSITION_COUNT)return false;p->position=(PlzOverlayPosition)v;break;case 2:p->scale=v;break;case 3:p->opacity=v;break;case 4:p->x=v;break;case 5:p->y=v;break;default:return false;}return true;}
const char*plz_overlay_field_name(size_t i){static const char*const names[]={"Overlay","Position","Size","Panel opacity","Custom X","Custom Y"};return i<PLZ_OVERLAY_FIELDS?names[i]:"";}
void plz_overlay_field_value(const PlzDeveloperOverlay*p,size_t i,char*out,size_t cap){if(!out||!cap)return;out[0]=0;if(!plz_overlay_valid(p)||i>=PLZ_OVERLAY_FIELDS)return;static const char*const positions[]={"Top left","Top right","Bottom left","Bottom right","Custom"};if(i==0)snprintf(out,cap,"%s",p->enabled?"On":"Off");else if(i==1)snprintf(out,cap,"%s",positions[p->position]);else snprintf(out,cap,"%u%%",field(p,i));}
bool plz_overlay_adjust(PlzDeveloperOverlay*p,size_t i,int dir){if(!plz_overlay_valid(p)||i>=PLZ_OVERLAY_FIELDS||!dir)return false;unsigned v=field(p,i);if(i==0)v=!v;else if(i==1)v=(v+(dir>0?1:PLZ_OVERLAY_POSITION_COUNT-1))%PLZ_OVERLAY_POSITION_COUNT;else{static const unsigned lo[]={0,0,75,0,0,0},hi[]={1,4,150,100,100,100};unsigned step=i==2?25:10;v=dir>0?(hi[i]-v<step?hi[i]:v+step):(v-lo[i]<step?lo[i]:v-step);}if(i>=4)p->position=PLZ_OVERLAY_CUSTOM;return set_field(p,i,v);}
static uint32_t crc(const unsigned char*b,size_t n){uint32_t c=UINT32_MAX;for(size_t i=0;i<n;i++){c^=b[i];for(unsigned j=0;j<8;j++)c=(c>>1)^((0u-(c&1u))&0xedb88320u);}return c^UINT32_MAX;}
static void encode(const PlzDeveloperOverlay*p,unsigned char*b){
 memcpy(b,"PLZOVR01",8);
 for(size_t i=0;i<PLZ_OVERLAY_FIELDS;i++){unsigned v=field(p,i);b[8+i*2]=(unsigned char)v;b[9+i*2]=(unsigned char)(v>>8);}
 uint32_t sum=crc(b,OVERLAY_SIZE-4);for(unsigned i=0;i<4;i++)b[OVERLAY_SIZE-4+i]=(unsigned char)(sum>>(i*8));
}
static bool decode(const unsigned char*b,PlzDeveloperOverlay*out){
 if(memcmp(b,"PLZOVR01",8))return false;
 uint32_t sum=0;for(unsigned i=0;i<4;i++)sum|=(uint32_t)b[OVERLAY_SIZE-4+i]<<(i*8);
 if(sum!=crc(b,OVERLAY_SIZE-4))return false;
 PlzDeveloperOverlay p=plz_overlay_defaults();
 for(size_t i=0;i<PLZ_OVERLAY_FIELDS;i++)if(!set_field(&p,i,(unsigned)b[8+i*2]|((unsigned)b[9+i*2]<<8)))return false;
 if(!plz_overlay_valid(&p))return false;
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
static PlzOverlayResult read_pref(const char*p,PlzDeveloperOverlay*out){
 struct stat st;if(plz_config_stat(p,&st))return errno==ENOENT?PLZ_OVERLAY_MISSING:PLZ_OVERLAY_IO;
 if(!S_ISREG(st.st_mode)||st.st_size!=OVERLAY_SIZE)return PLZ_OVERLAY_INVALID;
 FILE*f=fopen(p,"rb");if(!f)return PLZ_OVERLAY_IO;
 unsigned char b[OVERLAY_SIZE];bool ok=fread(b,1,sizeof b,f)==sizeof b&&fgetc(f)==EOF;
 bool io=ferror(f);if(fclose(f))io=true;
 if(io)return PLZ_OVERLAY_IO;
 return ok&&decode(b,out)?PLZ_OVERLAY_OK:PLZ_OVERLAY_INVALID;
}
static PlzReplaceState validator(const char*p){
 PlzDeveloperOverlay x;PlzOverlayResult r=read_pref(p,&x);
 return r==PLZ_OVERLAY_OK?PLZ_REPLACE_VALID:r==PLZ_OVERLAY_MISSING?PLZ_REPLACE_MISSING:r==PLZ_OVERLAY_INVALID?PLZ_REPLACE_INVALID:PLZ_REPLACE_IO;
}
PlzOverlayResult plz_overlay_load(const char*d,PlzDeveloperOverlay*out){
 char p[PATH_CAP],bak[PATH_CAP],tmp[PATH_CAP];if(!out||!path(p,d,"developer-overlay.v1")||!path(bak,d,"developer-overlay.v1.bak")||!path(tmp,d,"developer-overlay.v1.tmp"))return PLZ_OVERLAY_IO;
 PlzOverlayResult r=read_pref(p,out);if(r!=PLZ_OVERLAY_INVALID&&r!=PLZ_OVERLAY_MISSING)return r;
 PlzOverlayResult b=read_pref(bak,out);if(b==PLZ_OVERLAY_OK)return b;
 if(r==PLZ_OVERLAY_MISSING&&b==PLZ_OVERLAY_MISSING&&read_pref(tmp,out)==PLZ_OVERLAY_OK)return PLZ_OVERLAY_OK;
 return b==PLZ_OVERLAY_MISSING?r:b;
}
PlzOverlayResult plz_overlay_save(const char*d,const PlzDeveloperOverlay*prefs){
 if(!plz_overlay_valid(prefs))return PLZ_OVERLAY_INVALID;
 char p[PATH_CAP],bak[PATH_CAP],tmp[PATH_CAP],q[PATH_CAP];
 if(!path(p,d,"developer-overlay.v1")||!path(bak,d,"developer-overlay.v1.bak")||!path(tmp,d,"developer-overlay.v1.tmp")||!path(q,d,"developer-overlay.v1.corrupt"))return PLZ_OVERLAY_IO;
 PlzReplaceState prepared=plz_config_prepare(d,p,bak,tmp,q,validator);
 if(prepared!=PLZ_REPLACE_VALID)return prepared==PLZ_REPLACE_INVALID?PLZ_OVERLAY_INVALID:PLZ_OVERLAY_IO;
 unsigned char b[OVERLAY_SIZE];encode(prefs,b);
 FILE*f=fopen(tmp,"wbx");if(!f)return PLZ_OVERLAY_IO;
 bool ok=fwrite(b,1,sizeof b,f)==sizeof b&&fflush(f)==0;
 if(ok&&fsync(fileno(f)))ok=false;
 if(fclose(f))ok=false;
 if(!ok){remove(tmp);return PLZ_OVERLAY_IO;}
 return plz_config_commit(d,p,bak,tmp,q,validator)?PLZ_OVERLAY_OK:PLZ_OVERLAY_IO;
}
/* Logical canvas coordinates are deliberately independent of all six layouts
 * and use the exact same transform as native CPU and GPU painters. */
static unsigned scaled(unsigned v,unsigned scale){return (v*scale+50)/100;}
PlzRect plz_overlay_bounds(const PlzDeveloperOverlay*p){
 if(!plz_overlay_valid(p))return(PlzRect){0,0,0,0};
 int w=(int)scaled(470,p->scale),h=(int)scaled(192,p->scale),x=12,y=12;
 int travel_x=1280-24-w,travel_y=720-24-h;
 if(p->position==PLZ_OVERLAY_TOP_RIGHT||p->position==PLZ_OVERLAY_BOTTOM_RIGHT)x+=travel_x;
 if(p->position==PLZ_OVERLAY_BOTTOM_LEFT||p->position==PLZ_OVERLAY_BOTTOM_RIGHT)y+=travel_y;
 if(p->position==PLZ_OVERLAY_CUSTOM){x+=travel_x*(int)p->x/100;y+=travel_y*(int)p->y/100;}
 return(PlzRect){x,y,w,h};
}
PlzRect plz_overlay_line(const PlzDeveloperOverlay*p,unsigned line){
 if(line>=PLZ_OVERLAY_LINES||!plz_overlay_valid(p))return(PlzRect){0,0,0,0};
 PlzRect b=plz_overlay_bounds(p);int pad=(int)scaled(10,p->scale);
 int top=2+(int)line*27, bottom=top+26;
 return(PlzRect){b.x+pad,b.y+(int)scaled((unsigned)top,p->scale),b.w-2*pad,(int)scaled((unsigned)bottom,p->scale)-(int)scaled((unsigned)top,p->scale)};
}
unsigned plz_overlay_text_size(const PlzDeveloperOverlay*p,unsigned line){return plz_overlay_valid(p)&&line<PLZ_OVERLAY_LINES?scaled(line==0?17:line<=2?16:15,p->scale):0;}
unsigned plz_overlay_alpha(const PlzDeveloperOverlay*p){return plz_overlay_valid(p)?(p->opacity*255+50)/100:0;}
static bool hit(PlzRect r,int x,int y){return x>=r.x&&y>=r.y&&x<r.x+r.w&&y<r.y+r.h;}
static PlzRect row(size_t i){return(PlzRect){64,110+77*(int)i,700,68};}
static PlzRect foot(unsigned i){return(PlzRect){64+387*(int)i,626,375,70};}
static void txt(const PlzPaint*p,PlzRect r,int font,uint32_t c,const char*s){p->text(p->ctx,r,font,c,PLZ_TEXT_CENTER,s);}
void plz_overlay_editor_paint(const PlzDeveloperOverlay*pref,size_t selected,const PlzPaint*p,PlzStyle style,const PlzCustomColors*pal,const char*notice){
 if(!plz_overlay_valid(pref)||!p||!p->rect||!p->text)return;
 uint32_t bg=plz_theme_color(style,pal,PLZ_BG),card=plz_theme_color(style,pal,PLZ_SURFACE),accent=plz_theme_color(style,pal,PLZ_ACCENT),fg=plz_theme_color(style,pal,PLZ_TEXT);
 p->rect(p->ctx,(PlzRect){0,0,1280,720},0,bg);txt(p,(PlzRect){64,20,1152,55},30,fg,"Developer performance overlay");
 for(size_t i=0;i<PLZ_OVERLAY_FIELDS;i++){PlzRect r=row(i);p->rect(p->ctx,r,8,i==selected?accent:card);p->rect(p->ctx,(PlzRect){r.x+3,r.y+3,r.w-6,r.h-6},6,card);txt(p,(PlzRect){r.x+10,r.y,250,r.h},22,fg,plz_overlay_field_name(i));
  char value[40];plz_overlay_field_value(pref,i,value,sizeof value);txt(p,(PlzRect){r.x+285,r.y,60,r.h},25,fg,"<");txt(p,(PlzRect){r.x+345,r.y,250,r.h},21,fg,value);txt(p,(PlzRect){r.x+595,r.y,95,r.h},25,fg,">");}
 /* Preview is a mapped miniature of the full 1280x720 canvas, not an
  * interactive overlay on the settings controls. */
 PlzRect screen={792,174,424,239},b=plz_overlay_bounds(pref);
 p->rect(p->ctx,screen,5,card);
 PlzRect q={screen.x+b.x*screen.w/1280,screen.y+b.y*screen.h/720,b.w*screen.w/1280,b.h*screen.h/720};
 uint32_t dark=0x152333;unsigned a=plz_overlay_alpha(pref),inv=255-a,blend=0;
 for(unsigned shift=0;shift<24;shift+=8)blend|=((((dark>>shift)&255)*a+((card>>shift)&255)*inv+127)/255)<<shift;
 if(pref->enabled){p->rect(p->ctx,q,0,blend);txt(p,q,10,fg,"Overlay");}
 txt(p,(PlzRect){785,430,440,48},17,fg,"Position / size / panel opacity preview");
 txt(p,(PlzRect){785,476,440,48},17,fg,"Hidden in settings; text stays readable");
 if(notice&&*notice)txt(p,(PlzRect){64,580,1152,38},19,fg,notice);
 static const char*const labels[]={"A Save","X Defaults","B Cancel"};for(unsigned i=0;i<3;i++){PlzRect r=foot(i);p->rect(p->ctx,r,8,card);txt(p,r,23,fg,labels[i]);}
}
PlzOverlayTouch plz_overlay_editor_touch(int x,int y,size_t*selected){if(!selected)return PLZ_OVERLAY_TOUCH_NONE;for(size_t i=0;i<PLZ_OVERLAY_FIELDS;i++){PlzRect r=row(i);if(hit(r,x,y)){*selected=i;if(x>=r.x+595)return PLZ_OVERLAY_TOUCH_RIGHT;if(x>=r.x+285&&x<r.x+345)return PLZ_OVERLAY_TOUCH_LEFT;return PLZ_OVERLAY_TOUCH_NONE;}}
 if(hit(foot(0),x,y))return PLZ_OVERLAY_TOUCH_SAVE;
 if(hit(foot(1),x,y))return PLZ_OVERLAY_TOUCH_DEFAULTS;
 if(hit(foot(2),x,y))return PLZ_OVERLAY_TOUCH_CANCEL;
 return PLZ_OVERLAY_TOUCH_NONE;}
