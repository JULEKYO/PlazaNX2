/* SPDX-License-Identifier: ISC */
#include "update_view.h"
#include <stdio.h>
#include <string.h>
static void rect(const PlzPaint*p,int x,int y,int w,int h,int r,uint32_t color){p->rect(p->ctx,(PlzRect){x,y,w,h},r,color);}
static void txt(const PlzPaint*p,int x,int y,int w,int h,int size,uint32_t color,const char*s){p->text(p->ctx,(PlzRect){x,y,w,h},size,color,PLZ_TEXT_LEFT,s);}
static void heading(const PlzPaint*p,PlzStyle st,const PlzCustomColors*pal,const char*name){
 rect(p,0,0,1280,720,0,plz_theme_color(st,pal,PLZ_BG));
 txt(p,65,35,1150,60,35,plz_theme_color(st,pal,PLZ_TEXT),name);
}
static const char*const settings_names[]={"Appearance","Themes","Layout","Library","Audio","Accessibility","Controls","Storage","Advanced","About","kaiHEN","Toolbar","Diagnostics"};
static const char*const settings_details[]={"Menu style and visual identity","Palettes and local theme assets","Density and icon geometry","Categories, search and folders","Music and sound effects","Text, contrast, motion and input","Controller assignments and navigation","SD and device information","Maintenance, recovery and exit","Project information and tutorial","Plugin status and supported actions","Customize shortcuts for this style","Measured performance and repair"};
const char*plz_settings_name(unsigned category){return category<PLZ_SETTINGS_COUNT?settings_names[category]:"";}
bool plz_settings_can_reset(unsigned category){return category==0||category==1||category==2||category==4||category==5||category==6;}
/* The settings shell has one common visual and hit geometry. Category focus
 * previews real current options; right-pane focus edits using existing handlers. */
