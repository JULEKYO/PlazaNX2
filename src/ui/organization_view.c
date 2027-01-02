/* SPDX-License-Identifier: ISC */
#include "organization_view.h"
#include <stdio.h>
#include "icon_override.h"
static void rect(const PlzPaint*p,int x,int y,int w,int h,int r,uint32_t c){p->rect(p->ctx,(PlzRect){x,y,w,h},r,c);}
static void txt(const PlzPaint*p,int x,int y,int w,int h,int sz,uint32_t c,const char*s){p->text(p->ctx,(PlzRect){x,y,w,h},sz,c,PLZ_TEXT_LEFT,s);}
static void row(const PlzPaint*p,int y,const char*s,bool active,uint32_t accent,uint32_t surface,uint32_t text){
 rect(p,65,y,1150,55,12,active?accent:surface);rect(p,69,y+4,1142,47,9,surface);txt(p,88,y+6,1100,43,22,text,s);
}
static bool hit(PlzRect r,int x,int y){return x>=r.x&&y>=r.y&&x<r.x+r.w&&y<r.y+r.h;}
static bool listing(PlzOrgStage st){return st==PLZ_ORG_ACTIONS||st==PLZ_ORG_FOLDER_PICK||st==PLZ_ORG_COLOR||st==PLZ_ORG_ICONS||st==PLZ_ORG_FOLDER_STYLE_PICK;}
static size_t count(const PlzOrganization*o,const PlzLibrary*l){return o->stage==PLZ_ORG_ACTIONS?o->count:o->stage==PLZ_ORG_COLOR?plz_org_color_count():o->stage==PLZ_ORG_ICONS?PLZ_FOLDER_ICON_COUNT:o->stage==PLZ_ORG_FOLDER_STYLE_PICK?2:plz_folder_count(l)+1;}
static const PlzRect org_prev={65,583,220,43},org_next={655,583,220,43},org_back={995,583,220,43},org_backspace={65,565,340,56},org_save={455,565,340,56},org_name_back={875,565,340,56};
static void button(const PlzPaint*p,PlzRect r,const char*s,uint32_t bg,uint32_t text){rect(p,r.x,r.y,r.w,r.h,11,bg);p->text(p->ctx,r,20,text,PLZ_TEXT_CENTER,s);}
PlzOrgPointerAction plz_org_pointer(PlzOrganization*o,const PlzLibrary*l,int x,int y){
 if(!o||!l)return PLZ_ORG_PTR_NONE;
 if(o->stage==PLZ_ORG_NAME){
  if(hit(org_backspace,x,y))return PLZ_ORG_PTR_BACKSPACE;
  if(hit(org_save,x,y))return PLZ_ORG_PTR_SAVE;
  if(hit(org_name_back,x,y))return PLZ_ORG_PTR_BACK;
  for(size_t i=0;i<plz_org_key_count();i++)if(hit((PlzRect){65+145*(int)(i%8),211+67*(int)(i/8),135,58},x,y)){o->selected=i;return PLZ_ORG_PTR_ACCEPT;}
 }else if(listing(o->stage)){
  size_t n=count(o,l),first=o->selected/8*8;
  if(hit(org_back,x,y))return PLZ_ORG_PTR_BACK;
  if(hit(org_prev,x,y)){if(first)o->selected=first-8;return PLZ_ORG_PTR_NONE;}
  if(hit(org_next,x,y)){if(first+8<n)o->selected=first+8;return PLZ_ORG_PTR_NONE;}
  for(size_t i=first;i<n&&i<first+8;i++)if(hit((PlzRect){65,98+61*(int)(i-first),1150,55},x,y)){o->selected=i;return PLZ_ORG_PTR_ACCEPT;}
 }else if(o->stage==PLZ_ORG_CONFIRM){if(hit((PlzRect){65,240,1150,55},x,y)){o->selected=0;return PLZ_ORG_PTR_ACCEPT;}if(hit((PlzRect){65,309,1150,55},x,y)){o->selected=1;return PLZ_ORG_PTR_ACCEPT;}}
 else if(o->stage==PLZ_ORG_INFO&&hit(org_back,x,y))return PLZ_ORG_PTR_BACK;
 return PLZ_ORG_PTR_NONE;
}
bool plz_org_artwork_reload_touch(int x,int y){return x>=65&&x<465&&y>=576&&y<633;}
void plz_org_paint_artwork(const PlzOrganization*o,const PlzLibrary*l,const PlzPaint*p,PlzStyle st,const PlzCustomColors*pal,const PlzArtworkReport*art,const char*cache_status,bool reload){
 if(!o||!l||!p||!p->text||!p->rect)return;
 uint32_t bg=plz_theme_color(st,pal,PLZ_BG),surface=plz_theme_color(st,pal,PLZ_SURFACE),text=plz_theme_color(st,pal,PLZ_TEXT),accent=plz_theme_color(st,pal,PLZ_ACCENT);
 rect(p,0,0,1280,720,0,bg);txt(p,65,20,1150,57,32,text,o->virtual_id&&plz_virtual_app_find(o->virtual_id)?plz_virtual_app_find(o->virtual_id)->title:"Plaza-NX2 / Library tools");
 const char*help="D-pad  Select     A  Confirm     B  Cancel";
 if(o->stage==PLZ_ORG_ACTIONS||o->stage==PLZ_ORG_FOLDER_PICK||o->stage==PLZ_ORG_COLOR||o->stage==PLZ_ORG_ICONS||o->stage==PLZ_ORG_FOLDER_STYLE_PICK){
  size_t n=count(o,l);
  size_t start=(o->selected/8)*8;
  for(size_t j=start;j<n&&j<start+8;j++){
   const PlzFolder*f=o->stage==PLZ_ORG_FOLDER_PICK&&j?plz_folder_at(l,j-1):NULL;
   const char*s=o->stage==PLZ_ORG_ACTIONS?plz_org_action_name(o->actions[j]):o->stage==PLZ_ORG_COLOR?plz_org_color_name(j):o->stage==PLZ_ORG_ICONS?plz_org_folder_icon_name((unsigned)j):o->stage==PLZ_ORG_FOLDER_STYLE_PICK?(j?"Classic tab folder":"Nine-block plaza folder"):f?f->name:"Home (remove from folder)";
   char hidden_label[PLZ_NAME_CAP+20];if(f&&f->hidden){snprintf(hidden_label,sizeof hidden_label,"%s (hidden)",f->name);s=hidden_label;}
   int y=98+(int)(j-start)*61;
   if(o->stage==PLZ_ORG_COLOR){rect(p,65,y,1150,55,12,j==o->selected?accent:surface);rect(p,69,y+4,1142,47,9,surface);txt(p,88,y+6,998,43,22,text,s);rect(p,1110,y+10,78,35,7,plz_org_color(j));}
   else row(p,y,s,j==o->selected,accent,surface,text);
  }
  char page[64];snprintf(page,sizeof page,"PAGE %zu / %zu",n?start/8+1:0,(n+7)/8);p->text(p->ctx,(PlzRect){305,583,330,43},19,text,PLZ_TEXT_CENTER,page);button(p,org_prev,"< Previous",start?accent:surface,text);button(p,org_next,"Next >",start+8<n?accent:surface,text);button(p,org_back,"B Cancel",surface,text);
 }else if(o->stage==PLZ_ORG_NAME){
  txt(p,65,82,1150,40,22,text,o->pending==PLZ_ORG_CREATE?"New folder name":o->pending==PLZ_ORG_ALIAS?"Display label (empty resets)":"Rename folder");
  rect(p,65,128,1150,58,14,surface);txt(p,80,132,1120,50,24,text,*o->name?o->name:"Enter a name");
  for(size_t i=0;i<plz_org_key_count();i++){int x=65+(int)(i%8)*145,y=211+(int)(i/8)*67;rect(p,x,y,135,58,12,i==o->selected?accent:surface);txt(p,x+10,y+5,115,48,20,text,plz_org_key(i));}
  button(p,org_backspace,"X Backspace",surface,text);button(p,org_save,"+ Save",accent,text);button(p,org_name_back,"B Cancel",surface,text);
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
   else{
    char line[PLZ_ICON_FILENAME_CAP+48];snprintf(line,sizeof line,"%s.png",key);
    txt(p,80,320,1120,32,20,text,"Custom artwork directory: /switch/Plaza-NX2/icons/");
    txt(p,80,357,1120,32,19,text,line);
    txt(p,80,391,1120,30,17,text,"Use this exact filename (.png, .jpg or .jpeg); max 256 KiB / 1024 px.");
    const char*state=!art||art->state==PLZ_ARTWORK_UNKNOWN?"Local override not checked":art->state==PLZ_ARTWORK_CHECKING?"Checking local override...":art->state==PLZ_ARTWORK_MISSING?"No local override; original/fallback artwork can still appear":art->state==PLZ_ARTWORK_REJECTED?"Override rejected (unreadable, linked or oversized)":art->state==PLZ_ARTWORK_CORRUPT?"Local file failed bounded image decode":art->state==PLZ_ARTWORK_DECODED?(art->catalog?"Local catalog cover verified":"Custom override verified"):"Local bytes read; decode not verified";
    txt(p,80,424,1120,32,20,text,state);
    if(art&&(art->filename[0]||art->rejected[0])){const char*file=art->filename[0]?art->filename:art->rejected;snprintf(line,sizeof line,"%s",file);txt(p,80,459,1120,30,18,text,line);}
    else if(plz_entry_catalog_icon_key(e)){snprintf(line,sizeof line,"Optional offline: %s.jpg",plz_entry_catalog_icon_key(e));txt(p,80,459,1120,30,18,text,line);}
    if(art&&art->state==PLZ_ARTWORK_DECODED){snprintf(line,sizeof line,"%u x %u | %zu bytes%s%s",art->width,art->height,art->bytes,art->rejected[0]?" | Skipped: ":"",art->rejected);txt(p,80,492,1120,30,18,text,line);}
    if(cache_status)txt(p,80,540,1120,30,17,text,cache_status);
    if(reload){rect(p,65,576,400,57,12,accent);rect(p,69,580,392,49,9,surface);txt(p,88,582,365,45,21,text,"X  Reload selected artwork");}
   }
  }
  button(p,org_back,"B Back",surface,text);
  help=reload?"A / B Back    X Verify and reload only this entry":"A / B Back";
 }else if(o->stage==PLZ_ORG_CONFIRM){
  txt(p,65,100,1150,62,28,text,"Delete this virtual folder?");
  txt(p,65,167,1150,45,20,text,"Its applications and games remain on the SD card.");
  row(p,240,"Cancel",o->selected==0,accent,surface,text);row(p,309,"Delete virtual folder only",o->selected==1,accent,surface,text);
 }
 if(o->result!=PLZ_OK)txt(p,65,628,1150,28,17,text,o->result==PLZ_EXISTS?"Name already exists":o->result==PLZ_LIMIT?"Limit reached":"Action rejected");
 txt(p,65,667,1150,35,18,text,help);
}

