/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "layout_config.h"
#include "../core/config_replace.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <limits.h>
#define MAX_TEXT 4096
#define FIELD_COUNT 28
static const char*keys[FIELD_COUNT]={"enabled","columns","rows","gap","icon_percent","title_px","corner_radius","selection_border","3ds_columns","3ds_rows","grid_x","grid_y","grid_w","grid_h","info_x","info_y","info_w","info_h","status_x","status_y","status_w","status_h","actions_x","actions_y","actions_w","actions_h","ds_columns","ds_rows"};
static const char*labels[FIELD_COUNT]={"Custom layout","Columns","Rows","Icon spacing","Icon scale (%)","Title text size","Rounded corners","Selection border","3DS columns","3DS rows","Grid X","Grid Y","Grid width","Grid height","Detail X","Detail Y","Detail width","Detail height","Status X","Status Y","Status width","Status height","Actions X","Actions Y","Actions width","Actions height","DS columns","DS rows"};
size_t plz_layout_field_count(void){return FIELD_COUNT;}
const char*plz_layout_field_name(size_t i){return i<FIELD_COUNT?labels[i]:"";}
static PlzRect*region(PlzLayoutSpec*s,size_t i){switch((i-10)/4){case 0:return &s->grid;case 1:return &s->info;case 2:return &s->status;default:return &s->actions;}}
static int get_rect(PlzRect r,size_t field){return field==0?r.x:field==1?r.y:field==2?r.w:r.h;}
int plz_layout_field_value(const PlzLayoutSpec*s,size_t i){
 if(!s||i>=FIELD_COUNT)return 0;
 switch(i){case 0:return s->enabled;case 1:return (int)s->cols;case 2:return (int)s->rows;case 3:return (int)s->gap;case 4:return (int)s->icon_scale;case 5:return (int)s->title_px;case 6:return (int)s->corner;case 7:return (int)s->border;case 8:return (int)s->ds3_cols;case 9:return (int)s->ds3_rows;case 26:return (int)s->ds_cols;case 27:return (int)s->ds_rows;default:{
  PlzRect r=i<14?s->grid:i<18?s->info:i<22?s->status:s->actions;return get_rect(r,(i-10)%4);}
 }
}
static bool set(PlzLayoutSpec*s,size_t i,int n){
 if(!s||i>=FIELD_COUNT||n<0||n>1280)return false;
 switch(i){case 0:if(n>1)return false;s->enabled=n!=0;break;case 1:s->cols=(unsigned)n;break;case 2:s->rows=(unsigned)n;break;case 3:s->gap=(unsigned)n;break;case 4:s->icon_scale=(unsigned)n;break;case 5:s->title_px=(unsigned)n;break;case 6:s->corner=(unsigned)n;break;case 7:s->border=(unsigned)n;break;case 8:s->ds3_cols=(unsigned)n;break;case 9:s->ds3_rows=(unsigned)n;break;case 26:s->ds_cols=(unsigned)n;break;case 27:s->ds_rows=(unsigned)n;break;default:{PlzRect*r=region(s,i);switch((i-10)%4){case 0:r->x=n;break;case 1:r->y=n;break;case 2:r->w=n;break;default:r->h=n;}}}
 return true;
}
bool plz_layout_adjust(PlzLayoutSpec*s,size_t i,int direction){
 if(!s||!direction||i>=FIELD_COUNT)return false;
 PlzLayoutSpec candidate=*s;int step=i>=10&&i<26?10:i==4?5:i==3||i==6?2:1;
 int n=i==0?!s->enabled:plz_layout_field_value(s,i)+(direction>0?step:-step);
 if(!set(&candidate,i,n)||!plz_layout_valid(&candidate))return false;
 *s=candidate;return true;
}
PlzLayoutResult plz_layout_read(const char*file,PlzLayoutSpec*out){
 if(!file||!out)return PLZ_LAYOUT_IO;
 struct stat st;if(plz_config_stat(file,&st))return errno==ENOENT?PLZ_LAYOUT_MISSING:PLZ_LAYOUT_IO;
 if(!S_ISREG(st.st_mode)||st.st_size<=0||st.st_size>MAX_TEXT)return PLZ_LAYOUT_INVALID;
 FILE*f=fopen(file,"rb");if(!f)return PLZ_LAYOUT_IO;char b[MAX_TEXT+1];size_t n=fread(b,1,MAX_TEXT,f);bool ok=fgetc(f)==EOF&&!ferror(f);if(fclose(f))ok=false;
 if(!ok||n==0||memchr(b,0,n))return PLZ_LAYOUT_INVALID;
 b[n]=0;PlzLayoutSpec s;plz_layout_defaults(&s);uint32_t seen=0;bool version=false;
 char*line=b;while(*line){
  char*end=strchr(line,'\n');if(end)*end=0;
  size_t len=strlen(line);if(len&&line[len-1]=='\r')line[--len]=0;
  if(*line&&*line!='#'){
   char*eq=strchr(line,'=');if(!eq||eq==line||!eq[1])return PLZ_LAYOUT_INVALID;*eq=0;
   errno=0;char*last=NULL;long value=strtol(eq+1,&last,10);if(errno||*last||value<0||value>INT_MAX)return PLZ_LAYOUT_INVALID;
   if(!strcmp(line,"version")){if(version||value!=1)return PLZ_LAYOUT_INVALID;version=true;}
   else{size_t i;for(i=0;i<FIELD_COUNT;i++)if(!strcmp(keys[i],line))break;if(i==FIELD_COUNT||(seen&(1u<<i))||!set(&s,i,(int)value))return PLZ_LAYOUT_INVALID;seen|=1u<<i;}
  }
  if(!end)break;
  line=end+1;
 }
 if(!version||!plz_layout_valid(&s))return PLZ_LAYOUT_INVALID;
 *out=s;return PLZ_LAYOUT_OK;
}
static bool path(char*out,const char*d,const char*n){if(!d||!*d)return false;
#ifdef __SWITCH__
 if(strcmp(d,"sdmc:/switch/Plaza-NX2/config"))return false;
#endif
 struct stat s;if(plz_config_stat(d,&s)||!S_ISDIR(s.st_mode))return false;int ret=snprintf(out,2048,"%s/%s",d,n);return ret>0&&ret<2048;}