static const PlzSystemIcon setting_glyphs[]={PLZ_SYS_THEME,PLZ_SYS_FOLDER,PLZ_SYS_LAYOUT,PLZ_SYS_LIBRARY,PLZ_SYS_AUDIO,PLZ_SYS_ACCESSIBILITY,PLZ_SYS_CONTROL,PLZ_SYS_STORAGE,PLZ_SYS_OPTIONS,PLZ_SYS_HELP,PLZ_SYS_REFRESH,PLZ_SYS_LAYOUT,PLZ_SYS_OPTIONS};
static const unsigned settings_order[PLZ_SETTINGS_COUNT]={0,1,2,3,4,5,6,PLZ_SETTINGS_KAIHEN,PLZ_SETTINGS_TOOLBAR,PLZ_SETTINGS_DIAGNOSTICS,7,8,9};
unsigned plz_settings_row(unsigned category){for(unsigned i=0;i<PLZ_SETTINGS_COUNT;i++)if(settings_order[i]==category)return i;return 0;}
unsigned plz_settings_move(unsigned category,int direction){unsigned i=plz_settings_row(category);return settings_order[(i+PLZ_SETTINGS_COUNT+(direction<0?-1:direction>0?1:0))%PLZ_SETTINGS_COUNT];}
static PlzRect sidebar_rect(unsigned i){return(PlzRect){40,92+40*(int)plz_settings_row(i),306,36};}
static PlzRect split_row_rect(const PlzSettingsPanel*q,unsigned i){return(PlzRect){376,142+53*(int)i,q->preview?472:840,48};}
static bool hit_rect(PlzRect r,int x,int y){return x>=r.x&&x<r.x+r.w&&y>=r.y&&y<r.y+r.h;}
static PlzRect action_rect(unsigned i){return(PlzRect){376+211*(int)i,644,204,44};}
void plz_settings_split_paint(const PlzSettingsPanel*q,const PlzPaint*p,PlzStyle st,const PlzCustomColors*pal){
 if(!q||!p||!p->rect||!p->text||q->category>=PLZ_SETTINGS_COUNT||q->count>PLZ_SETTINGS_PANEL_MAX||(q->count&&q->selected>=q->count))return;
 uint32_t bg=plz_theme_color(st,pal,PLZ_BG),surface=plz_theme_color(st,pal,PLZ_SURFACE),text=plz_theme_color(st,pal,PLZ_TEXT),accent=plz_theme_color(st,pal,PLZ_ACCENT);
 bool plugins=q->active&&q->category==PLZ_SETTINGS_KAIHEN;
 if(plugins&&(!pal||!pal->mask)){
  bg=0x0c1926;surface=0x183149;text=0xf2f9ff;accent=0x67e3d5;
  rect(p,0,0,1280,720,0,bg);
  txt(p,45,20,800,58,34,text,"kaiHEN Manager");
 }else heading(p,st,pal,"Plaza-NX2  /  Settings");
 for(unsigned i=0;i<PLZ_SETTINGS_COUNT;i++){PlzRect r=sidebar_rect(i);bool sel=i==q->category;rect(p,r.x,r.y,r.w,r.h,11,sel?accent:surface);rect(p,r.x+3,r.y+3,r.w-6,r.h-6,9,surface);plz_system_icon_paint(p,setting_glyphs[i],(PlzRect){r.x+12,r.y+5,26,26},sel?accent:text,surface,sel&&!q->active?PLZ_SYS_FOCUSED:PLZ_SYS_NORMAL);txt(p,r.x+48,r.y+3,r.w-58,r.h-6,19,text,settings_names[i]);}
 rect(p,358,92,876,534,17,surface);txt(p,376,98,520,37,25,text,settings_names[q->category]);
 if(q->count>PLZ_SETTINGS_PANEL_PAGE){char pages[56];snprintf(pages,sizeof pages,"Page %zu of %zu",q->selected/PLZ_SETTINGS_PANEL_PAGE+1,(q->count+PLZ_SETTINGS_PANEL_PAGE-1)/PLZ_SETTINGS_PANEL_PAGE);p->text(p->ctx,(PlzRect){936,100,278,34},17,text,PLZ_TEXT_RIGHT,pages);}
 size_t first=q->selected/PLZ_SETTINGS_PANEL_PAGE*PLZ_SETTINGS_PANEL_PAGE;
 for(size_t j=first;j<q->count&&j<first+PLZ_SETTINGS_PANEL_PAGE;j++){
  PlzRect r=split_row_rect(q,(unsigned)(j-first));bool focused=q->active&&j==q->selected;const PlzSettingsRow*row=&q->row[j];
  rect(p,r.x,r.y,r.w,r.h,10,focused?accent:bg);rect(p,r.x+3,r.y+3,r.w-6,r.h-6,8,bg);
  int values=q->preview?112:292;int name_width=r.w-values-24;
  if(plugins){
   if(j<3){
    static const PlzSystemIcon tools[]={PLZ_SYS_REFRESH,PLZ_SYS_STORAGE,PLZ_SYS_LIBRARY};
    plz_system_icon_paint(p,tools[j],(PlzRect){r.x+14,r.y+(r.h-26)/2,26,26},accent,bg,PLZ_SYS_NORMAL);
   }else{
    uint32_t dot=!strcmp(row->value,"Running")?accent:plz_theme_color(st,pal,PLZ_MUTED);
    rect(p,r.x+20,r.y+r.h/2-6,12,12,6,dot);
   }
   txt(p,r.x+50,r.y+3,name_width-37,r.h-6,20,text,row->name);
  }else txt(p,r.x+13,r.y+3,name_width,r.h-6,q->preview?18:20,text,row->name);
  if(*row->value){int vwidth=values-18;if(row->adjustable&&q->active){rect(p,r.x+r.w-38,r.y+7,30,34,6,surface);rect(p,r.x+r.w-values+5,r.y+7,30,34,6,surface);p->text(p->ctx,(PlzRect){r.x+r.w-values+5,r.y+7,30,34},18,text,PLZ_TEXT_CENTER,"<");p->text(p->ctx,(PlzRect){r.x+r.w-38,r.y+7,30,34},18,text,PLZ_TEXT_CENTER,">");p->text(p->ctx,(PlzRect){r.x+r.w-values+41,r.y+4,values-84,r.h-8},18,text,PLZ_TEXT_CENTER,row->value);}else p->text(p->ctx,(PlzRect){r.x+r.w-values,r.y+4,vwidth,r.h-8},18,text,PLZ_TEXT_RIGHT,row->value);}
 }
 if(q->count&&*q->row[q->selected].detail)txt(p,376,574,840,25,16,text,q->row[q->selected].detail);
 if(*q->notice)txt(p,376,601,840,20,15,text,q->notice);
 txt(p,40,630,306,45,17,text,q->active?"B  Categories":"Up / Down  Category");
 const char*actions[]={q->hint_a,q->hint_x,q->hint_y,q->hint_b};for(unsigned i=0;i<4;i++)if(*actions[i]){PlzRect r=action_rect(i);rect(p,r.x,r.y,r.w,r.h,8,surface);txt(p,r.x+9,r.y+3,r.w-18,r.h-6,16,text,actions[i]);}
}
PlzSettingsHit plz_settings_split_hit(const PlzSettingsPanel*q,int x,int y){
 PlzSettingsHit none={PLZ_SETTINGS_HIT_NONE,0};if(!q||q->category>=PLZ_SETTINGS_COUNT||q->count>PLZ_SETTINGS_PANEL_MAX||(q->count&&q->selected>=q->count))return none;
 for(unsigned i=0;i<PLZ_SETTINGS_COUNT;i++)if(hit_rect(sidebar_rect(i),x,y))return(PlzSettingsHit){PLZ_SETTINGS_HIT_CATEGORY,i};
 size_t first=q->selected/PLZ_SETTINGS_PANEL_PAGE*PLZ_SETTINGS_PANEL_PAGE;
 for(size_t j=first;j<q->count&&j<first+PLZ_SETTINGS_PANEL_PAGE;j++){PlzRect r=split_row_rect(q,(unsigned)(j-first));if(!hit_rect(r,x,y))continue;if(q->active&&q->row[j].adjustable){int values=q->preview?112:292;if(x>=r.x+r.w-38)return(PlzSettingsHit){PLZ_SETTINGS_HIT_INCREASE,j};if(x>=r.x+r.w-values+5&&x<r.x+r.w-values+35)return(PlzSettingsHit){PLZ_SETTINGS_HIT_DECREASE,j};}return(PlzSettingsHit){PLZ_SETTINGS_HIT_ROW,j};}
 const char*actions[]={q->hint_a,q->hint_x,q->hint_y,q->hint_b};for(unsigned i=0;i<4;i++)if(*actions[i]&&hit_rect(action_rect(i),x,y))return(PlzSettingsHit){(PlzSettingsHitKind)(PLZ_SETTINGS_HIT_A+i),0};
 return none;
}
void plz_settings_paint_summary(unsigned selected,const PlzSettingsSummary*sum,const char*notice,const PlzPaint*p,PlzStyle st,const PlzCustomColors*pal){
 if(!p||!p->rect||!p->text)return;
 heading(p,st,pal,"Plaza-NX2  /  Settings");
 uint32_t surface=plz_theme_color(st,pal,PLZ_SURFACE),text=plz_theme_color(st,pal,PLZ_TEXT),accent=plz_theme_color(st,pal,PLZ_ACCENT);
 const PlzSystemIcon glyphs[]={PLZ_SYS_THEME,PLZ_SYS_FOLDER,PLZ_SYS_LAYOUT,PLZ_SYS_LIBRARY,PLZ_SYS_AUDIO,PLZ_SYS_ACCESSIBILITY,PLZ_SYS_CONTROL,PLZ_SYS_STORAGE,PLZ_SYS_OPTIONS,PLZ_SYS_HELP,PLZ_SYS_REFRESH,PLZ_SYS_LAYOUT,PLZ_SYS_OPTIONS};
 for(unsigned i=0;i<PLZ_SETTINGS_COUNT;i++){int y=92+40*(int)plz_settings_row(i);rect(p,65,y,1150,36,9,i==selected?accent:surface);rect(p,69,y+3,1142,30,7,surface);plz_system_icon_paint(p,glyphs[i],(PlzRect){82,y+5,26,26},i==selected?accent:text,surface,PLZ_SYS_NORMAL);txt(p,125,y+3,260,30,19,text,settings_names[i]);txt(p,392,y+3,475,30,17,text,settings_details[i]);if(sum&&sum->value[i][0])p->text(p->ctx,(PlzRect){875,y+3,315,30},16,text,PLZ_TEXT_RIGHT,sum->value[i]);}
 if(notice&&*notice)txt(p,65,612,1150,19,15,text,notice);
 txt(p,65,635,600,40,20,text,"Up / Down  Select    A  Open");
 if(plz_settings_can_reset(selected)){rect(p,680,635,350,40,8,surface);txt(p,695,635,320,40,19,text,"X  Restore category");}
 rect(p,1050,635,165,40,8,surface);txt(p,1065,635,135,40,19,text,"B  Back");
}
void plz_settings_paint(unsigned selected,const PlzPaint*p,PlzStyle st,const PlzCustomColors*pal){plz_settings_paint_summary(selected,NULL,NULL,p,st,pal);}
void plz_settings_reset_paint(unsigned category,const PlzPaint*p,PlzStyle st,const PlzCustomColors*pal){
 if(!p||!p->rect||!p->text||!plz_settings_can_reset(category))return;
 heading(p,st,pal,"Plaza-NX2  /  Restore category");
 uint32_t text=plz_theme_color(st,pal,PLZ_TEXT),surface=plz_theme_color(st,pal,PLZ_SURFACE),accent=plz_theme_color(st,pal,PLZ_ACCENT);
 const char*what[]={"Default menu style only; custom tile positions stay saved.","Default color palettes only; wallpaper and music files remain.","Default grid geometry; custom tile positions remain saved.","","Default sound/music settings; existing audio files remain.","Default text, contrast, motion and navigation preferences.","Default controller button assignments."};
 char title[100];snprintf(title,sizeof title,"Restore %s defaults?",plz_settings_name(category));
 txt(p,65,154,1150,55,30,text,title);txt(p,65,234,1150,50,21,text,what[category]);txt(p,65,292,1150,50,19,text,"This changes only Plaza preferences. Games, saves, folders and favourites remain untouched.");
 rect(p,65,437,555,85,14,accent);rect(p,69,441,547,77,11,surface);rect(p,660,437,555,85,14,surface);
 txt(p,92,453,500,50,23,text,"A  Confirm reset");txt(p,687,453,500,50,23,text,"B  Cancel");
}
/* Preview uses the actual style layout/renderer, transformed to a bounded
 * viewport. No file I/O, artwork decode, audio changes or config mutations. */
