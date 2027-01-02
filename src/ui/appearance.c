/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "appearance.h"
#include "background.h"
#include "../core/config_replace.h"
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#define SIZE (8u+4u+PLZ_STYLE_COUNT*(4u+PLZ_COLOR_COUNT*4u)+4u)
#define PATH_CAP 2048
#define FILE_NAME "plz-appearance.v1"
#define BACKUP FILE_NAME ".bak"
#define TEMP FILE_NAME ".tmp"
#define BACK_TEMP FILE_NAME ".bak.tmp"
#define QUARANTINE FILE_NAME ".corrupt"
void plz_appearance_defaults(PlzAppearance*a){if(a){memset(a,0,sizeof*a);a->style=PLZ_SWITCH_2;}}
bool plz_appearance_style(PlzAppearance*a,PlzStyle s){if(!a||(unsigned)s>=PLZ_STYLE_COUNT)return false;a->style=s;return true;}
bool plz_appearance_palette_preview(const PlzAppearance*source,unsigned choice,PlzAppearance*out){
 if(!source||!out||(unsigned)source->style>=PLZ_STYLE_COUNT||choice>3)return false;
 PlzAppearance copy=*source;PlzCustomColors*c=&copy.palettes[copy.style];
 static const char*const colors[2][PLZ_COLOR_COUNT]={{"#F4F5F7","#FFFFFF","#252C39","#337CE5","#647287"},{"#242528","#34363B","#F5F6F7","#19D0C3","#A8AAB1"}};
 if(choice==3)*c=(PlzCustomColors){0};
 else if(choice)for(unsigned i=0;i<PLZ_COLOR_COUNT;i++)if(!plz_custom_color_set(c,(PlzColorSlot)i,colors[choice-1][i]))return false;
 *out=copy;return true;
}
void plz_color_editor_start(PlzColorEditor*e){if(e)*e=(PlzColorEditor){PLZ_BG,0};}
void plz_color_editor_slot(PlzColorEditor*e,int d){if(e&&d)e->slot=(PlzColorSlot)(((unsigned)e->slot+PLZ_COLOR_COUNT+(d<0?-1:1))%PLZ_COLOR_COUNT);}
void plz_color_editor_channel(PlzColorEditor*e,int d){if(e&&d)e->channel=(e->channel+3+(d<0?-1:1))%3;}
bool plz_color_editor_adjust(PlzAppearance*a,const PlzColorEditor*e,int d){
 if(!a||!e||(unsigned)a->style>=PLZ_STYLE_COUNT||(unsigned)e->slot>=PLZ_COLOR_COUNT||e->channel>=3||!d)return false;
 PlzCustomColors*c=&a->palettes[a->style];uint32_t color=plz_theme_color(a->style,c,e->slot);unsigned shift=(2-e->channel)*8;
 int64_t value=(int64_t)((color>>shift)&255u)+d;if(value<0)value=0;if(value>255)value=255;
 c->color[e->slot]=(color&~(255u<<shift))|((uint32_t)value<<shift);c->mask|=1u<<e->slot;return true;
}
void plz_color_editor_reset(PlzAppearance*a,const PlzColorEditor*e){if(a&&e&&(unsigned)a->style<PLZ_STYLE_COUNT)plz_custom_color_clear(&a->palettes[a->style],e->slot);}
static const PlzRect color_save={65,619,355,50},color_reset={462,619,355,50},color_cancel={859,619,355,50};
static PlzRect color_slot_rect(unsigned i){return(PlzRect){68,148+(int)i*85,498,69};}
static PlzRect color_channel_rect(unsigned i){return(PlzRect){633,312+(int)i*82,565,53};}
static PlzRect color_slider_rect(unsigned i){return(PlzRect){770,312+(int)i*82,335,53};}
static bool color_hit(PlzRect r,int x,int y){return x>=r.x&&y>=r.y&&x<r.x+r.w&&y<r.y+r.h;}
PlzColorPointerAction plz_color_editor_pointer(PlzAppearance*a,PlzColorEditor*e,int x,int y){
 if(!a||!e||(unsigned)a->style>=PLZ_STYLE_COUNT||(unsigned)e->slot>=PLZ_COLOR_COUNT||e->channel>=3)return PLZ_COLOR_POINTER_NONE;
 if(color_hit(color_save,x,y))return PLZ_COLOR_POINTER_SAVE;
 if(color_hit(color_reset,x,y))return PLZ_COLOR_POINTER_RESET;
 if(color_hit(color_cancel,x,y))return PLZ_COLOR_POINTER_CANCEL;
 for(unsigned i=0;i<PLZ_COLOR_COUNT;i++)if(color_hit(color_slot_rect(i),x,y)){e->slot=(PlzColorSlot)i;return PLZ_COLOR_POINTER_EDIT;}
 for(unsigned i=0;i<3;i++)if(color_hit(color_channel_rect(i),x,y)){
  e->channel=i;PlzRect bar=color_slider_rect(i);
  if(color_hit(bar,x,y)){unsigned target=(unsigned)((x-bar.x)*255+(bar.w-1)/2)/(unsigned)(bar.w-1);uint32_t color=plz_theme_color(a->style,&a->palettes[a->style],e->slot);int current=(int)((color>>((2-i)*8))&255u);if((int)target!=current)(void)plz_color_editor_adjust(a,e,(int)target-current);}
  return PLZ_COLOR_POINTER_EDIT;
 }
 return PLZ_COLOR_POINTER_NONE;
}
static void rect(const PlzPaint*p,int x,int y,int w,int h,int r,uint32_t c){p->rect(p->ctx,(PlzRect){x,y,w,h},r,c);}
static void label(const PlzPaint*p,int x,int y,int w,int h,int size,uint32_t c,PlzTextAlign align,const char*s){p->text(p->ctx,(PlzRect){x,y,w,h},size,c,align,s);}
void plz_color_editor_paint(const PlzAppearance*a,const PlzColorEditor*e,const PlzPaint*p){
 if(!a||!e||!p||!p->rect||!p->text||(unsigned)a->style>=PLZ_STYLE_COUNT||(unsigned)e->slot>=PLZ_COLOR_COUNT||e->channel>=3)return;
 static const char*n[]={"Background","Cards / surfaces","Text","Accent / selection","Secondary text"};
 static const char*rgb[]={"Red","Green","Blue"};
 static const uint32_t chan[]={0xe44f5d,0x33b875,0x3689dc};
 const PlzCustomColors*c=&a->palettes[a->style];
 const uint32_t dark=0x17202f, surface=0x273548,text=0xf8fafc,dim=0x9caec6,active=0x59bdff;
 rect(p,0,0,1280,720,0,dark);label(p,58,18,1160,52,32,text,PLZ_TEXT_LEFT,"Customize menu colors");
 label(p,58,76,1160,30,18,dim,PLZ_TEXT_LEFT,plz_style_name(a->style));
 rect(p,52,126,530,465,18,surface);rect(p,606,126,622,465,18,surface);
 for(unsigned i=0;i<PLZ_COLOR_COUNT;i++){PlzRect slot=color_slot_rect(i);int y=slot.y;bool selected=i==(unsigned)e->slot;rect(p,slot.x,y,slot.w,slot.h,12,selected?active:dark);
  uint32_t tc=selected?dark:text,swatch=plz_theme_color(a->style,c,(PlzColorSlot)i);
  rect(p,81,y+12,68,45,7,swatch);label(p,161,y+7,282,32,20,tc,PLZ_TEXT_LEFT,n[i]);
  char code[20];snprintf(code,sizeof code,"#%06X",swatch);label(p,161,y+40,282,21,15,tc,PLZ_TEXT_LEFT,code);
  label(p,445,y+7,109,55,14,tc,PLZ_TEXT_RIGHT,c->mask&(1u<<i)?"Custom":"Default");
 }
 uint32_t chosen=plz_theme_color(a->style,c,e->slot);rect(p,636,149,562,104,14,chosen);
 char code[20];snprintf(code,sizeof code,"#%06X",chosen);label(p,641,259,552,32,24,text,PLZ_TEXT_CENTER,code);
 for(unsigned i=0;i<3;i++){unsigned v=(chosen>>((2-i)*8))&255u;PlzRect bar=color_slider_rect(i);int y=bar.y;
  label(p,633,y,125,34,21,i==e->channel?active:text,PLZ_TEXT_LEFT,rgb[i]);
  rect(p,bar.x,y+8,bar.w,19,10,dark);if(v)rect(p,bar.x,y+8,(int)((unsigned)bar.w*v/255),19,10,chan[i]);
  int thumb=bar.x+(int)((unsigned)(bar.w-12)*v/255);rect(p,thumb,y+3,12,29,6,text);rect(p,thumb+3,y+6,6,23,3,i==e->channel?active:chan[i]);
  char value[8];snprintf(value,sizeof value,"%u",v);label(p,1120,y,81,34,20,text,PLZ_TEXT_RIGHT,value);
 }
 rect(p,color_save.x,color_save.y,color_save.w,color_save.h,10,active);label(p,color_save.x,color_save.y,color_save.w,color_save.h,23,dark,PLZ_TEXT_CENTER,"A Save colors");
 rect(p,color_reset.x,color_reset.y,color_reset.w,color_reset.h,10,surface);label(p,color_reset.x,color_reset.y,color_reset.w,color_reset.h,23,text,PLZ_TEXT_CENTER,"X Reset slot");
 rect(p,color_cancel.x,color_cancel.y,color_cancel.w,color_cancel.h,10,surface);label(p,color_cancel.x,color_cancel.y,color_cancel.w,color_cancel.h,23,text,PLZ_TEXT_CENTER,"B Cancel");
 label(p,58,677,1160,25,15,dim,PLZ_TEXT_CENTER,"Tap slider / Left-Right adjust | Up-Down slot | L/R channel | Current style only");
}
static uint32_t hash(const unsigned char*b,size_t n){uint32_t h=2166136261u;for(size_t i=0;i<n;i++){h^=b[i];h*=16777619u;}return h;}
static void put(unsigned char*b,uint32_t n){for(unsigned i=0;i<4;i++)b[i]=(unsigned char)(n>>(8*i));}
static uint32_t get(const unsigned char*b){return (uint32_t)b[0]|((uint32_t)b[1]<<8)|((uint32_t)b[2]<<16)|((uint32_t)b[3]<<24);}
static bool valid(const PlzAppearance*a){
 if(!a||(unsigned)a->style>=PLZ_STYLE_COUNT)return false;
 for(unsigned i=0;i<PLZ_STYLE_COUNT;i++){const PlzCustomColors*c=&a->palettes[i];if(c->mask>>PLZ_COLOR_COUNT)return false;for(unsigned j=0;j<PLZ_COLOR_COUNT;j++)if(c->color[j]>0xffffff)return false;}return true;
}
static void encode(const PlzAppearance*a,unsigned char*b){
 memcpy(b,"PLZPA001",8);put(b+8,(uint32_t)a->style);size_t pos=12;
 for(unsigned i=0;i<PLZ_STYLE_COUNT;i++){const PlzCustomColors*c=&a->palettes[i];put(b+pos,c->mask);pos+=4;for(unsigned j=0;j<PLZ_COLOR_COUNT;j++){put(b+pos,c->color[j]);pos+=4;}}
 put(b+pos,hash(b,pos));
}
static bool decode(const unsigned char*b,PlzAppearance*a){
 if(memcmp(b,"PLZPA001",8)||get(b+SIZE-4)!=hash(b,SIZE-4)||get(b+8)>=PLZ_STYLE_COUNT)return false;
 PlzAppearance x={0};x.style=(PlzStyle)get(b+8);size_t pos=12;
 for(unsigned i=0;i<PLZ_STYLE_COUNT;i++){x.palettes[i].mask=get(b+pos);pos+=4;for(unsigned j=0;j<PLZ_COLOR_COUNT;j++){x.palettes[i].color[j]=get(b+pos);pos+=4;}}
 if(!valid(&x))return false;
 *a=x;return true;
}
static bool directory(const char*d){struct stat st;
#ifdef __SWITCH__
 if(!d||strcmp(d,"sdmc:/switch/Plaza-NX2/config"))return false;
#endif
 return d&&*d&&strlen(d)<PATH_CAP-40&&!plz_config_stat(d,&st)&&S_ISDIR(st.st_mode);
}
static bool name(char*out,const char*d,const char*n){int v=snprintf(out,PATH_CAP,"%s%s%s",d,d[strlen(d)-1]=='/'?"":"/",n);return v>0&&v<PATH_CAP;}
static PlzAppearanceResult state(const char*p){struct stat s;if(plz_config_stat(p,&s))return errno==ENOENT?PLZ_APPEAR_MISSING:PLZ_APPEAR_IO;return S_ISREG(s.st_mode)?PLZ_APPEAR_OK:PLZ_APPEAR_INVALID;}
static PlzAppearanceResult read_config(const char*p,PlzAppearance*a){
 PlzAppearanceResult st=state(p);if(st!=PLZ_APPEAR_OK)return st;
 FILE*f=fopen(p,"rb");if(!f)return PLZ_APPEAR_IO;
 unsigned char b[SIZE];bool ok=fread(b,1,sizeof b,f)==sizeof b&&fgetc(f)==EOF&&!ferror(f);
 bool io=ferror(f);if(fclose(f))io=true;
 if(io)return PLZ_APPEAR_IO;
 return ok&&decode(b,a)?PLZ_APPEAR_OK:PLZ_APPEAR_INVALID;
}
static bool write_exclusive(const char*p,const PlzAppearance*a){
 if(state(p)!=PLZ_APPEAR_MISSING)return false;
 FILE*f=fopen(p,"wbx");if(!f)return false;
 unsigned char b[SIZE];encode(a,b);bool ok=fwrite(b,1,sizeof b,f)==sizeof b&&fflush(f)==0;
 if(ok&&fsync(fileno(f)))ok=false;
 if(fclose(f))ok=false;
 if(!ok)remove(p);
 return ok;
}
PlzAppearanceResult plz_appearance_load(PlzAppearance*a,const char*d){
 char p[PATH_CAP],backup[PATH_CAP],tmp[PATH_CAP];if(!a||!directory(d)||!name(p,d,FILE_NAME)||!name(backup,d,BACKUP)||!name(tmp,d,TEMP))return PLZ_APPEAR_IO;
 PlzAppearance x;PlzAppearanceResult r=read_config(p,&x);
 if(r==PLZ_APPEAR_OK){*a=x;return r;}if(r!=PLZ_APPEAR_INVALID&&r!=PLZ_APPEAR_MISSING)return r;
 PlzAppearanceResult b=read_config(backup,&x);if(b==PLZ_APPEAR_OK){*a=x;return PLZ_APPEAR_BACKUP;}
 if(r==PLZ_APPEAR_MISSING&&b==PLZ_APPEAR_MISSING&&read_config(tmp,&x)==PLZ_APPEAR_OK){*a=x;return PLZ_APPEAR_BACKUP;}
 return b==PLZ_APPEAR_MISSING?r:b;
}
static PlzReplaceState appearance_validate_generation(const char*p){
 PlzAppearance x;PlzAppearanceResult r=read_config(p,&x);
 return r==PLZ_APPEAR_OK?PLZ_REPLACE_VALID:r==PLZ_APPEAR_MISSING?PLZ_REPLACE_MISSING:r==PLZ_APPEAR_INVALID?PLZ_REPLACE_INVALID:PLZ_REPLACE_IO;
}
PlzAppearanceResult plz_appearance_save(const PlzAppearance*a,const char*d){
 char p[PATH_CAP],backup[PATH_CAP],tmp[PATH_CAP],legacy[PATH_CAP],quarantine[PATH_CAP];
 if(!valid(a)||!directory(d)||!name(p,d,FILE_NAME)||!name(backup,d,BACKUP)||!name(tmp,d,TEMP)||
    !name(legacy,d,BACK_TEMP)||!name(quarantine,d,QUARANTINE))return PLZ_APPEAR_IO;
 if(state(legacy)!=PLZ_APPEAR_MISSING)return PLZ_APPEAR_IO;
 PlzReplaceState prepared=plz_config_prepare(d,p,backup,tmp,quarantine,appearance_validate_generation);
 if(prepared!=PLZ_REPLACE_VALID)return prepared==PLZ_REPLACE_INVALID?PLZ_APPEAR_INVALID:PLZ_APPEAR_IO;
 if(!write_exclusive(tmp,a))return PLZ_APPEAR_IO;
 return plz_config_commit(d,p,backup,tmp,quarantine,appearance_validate_generation)?PLZ_APPEAR_OK:PLZ_APPEAR_IO;
}

