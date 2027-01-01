/* SPDX-License-Identifier: ISC */
#include "organization_view.h"
#include <stdio.h>
#include "icon_override.h"
static void rect(const PlzPaint*p,int x,int y,int w,int h,int r,uint32_t c){p->rect(p->ctx,(PlzRect){x,y,w,h},r,c);}
static void txt(const PlzPaint*p,int x,int y,int w,int h,int sz,uint32_t c,const char*s){p->text(p->ctx,(PlzRect){x,y,w,h},sz,c,PLZ_TEXT_LEFT,s);}
static void row(const PlzPaint*p,int y,const char*s,bool active,uint32_t accent,uint32_t surface,uint32_t text){
 rect(p,65,y,1150,55,12,active?accent:surface);rect(p,69,y+4,1142,47,9,surface);txt(p,88,y+6,1100,43,22,text,s);
}
void plz_org_paint(const PlzOrganization*o,const PlzLibrary*l,const PlzPaint*p,PlzStyle st,const PlzCustomColors*pal){
 if(!o||!l||!p||!p->text||!p->rect)return;
 uint32_t bg=plz_theme_color(st,pal,PLZ_BG),surface=plz_theme_color(st,pal,PLZ_SURFACE),text=plz_theme_color(st,pal,PLZ_TEXT),accent=plz_theme_color(st,pal,PLZ_ACCENT);
 rect(p,0,0,1280,720,0,bg);txt(p,65,20,1150,57,32,text,"Plaza-NX2 / Library tools");
 const char*help="D-pad  Select     A  Confirm     B  Cancel";
 if(o->stage==PLZ_ORG_ACTIONS||o->stage==PLZ_ORG_FOLDER_PICK||o->stage==PLZ_ORG_COLOR||o->stage==PLZ_ORG_ICONS||o->stage==PLZ_ORG_FOLDER_STYLE_PICK){
  size_t n=o->stage==PLZ_ORG_ACTIONS?o->count:o->stage==PLZ_ORG_COLOR?plz_org_color_count():o->stage==PLZ_ORG_ICONS?PLZ_FOLDER_ICON_COUNT:o->stage==PLZ_ORG_FOLDER_STYLE_PICK?2:plz_folder_count(l)+1;
  size_t start=(o->selected/8)*8;
  for(size_t j=start;j<n&&j<start+8;j++){
   const PlzFolder*f=o->stage==PLZ_ORG_FOLDER_PICK&&j?plz_folder_at(l,j-1):NULL;
   const char*s=o->stage==PLZ_ORG_ACTIONS?plz_org_action_name(o->actions[j]):o->stage==PLZ_ORG_COLOR?plz_org_color_name(j):o->stage==PLZ_ORG_ICONS?plz_org_folder_icon_name((unsigned)j):o->stage==PLZ_ORG_FOLDER_STYLE_PICK?(j?"Rounded plaza panel":"Classic handheld folder"):f?f->name:"Home (remove from folder)";
   char hidden_label[PLZ_NAME_CAP+20];if(f&&f->hidden){snprintf(hidden_label,sizeof hidden_label,"%s (hidden)",f->name);s=hidden_label;}
   int y=98+(int)(j-start)*61;
   if(o->stage==PLZ_ORG_COLOR){rect(p,65,y,1150,55,12,j==o->selected?accent:surface);rect(p,69,y+4,1142,47,9,surface);txt(p,88,y+6,998,43,22,text,s);rect(p,1110,y+10,78,35,7,plz_org_color(j));}
   else row(p,y,s,j==o->selected,accent,surface,text);
  }
  char page[64];snprintf(page,sizeof page,"PAGE %zu / %zu",n?start/8+1:0,(n+7)/8);txt(p,65,590,1150,32,18,text,page);
 }else if(o->stage==PLZ_ORG_NAME){
  txt(p,65,82,1150,40,22,text,o->pending==PLZ_ORG_CREATE?"New folder name":o->pending==PLZ_ORG_ALIAS?"Display label (empty resets)":"Rename folder");
  rect(p,65,128,1150,58,14,surface);txt(p,80,132,1120,50,24,text,*o->name?o->name:"Enter a name");
  for(size_t i=0;i<plz_org_key_count();i++){int x=65+(int)(i%8)*145,y=211+(int)(i/8)*67;rect(p,x,y,135,58,12,i==o->selected?accent:surface);txt(p,x+10,y+5,115,48,20,text,plz_org_key(i));}
  help="D-pad  Select    A  Type    X  Backspace    +  Save    B  Cancel";
 }else if(o->stage==PLZ_ORG_INFO){
  const PlzEntry*e=plz_entry_find(l,o->identity);
  if(e){char key[PLZ_ICON_KEY_CAP]={0};plz_icon_key(e->path,key);
   txt(p,65,90,1150,40,25,text,plz_entry_display_name(e));
   txt(p,65,135,1150,30,18,text,e->name);
   txt(p,65,173,1150,32,18,text,e->publisher[0]?e->publisher:"Publisher unavailable");
   txt(p,65,209,1150,32,18,text,e->version[0]?e->version:"Version unavailable");
   txt(p,65,245,1150,38,18,text,e->path);
   rect(p,65,309,1150,230,14,surface);
   if(e->kind==PLZ_ROM_SHORTCUT){txt(p,80,320,1120,38,21,text,"ROM shortcut: artwork unknown");txt(p,80,365,1120,36,19,text,"Open to review the verified emulator backend and availability.");}
   else{txt(p,80,320,1120,38,21,text,"Custom icon: put your PNG or JPEG under Plaza-NX2/icons/");
   txt(p,80,365,1120,36,19,text,key);
   txt(p,80,408,1120,32,19,text,"Add .png or .jpg to this filename; up to 256 KiB / 1024 px.");
   txt(p,80,448,1120,40,18,text,"Refresh library to load it; remove the file to restore the original.");
   const char*catalog=plz_entry_catalog_icon_key(e);if(catalog){char cover[128];snprintf(cover,sizeof cover,"Optional offline catalog cover: %s.jpg",catalog);txt(p,80,490,1120,36,17,text,cover);}}
  }
  help="A / B  Back";
 }else if(o->stage==PLZ_ORG_CONFIRM){
  txt(p,65,100,1150,62,28,text,"Delete this virtual folder?");
  txt(p,65,167,1150,45,20,text,"Its applications and games remain on the SD card.");
  row(p,240,"Cancel",o->selected==0,accent,surface,text);row(p,309,"Delete virtual folder only",o->selected==1,accent,surface,text);
 }
 if(o->result!=PLZ_OK)txt(p,65,628,1150,28,17,text,o->result==PLZ_EXISTS?"Name already exists":o->result==PLZ_LIMIT?"Limit reached":"Action rejected");
 txt(p,65,667,1150,35,18,text,help);
}