void plz_org_paint(const PlzOrganization*o,const PlzLibrary*l,const PlzPaint*p,PlzStyle st,const PlzCustomColors*pal){plz_org_paint_artwork(o,l,p,st,pal,NULL,NULL,false);}

bool plz_org_inventory_dismiss_touch(int x,int y){return x>=440&&x<840&&y>=470&&y<536;}
void plz_org_inventory_notice_paint(const PlzPaint*p,PlzStyle st,const PlzCustomColors*pal,const char*reason){
 if(!p||!p->text||!p->rect)return;
 uint32_t bg=plz_theme_color(st,pal,PLZ_BG),surface=plz_theme_color(st,pal,PLZ_SURFACE),text=plz_theme_color(st,pal,PLZ_TEXT),accent=plz_theme_color(st,pal,PLZ_ACCENT);
 rect(p,0,0,1280,720,0,bg);rect(p,130,145,1020,430,24,surface);rect(p,175,180,930,5,2,accent);
 txt(p,180,205,920,60,34,text,"Game unavailable");
 txt(p,180,285,920,60,23,text,reason&&*reason?reason:"No verified game availability.");
 txt(p,180,360,920,48,20,text,"No launch accepted. Your selection stays here.");
 rect(p,440,470,400,66,12,bg);
 p->text(p->ctx,(PlzRect){440,470,400,66},24,text,PLZ_TEXT_CENTER,"B Back");
}