/* Fixed filenames, same bounded checksummed data format. No fallback or recovery
 * mutation on reading a preset; a bad preset must be visibly rejected. */
static bool preset_name(char*out,const char*d,PlzStyle style){
 if((unsigned)style>=PLZ_STYLE_COUNT||!directory(d))return false;
 char file[48];snprintf(file,sizeof file,"plz-palette-preset-%u.v1",(unsigned)style);
 return name(out,d,file);
}
PlzAppearanceResult plz_palette_preset_read(const char*d,PlzStyle style,PlzCustomColors*out){
 char path[PATH_CAP];PlzAppearance a;
 if(!out||!preset_name(path,d,style))return PLZ_APPEAR_IO;
 PlzAppearanceResult r=read_config(path,&a);
 if(r==PLZ_APPEAR_OK){if(a.style!=style)return PLZ_APPEAR_INVALID;*out=a.palettes[style];}
 return r;
}
PlzAppearanceResult plz_palette_preset_save(const char*d,const PlzAppearance*a){
 char path[PATH_CAP];
 if(!valid(a)||!preset_name(path,d,a->style))return PLZ_APPEAR_IO;
 PlzAppearanceResult r=state(path);
 if(r==PLZ_APPEAR_OK)return PLZ_APPEAR_EXISTS;
 if(r!=PLZ_APPEAR_MISSING)return r;
 PlzAppearance saved;plz_appearance_defaults(&saved);saved.style=a->style;
 saved.palettes[a->style]=a->palettes[a->style];
 return write_exclusive(path,&saved)?PLZ_APPEAR_OK:PLZ_APPEAR_IO;
}

