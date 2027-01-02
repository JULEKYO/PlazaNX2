#define _POSIX_C_SOURCE 200809L
#include "appearance.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
static void rect(void*ctx,PlzRect r,int radius,uint32_t color){(void)color;(void)radius;assert(r.w>0&&r.h>0&&r.x>=0&&r.y>=0&&r.x+r.w<=1280&&r.y+r.h<=720);(*(unsigned*)ctx)++;}
static void text(void*ctx,PlzRect r,int font,uint32_t c,PlzTextAlign a,const char*t){(void)c;(void)a;assert(font>0&&t);rect(ctx,r,0,c);}
int main(void){
 char dir[]="/tmp/plz-appearance-XXXXXX";assert(mkdtemp(dir));char main_path[1024],back[1024],temp[1024];snprintf(main_path,sizeof main_path,"%s/plz-appearance.v1",dir);snprintf(back,sizeof back,"%s/plz-appearance.v1.bak",dir);snprintf(temp,sizeof temp,"%s/plz-appearance.v1.tmp",dir);
 PlzAppearance a,b;plz_appearance_defaults(&a);plz_appearance_defaults(&b);
 assert(plz_appearance_load(&a,dir)==PLZ_APPEAR_MISSING&&access(main_path,F_OK)<0);
 assert(plz_appearance_style(&a,PLZ_WII));
 PlzColorEditor e;plz_color_editor_start(&e);uint32_t orig=plz_theme_color(a.style,NULL,PLZ_BG);
 assert(plz_color_editor_adjust(&a,&e,-32));uint32_t changed=plz_theme_color(a.style,&a.palettes[a.style],PLZ_BG);assert(changed!=orig);
 plz_color_editor_slot(&e,1);assert(e.slot==PLZ_SURFACE);plz_color_editor_channel(&e,1);assert(e.channel==1);
 assert(plz_color_editor_adjust(&a,&e,-999));assert((plz_theme_color(a.style,&a.palettes[a.style],PLZ_SURFACE)>>8&255)==0);
 assert(plz_color_editor_adjust(&a,&e,999));assert((plz_theme_color(a.style,&a.palettes[a.style],PLZ_SURFACE)>>8&255)==255);
 plz_color_editor_reset(&a,&e);assert(!(a.palettes[PLZ_WII].mask&(1u<<PLZ_SURFACE)));
 assert(plz_appearance_style(&a,PLZ_SWITCH_2));assert(a.palettes[a.style].mask==0);
 assert(plz_custom_color_set(&a.palettes[a.style],PLZ_ACCENT,"#FFB84C"));
 PlzAppearance before=a,preview;
 for(unsigned style=0;style<PLZ_STYLE_COUNT;style++){
  a.style=(PlzStyle)style;PlzAppearance original=a;
  for(unsigned choice=0;choice<4;choice++){
   assert(plz_appearance_palette_preview(&a,choice,&preview));assert(!memcmp(&a,&original,sizeof a)&&preview.style==a.style);
   for(unsigned j=0;j<PLZ_STYLE_COUNT;j++)if(j!=style)assert(!memcmp(&preview.palettes[j],&a.palettes[j],sizeof(PlzCustomColors)));
   if(choice==1)assert(plz_theme_color(a.style,&preview.palettes[style],PLZ_BG)==0xf4f5f7);
   else if(choice==2)assert(plz_theme_color(a.style,&preview.palettes[style],PLZ_BG)==0x242528);
   else if(choice==3)assert(preview.palettes[style].mask==0);
   else assert(!memcmp(&preview,&a,sizeof a));
  }
  assert(!plz_appearance_palette_preview(&a,4,&preview));
 }
 /* Six independent bounded snapshot slots; no overwrite, malformed read,
    mismatched style or unrelated save/config mutation. */
 for(unsigned style=0;style<PLZ_STYLE_COUNT;style++){
  PlzAppearance draft=before;draft.style=(PlzStyle)style;
  assert(plz_custom_color_set(&draft.palettes[style],PLZ_BG,"#123456"));
  PlzCustomColors got={0};char path[1024];snprintf(path,sizeof path,"%s/plz-palette-preset-%u.v1",dir,style);
  assert(plz_palette_preset_read(dir,draft.style,&got)==PLZ_APPEAR_MISSING);
  assert(plz_palette_preset_save(dir,&draft)==PLZ_APPEAR_OK);
  assert(plz_palette_preset_read(dir,draft.style,&got)==PLZ_APPEAR_OK&&got.color[PLZ_BG]==0x123456);
  assert(plz_custom_color_set(&draft.palettes[style],PLZ_BG,"#ABCDEF"));
  assert(plz_palette_preset_save(dir,&draft)==PLZ_APPEAR_EXISTS);
  assert(plz_palette_preset_read(dir,draft.style,&got)==PLZ_APPEAR_OK&&got.color[PLZ_BG]==0x123456);
  FILE *bad=fopen(path,"ab");assert(bad&&fputc(0,bad)==0&&!fclose(bad));PlzCustomColors unchanged=got;
  assert(plz_palette_preset_read(dir,draft.style,&got)==PLZ_APPEAR_INVALID&&!memcmp(&got,&unchanged,sizeof got));
  assert(plz_palette_preset_save(dir,&draft)==PLZ_APPEAR_EXISTS);assert(!unlink(path));
  assert(!symlink("/dev/null",path));assert(plz_palette_preset_read(dir,draft.style,&got)==PLZ_APPEAR_INVALID);
  assert(plz_palette_preset_save(dir,&draft)==PLZ_APPEAR_INVALID);assert(!unlink(path));
 }
 a=before;assert(access(main_path,F_OK)<0);
 /* Same hit rectangles as painter: absolute RGB range, explicit commands,
    inactive gaps, no mutation to live/saved palette or another style. */
 PlzAppearance draft=a;PlzColorEditor pointer;plz_color_editor_start(&pointer);
 assert(plz_color_editor_pointer(&draft,&pointer,937,339)==PLZ_COLOR_POINTER_EDIT&&pointer.channel==0);
 assert(plz_color_editor_pointer(&draft,&pointer,1104,421)==PLZ_COLOR_POINTER_EDIT&&pointer.channel==1);
 assert(plz_color_editor_pointer(&draft,&pointer,770,503)==PLZ_COLOR_POINTER_EDIT&&pointer.channel==2);
 assert(plz_theme_color(draft.style,&draft.palettes[draft.style],PLZ_BG)==0x80ff00);
 assert(plz_color_editor_pointer(&draft,&pointer,640,644)==PLZ_COLOR_POINTER_RESET);
 plz_color_editor_reset(&draft,&pointer);assert(!(draft.palettes[draft.style].mask&(1u<<PLZ_BG)));
 assert(plz_color_editor_pointer(&draft,&pointer,200,644)==PLZ_COLOR_POINTER_SAVE&&plz_color_editor_pointer(&draft,&pointer,1000,644)==PLZ_COLOR_POINTER_CANCEL);
 assert(plz_color_editor_pointer(&draft,&pointer,605,600)==PLZ_COLOR_POINTER_NONE&&access(main_path,F_OK)<0);
 assert(!memcmp(&a,&before,sizeof a));for(unsigned i=0;i<PLZ_STYLE_COUNT;i++)if(i!=(unsigned)a.style)assert(!memcmp(&a.palettes[i],&draft.palettes[i],sizeof(PlzCustomColors)));


 unsigned cmds=0;PlzPaint paint={rect,text,&cmds,NULL};plz_color_editor_paint(&a,&e,&paint);assert(cmds>30);
 assert(plz_color_editor_pointer(&draft,&pointer,770,339)==PLZ_COLOR_POINTER_EDIT);plz_color_editor_paint(&draft,&pointer,&paint);
 assert(plz_appearance_save(&a,dir)==PLZ_APPEAR_OK);assert(!access(main_path,F_OK));
 assert(plz_appearance_load(&b,dir)==PLZ_APPEAR_OK);
 assert(b.style==PLZ_SWITCH_2&&b.palettes[PLZ_SWITCH_2].color[PLZ_ACCENT]==0xffb84c&&b.palettes[PLZ_WII].color[PLZ_BG]==changed);
 assert(plz_appearance_style(&a,PLZ_DS));assert(plz_appearance_save(&a,dir)==PLZ_APPEAR_OK);assert(!access(back,F_OK));
 FILE*f=fopen(main_path,"wb");assert(f&&fputs("bad",f)>=0&&!fclose(f));
 assert(plz_appearance_load(&b,dir)==PLZ_APPEAR_BACKUP&&b.style==PLZ_SWITCH_2);
 assert(plz_appearance_save(&b,dir)==PLZ_APPEAR_OK);
 assert(plz_appearance_load(&a,dir)==PLZ_APPEAR_OK&&a.style==PLZ_SWITCH_2);
 f=fopen(temp,"wb");assert(f&&fputs("other",f)>=0&&!fclose(f));assert(plz_appearance_save(&a,dir)==PLZ_APPEAR_IO);assert(!unlink(temp));
 char corrupt[1024];snprintf(corrupt,sizeof corrupt,"%s/plz-appearance.v1.corrupt",dir);f=fopen(corrupt,"rb");char marker[4]={0};assert(f&&fread(marker,1,3,f)==3&&!fclose(f)&&!strcmp(marker,"bad"));
 PlzWallpaperChoices choices={0},loaded={0};
 assert(plz_wallpaper_choices_load(dir,&loaded)==PLZ_APPEAR_MISSING);
 for(unsigned i=0;i<PLZ_STYLE_COUNT;i++)choices.slots[i]=(unsigned char)(i+1);
 assert(plz_wallpaper_choices_save(dir,&choices)==PLZ_APPEAR_OK);
 assert(plz_wallpaper_choices_load(dir,&loaded)==PLZ_APPEAR_OK&&!memcmp(&choices,&loaded,sizeof choices));
 choices.slots[2]=0;assert(plz_wallpaper_choices_save(dir,&choices)==PLZ_APPEAR_OK);
 assert(plz_wallpaper_choices_load(dir,&loaded)==PLZ_APPEAR_OK&&!memcmp(&choices,&loaded,sizeof choices));
 choices.slots[2]=7;assert(plz_wallpaper_choices_save(dir,&choices)==PLZ_APPEAR_IO);
 char wallmain[1024],wallback[1024];snprintf(wallmain,sizeof wallmain,"%s/plz-wallpaper-choices.v1",dir);snprintf(wallback,sizeof wallback,"%s/plz-wallpaper-choices.v1.bak",dir);
 f=fopen(wallmain,"ab");assert(f&&fputc(0,f)==0&&!fclose(f));assert(plz_wallpaper_choices_load(dir,&loaded)==PLZ_APPEAR_BACKUP&&loaded.slots[2]==3);
 assert(!unlink(wallmain)&&!unlink(wallback));
 assert(!unlink(corrupt)&&!unlink(main_path)&&!unlink(back)&&!rmdir(dir));
 puts("PASS per-style RGB controller editor, clamp/reset, actual editor draw commands, versioned roundtrip, corruption recovery and temp guard");
}