PlzLayoutResult plz_layout_load(const char*d,PlzLayoutSpec*out){
 char p[2048],bak[2048],tmp[2048];if(!out||!path(p,d,"layout.v1")||!path(bak,d,"layout.v1.bak")||!path(tmp,d,"layout.v1.tmp"))return PLZ_LAYOUT_IO;
 PlzLayoutResult r=plz_layout_read(p,out);if(r!=PLZ_LAYOUT_MISSING&&r!=PLZ_LAYOUT_INVALID)return r;
 PlzLayoutResult b=plz_layout_read(bak,out);if(b==PLZ_LAYOUT_OK)return b;
 if(r==PLZ_LAYOUT_MISSING&&b==PLZ_LAYOUT_MISSING&&plz_layout_read(tmp,out)==PLZ_LAYOUT_OK)return PLZ_LAYOUT_OK;
 return b==PLZ_LAYOUT_MISSING?r:b;
}
static PlzReplaceState layout_validate_generation(const char*p){
 PlzLayoutSpec x;PlzLayoutResult r=plz_layout_read(p,&x);
 return r==PLZ_LAYOUT_OK?PLZ_REPLACE_VALID:r==PLZ_LAYOUT_MISSING?PLZ_REPLACE_MISSING:r==PLZ_LAYOUT_INVALID?PLZ_REPLACE_INVALID:PLZ_REPLACE_IO;
}
PlzLayoutResult plz_layout_save(const char*d,const PlzLayoutSpec*s){
 char p[2048],bak[2048],tmp[2048],quarantine[2048];if(!plz_layout_valid(s)||!path(p,d,"layout.v1")||!path(bak,d,"layout.v1.bak")||
    !path(tmp,d,"layout.v1.tmp")||!path(quarantine,d,"layout.v1.corrupt"))return PLZ_LAYOUT_INVALID;
 PlzReplaceState prepared=plz_config_prepare(d,p,bak,tmp,quarantine,layout_validate_generation);
 if(prepared!=PLZ_REPLACE_VALID)return prepared==PLZ_REPLACE_INVALID?PLZ_LAYOUT_INVALID:PLZ_LAYOUT_IO;
 FILE*f=fopen(tmp,"wbx");if(!f)return PLZ_LAYOUT_IO;
 bool ok=fprintf(f,"version=1\n")>0;
 for(size_t i=0;i<FIELD_COUNT&&ok;i++)ok=fprintf(f,"%s=%d\n",keys[i],plz_layout_field_value(s,i))>0;
 if(ok&&fflush(f))ok=false;
 if(ok&&fsync(fileno(f)))ok=false;
 if(fclose(f))ok=false;
 if(!ok){remove(tmp);return PLZ_LAYOUT_IO;}
 return plz_config_commit(d,p,bak,tmp,quarantine,layout_validate_generation)?PLZ_LAYOUT_OK:PLZ_LAYOUT_IO;
}
static void rect(const PlzPaint*p,int x,int y,int w,int h,int r,uint32_t c){p->rect(p->ctx,(PlzRect){x,y,w,h},r,c);}
static void txt(const PlzPaint*p,int x,int y,int w,int h,int sz,uint32_t c,const char*s){p->text(p->ctx,(PlzRect){x,y,w,h},sz,c,PLZ_TEXT_LEFT,s);}
void plz_layout_editor_paint(const PlzLayoutSpec*s,size_t selected,bool invalid,const PlzPaint*p,PlzStyle st,const PlzCustomColors*pal){
 if(!s||!p||!p->text||!p->rect||selected>=FIELD_COUNT)return;
 uint32_t bg=plz_theme_color(st,pal,PLZ_BG),surface=plz_theme_color(st,pal,PLZ_SURFACE),text=plz_theme_color(st,pal,PLZ_TEXT),accent=plz_theme_color(st,pal,PLZ_ACCENT);
 rect(p,0,0,1280,720,0,bg);txt(p,65,21,1150,52,32,text,"Plaza-NX2 / Layout editor");
 size_t start=(selected/8)*8;
 for(size_t i=start;i<FIELD_COUNT&&i<start+8;i++){
  int y=90+(int)(i-start)*61;rect(p,65,y,1150,55,12,i==selected?accent:surface);rect(p,69,y+4,1142,47,9,surface);
  txt(p,88,y+6,820,43,21,text,labels[i]);char value[40];if(i==0)snprintf(value,sizeof value,"%s",s->enabled?"On":"Off");else snprintf(value,sizeof value,"%d",plz_layout_field_value(s,i));txt(p,930,y+6,260,43,21,text,value);
 }
 if(invalid)txt(p,65,594,1150,32,18,text,"Invalid geometry rejected: keep fields separate and tiles usable.");
 txt(p,65,655,1150,38,18,text,"Up/Down Select   Left/Right Adjust   X Reload custom file   Y Reset   A Save   B Cancel");
}