#define WALLPAPER_FILE "plz-wallpaper-choices.v1"
#define WALLPAPER_BYTES (8u+PLZ_STYLE_COUNT+4u)
static bool choices_valid(const PlzWallpaperChoices*c){
 if(!c)return false;
 for(unsigned i=0;i<PLZ_STYLE_COUNT;i++)if(c->slots[i]>PLZ_WALLPAPER_SLOTS)return false;
 return true;
}
static PlzAppearanceResult choices_read(const char*p,PlzWallpaperChoices*out){
 PlzAppearanceResult r=state(p);if(r!=PLZ_APPEAR_OK)return r;
 FILE*f=fopen(p,"rb");if(!f)return PLZ_APPEAR_IO;
 unsigned char b[WALLPAPER_BYTES];bool ok=fread(b,1,sizeof b,f)==sizeof b&&fgetc(f)==EOF&&!ferror(f);
 bool io=ferror(f);if(fclose(f))io=true;if(io)return PLZ_APPEAR_IO;
 if(!ok||memcmp(b,"PLZWAL01",8)||get(b+8+PLZ_STYLE_COUNT)!=hash(b,8+PLZ_STYLE_COUNT))return PLZ_APPEAR_INVALID;
 PlzWallpaperChoices c;memcpy(c.slots,b+8,PLZ_STYLE_COUNT);if(!choices_valid(&c))return PLZ_APPEAR_INVALID;
 if(out)*out=c;
 return PLZ_APPEAR_OK;
}
PlzAppearanceResult plz_wallpaper_choices_load(const char*d,PlzWallpaperChoices*out){
 char p[PATH_CAP],backup[PATH_CAP],tmp[PATH_CAP];
 if(!out||!directory(d)||!name(p,d,WALLPAPER_FILE)||!name(backup,d,WALLPAPER_FILE ".bak")||!name(tmp,d,WALLPAPER_FILE ".tmp"))return PLZ_APPEAR_IO;
 PlzAppearanceResult r=choices_read(p,out);if(r==PLZ_APPEAR_OK)return r;
 if(r!=PLZ_APPEAR_INVALID&&r!=PLZ_APPEAR_MISSING)return r;
 PlzAppearanceResult b=choices_read(backup,out);
 if(b==PLZ_APPEAR_OK)return PLZ_APPEAR_BACKUP;
 if(r==PLZ_APPEAR_MISSING&&b==PLZ_APPEAR_MISSING&&choices_read(tmp,out)==PLZ_APPEAR_OK)return PLZ_APPEAR_BACKUP;
 return b==PLZ_APPEAR_MISSING?r:b;
}
static PlzReplaceState choices_validate(const char*p){
 PlzAppearanceResult r=choices_read(p,NULL);
 return r==PLZ_APPEAR_OK?PLZ_REPLACE_VALID:r==PLZ_APPEAR_MISSING?PLZ_REPLACE_MISSING:r==PLZ_APPEAR_INVALID?PLZ_REPLACE_INVALID:PLZ_REPLACE_IO;
}
PlzAppearanceResult plz_wallpaper_choices_save(const char*d,const PlzWallpaperChoices*c){
 char p[PATH_CAP],backup[PATH_CAP],tmp[PATH_CAP],q[PATH_CAP];
 if(!choices_valid(c)||!directory(d)||!name(p,d,WALLPAPER_FILE)||!name(backup,d,WALLPAPER_FILE ".bak")||!name(tmp,d,WALLPAPER_FILE ".tmp")||!name(q,d,WALLPAPER_FILE ".corrupt"))return PLZ_APPEAR_IO;
 PlzReplaceState prep=plz_config_prepare(d,p,backup,tmp,q,choices_validate);
 if(prep!=PLZ_REPLACE_VALID)return prep==PLZ_REPLACE_INVALID?PLZ_APPEAR_INVALID:PLZ_APPEAR_IO;
 FILE*f=fopen(tmp,"wbx");if(!f)return PLZ_APPEAR_IO;
 unsigned char b[WALLPAPER_BYTES];memcpy(b,"PLZWAL01",8);memcpy(b+8,c->slots,PLZ_STYLE_COUNT);put(b+8+PLZ_STYLE_COUNT,hash(b,8+PLZ_STYLE_COUNT));
 bool ok=fwrite(b,1,sizeof b,f)==sizeof b&&fflush(f)==0;
 if(ok&&fsync(fileno(f)))ok=false;
 if(fclose(f))ok=false;
 if(!ok){remove(tmp);return PLZ_APPEAR_IO;}
 return plz_config_commit(d,p,backup,tmp,q,choices_validate)?PLZ_APPEAR_OK:PLZ_APPEAR_IO;
}
