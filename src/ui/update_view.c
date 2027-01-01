/* SPDX-License-Identifier: ISC */
#include "update_view.h"
#include <stdio.h>
static void rect(const PlzPaint*p,int x,int y,int w,int h,int r,uint32_t color){p->rect(p->ctx,(PlzRect){x,y,w,h},r,color);}
static void txt(const PlzPaint*p,int x,int y,int w,int h,int size,uint32_t color,const char*s){p->text(p->ctx,(PlzRect){x,y,w,h},size,color,PLZ_TEXT_LEFT,s);}
static void heading(const PlzPaint*p,PlzStyle st,const PlzCustomColors*pal,const char*name){
 rect(p,0,0,1280,720,0,plz_theme_color(st,pal,PLZ_BG));
 txt(p,65,35,1150,60,35,plz_theme_color(st,pal,PLZ_TEXT),name);
}
void plz_settings_paint(unsigned selected,const PlzPaint*p,PlzStyle st,const PlzCustomColors*pal){
 if(!p||!p->rect||!p->text)return;
 heading(p,st,pal,"Plaza-NX2  /  Settings");
 uint32_t surface=plz_theme_color(st,pal,PLZ_SURFACE),text=plz_theme_color(st,pal,PLZ_TEXT),accent=plz_theme_color(st,pal,PLZ_ACCENT);
 const char*names[]={"Appearance","Themes","Layout","Library","Audio","Accessibility","Controls","Storage","Advanced","About"};
 const char*details[]={"Six menu styles and colors","Custom assets, wallpaper and palettes","Density and icon geometry","Categories, search and folder organization","Music and sound effects","Text, contrast, motion and input","Controller assignments and navigation","SD and device information","Updates, reload, diagnostics and exit","Project information"};
 const PlzSystemIcon glyphs[]={PLZ_SYS_THEME,PLZ_SYS_FOLDER,PLZ_SYS_LAYOUT,PLZ_SYS_LIBRARY,PLZ_SYS_AUDIO,PLZ_SYS_ACCESSIBILITY,PLZ_SYS_CONTROL,PLZ_SYS_STORAGE,PLZ_SYS_OPTIONS,PLZ_SYS_HELP};
 for(unsigned i=0;i<10;i++){int y=92+52*(int)i;rect(p,65,y,1150,47,12,i==selected?accent:surface);rect(p,69,y+3,1142,41,9,surface);plz_system_icon_paint(p,glyphs[i],(PlzRect){82,y+7,32,32},i==selected?accent:text,surface,PLZ_SYS_NORMAL);txt(p,125,y+4,315,38,21,text,names[i]);txt(p,443,y+4,745,38,17,text,details[i]);}
 txt(p,65,635,1150,40,20,text,"Up / Down  Select     A  Open     B  Back");
}
void plz_update_paint(const PlzUpdateCenter*c,const PlzPaint*p,PlzStyle st,const PlzCustomColors*pal){
 if(!c||!p||!p->rect||!p->text)return;
 heading(p,st,pal,"Plaza-NX2  /  Updates");
 uint32_t surface=plz_theme_color(st,pal,PLZ_SURFACE),text=plz_theme_color(st,pal,PLZ_TEXT),accent=plz_theme_color(st,pal,PLZ_ACCENT),muted=plz_theme_color(st,pal,PLZ_MUTED);
 for(unsigned i=0;i<PLZ_UPDATE_COUNT;i++){
  const PlzUpdateRecord*r=&c->row[i];int y=112+124*(int)i;
  rect(p,65,y,1150,112,16,i==c->selected?accent:surface);rect(p,69,y+4,1142,104,13,surface);
  txt(p,91,y+9,330,38,25,text,plz_update_name(i));
  char versions[144];snprintf(versions,sizeof versions,"Installed: %s    Latest: %s",*r->installed?r->installed:"Unknown",*r->latest?r->latest:"Not checked");
  txt(p,91,y+50,690,36,19,muted,versions);
  txt(p,795,y+17,390,69,20,text,plz_update_status(r->status));
 }
 txt(p,65,500,1150,35,20,text,plz_update_url((PlzUpdateComponent)c->selected));
 if(c->selected==PLZ_UPDATE_KAIHEN){
  txt(p,65,545,1150,34,17,muted,"Direct Hot Reload via official kaiHEN 1.0.0 API (compatible running HEN only).");
  txt(p,65,583,1150,29,17,muted,"Plugins restart; Plaza exits to HOME. No files are installed or replaced.");
 }else txt(p,65,550,1150,35,17,muted,"Official releases only. No automatic system or save changes.");
 txt(p,65,635,1150,40,20,text,c->selected==PLZ_UPDATE_KAIHEN?"X Check releases    A Hot Reload    B Back":c->selected==PLZ_UPDATE_BRERUN?"X Check releases    A Open existing BreRun    B Back":"Up / Down Select    X Check releases    B Back");
}