typedef struct {const PlzPaint*outer;PlzRect view;} PreviewPaint;
static PlzRect preview_rect(PreviewPaint*a,PlzRect r){
 int x=r.x<0?0:r.x,y=r.y<0?0:r.y,x2=r.x+r.w,y2=r.y+r.h;if(x2>1280)x2=1280;if(y2>720)y2=720;
 if(x>=x2||y>=y2)return(PlzRect){0,0,0,0};
 int l=a->view.x+x*a->view.w/1280,t=a->view.y+y*a->view.h/720,rr=a->view.x+x2*a->view.w/1280,bb=a->view.y+y2*a->view.h/720;
 return(PlzRect){l,t,rr-l,bb-t};
}
static void preview_round(void*ctx,PlzRect r,int radius,uint32_t color){PreviewPaint*a=ctx;PlzRect z=preview_rect(a,r);if(z.w>0&&z.h>0)a->outer->rect(a->outer->ctx,z,radius*a->view.w/1280,color);}
static void preview_text(void*ctx,PlzRect r,int px,uint32_t color,PlzTextAlign align,const char*text){PreviewPaint*a=ctx;PlzRect z=preview_rect(a,r);int font=px*a->view.w/1280;if(font>z.h)font=z.h;if(font<1)font=1;if(z.w>0&&z.h>0)a->outer->text(a->outer->ctx,z,font,color,align,text);}
static void preview_image(void*ctx,PlzRect r,int radius,const uint8_t*rgba,unsigned w,unsigned h){PreviewPaint*a=ctx;PlzRect z=preview_rect(a,r);if(a->outer->image&&z.w>0&&z.h>0)a->outer->image(a->outer->ctx,z,radius*a->view.w/1280,rgba,w,h);}
void plz_settings_style_preview(const PlzPaint*p,PlzRect viewport,PlzStyle st,const PlzCustomColors*pal,const PlzLayoutSpec*spec,const PlzVisualEntry*entries,size_t count){
 if(!p||!p->rect||!p->text||viewport.x<0||viewport.y<0||viewport.w<1||viewport.h<1||viewport.w>1280-viewport.x||viewport.h>720-viewport.y||(!entries&&count))return;
 PlzMenuLayout l;if(!plz_menu_layout_config(st,count,0,spec,&l))return;
 PreviewPaint transform={p,viewport};PlzPaint preview={preview_round,preview_text,&transform,p->image?preview_image:NULL};
 /* The normal menu renderer supplies names, selection, layout, page controls
  * and actual built-in glyphs. Only first-page visible entries are copied;
  * their artwork pointers are explicitly removed before the rendering call. */
 PlzVisualEntry sample[PLZ_VIEW_TILES]={0};size_t visible=count<PLZ_VIEW_TILES?count:PLZ_VIEW_TILES;
 for(size_t i=0;i<visible;i++){sample[i]=entries[i];sample[i].icon_rgba=NULL;sample[i].icon_w=sample[i].icon_h=0;}
 plz_menu_paint(&l,pal,sample,visible,&preview);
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
 }else txt(p,65,550,1150,35,17,muted,c->selected==PLZ_UPDATE_PLAZA?"Review and stage a trusted local artifact; apply offline on your computer.":"Official releases only. No automatic system or save changes.");
 txt(p,65,635,1150,40,20,text,c->selected==PLZ_UPDATE_KAIHEN?"X Check releases    A Hot Reload    B Back":c->selected==PLZ_UPDATE_BRERUN?"X Check releases    A Open existing BreRun    B Back":"X Check releases    A Local Plaza update    B Back");
}
