/* SPDX-License-Identifier: ISC */
#include "brerun_link_view.h"
#include <stdio.h>
#include <string.h>
static bool eligible(const PlzEntry*e){return e&&!e->hidden&&!e->content_only&&(e->kind==PLZ_NUP_INVENTORY||e->kind==PLZ_ARCHIVE_INVENTORY);}
bool plz_brerun_link_view_open(PlzBreRunLinkView*v,PlzSession*s,const PlzBreRunAssociations*a,const char*inventory,bool remove){
 if(!v||!s||!a)return false;
 const PlzEntry*e=plz_entry_find(plz_session_library(s),inventory);if(!eligible(e))return false;
 const PlzBreRunShortcut*bound=remove?plz_brerun_association_lookup(a,e->path):NULL;if(remove&&!bound)return false;
 memset(v,0,sizeof*v);v->stage=remove?PLZ_BR_VIEW_REMOVE:PLZ_BR_VIEW_PICK;strcpy(v->inventory,e->path);snprintf(v->title,sizeof v->title,"%s",plz_entry_display_name(e));strcpy(v->raw_name,e->name);strcpy(v->publisher,e->publisher);strcpy(v->version,e->version);v->kind=e->kind;v->platform=e->platform;if(bound)v->shortcut=*bound;return true;
}
void plz_brerun_link_view_move(PlzBreRunLinkView*v,PlzSession*s,int d,bool page){if(!v||v->stage!=PLZ_BR_VIEW_PICK||!d)return;size_t n=plz_brerun_candidate_count(s);if(!n){v->selected=0;return;}size_t step=page?PLZ_BR_PICK_PAGE:1;if(d<0)v->selected=v->selected>=step?v->selected-step:0;else{v->selected+=step;if(v->selected>=n)v->selected=n-1;}v->error=false;}
static bool same_source(const PlzBreRunLinkView*v,PlzSession*s){const PlzEntry*e=plz_entry_find(plz_session_library(s),v->inventory);return eligible(e)&&e->kind==v->kind&&e->platform==v->platform&&!strcmp(e->name,v->raw_name)&&!strcmp(e->publisher,v->publisher)&&!strcmp(e->version,v->version);}
PlzBreRunLinkOutcome plz_brerun_link_view_accept(PlzBreRunLinkView*v,PlzSession*s,PlzBreRunAssociations*a){
 if(!v||!s||!a||v->stage==PLZ_BR_VIEW_CLOSED)return PLZ_BR_VIEW_STAY;
 v->error=false;
 if(v->stage!=PLZ_BR_VIEW_REMOVE&&!same_source(v,s)){v->result=PLZ_BR_CHANGED;v->error=true;return PLZ_BR_VIEW_STAY;}
 if(v->stage==PLZ_BR_VIEW_PICK){const PlzEntry*e=plz_brerun_candidate_at(s,v->selected);if(!e){v->result=PLZ_BR_INVALID_SHORTCUT;v->error=true;return PLZ_BR_VIEW_STAY;}v->result=plz_brerun_shortcut_inspect(s,e->path,&v->shortcut);if(v->result!=PLZ_BR_OK){v->error=true;return PLZ_BR_VIEW_STAY;}v->stage=PLZ_BR_VIEW_CONFIRM;return PLZ_BR_VIEW_STAY;}
 if(v->stage==PLZ_BR_VIEW_REMOVE){const PlzBreRunShortcut*bound=plz_brerun_association_lookup(a,v->inventory);if(!bound||strcmp(bound->path,v->shortcut.path)||memcmp(bound->digest,v->shortcut.digest,sizeof bound->digest)){v->result=PLZ_BR_CHANGED;v->error=true;return PLZ_BR_VIEW_STAY;}if(!plz_brerun_association_remove(a,v->inventory)){v->error=true;v->result=PLZ_BR_UNLINKED;return PLZ_BR_VIEW_STAY;}}
 else{v->result=plz_brerun_association_set(a,s,v->inventory,&v->shortcut,true);if(v->result!=PLZ_BR_OK){v->error=true;return PLZ_BR_VIEW_STAY;}}
 v->stage=PLZ_BR_VIEW_CLOSED;return PLZ_BR_VIEW_CHANGED;
}
PlzBreRunLinkOutcome plz_brerun_link_view_cancel(PlzBreRunLinkView*v){if(!v)return PLZ_BR_VIEW_DONE;v->error=false;if(v->stage==PLZ_BR_VIEW_CONFIRM){v->stage=PLZ_BR_VIEW_PICK;return PLZ_BR_VIEW_STAY;}v->stage=PLZ_BR_VIEW_CLOSED;return PLZ_BR_VIEW_DONE;}
static PlzRect row(unsigned i){return(PlzRect){65,170+(int)i*66,1150,60};}
static PlzRect button(unsigned i){return(PlzRect){i?670:180,490,430,68};}
static bool inside(PlzRect r,int x,int y){return x>=r.x&&y>=r.y&&x<r.x+r.w&&y<r.y+r.h;}
PlzBreRunLinkOutcome plz_brerun_link_view_touch(PlzBreRunLinkView*v,PlzSession*s,PlzBreRunAssociations*a,int x,int y){if(!v)return PLZ_BR_VIEW_STAY;
 if(v->stage==PLZ_BR_VIEW_PICK){size_t n=plz_brerun_candidate_count(s),start=v->selected/PLZ_BR_PICK_PAGE*PLZ_BR_PICK_PAGE;for(unsigned i=0;i<PLZ_BR_PICK_PAGE&&start+i<n;i++)if(inside(row(i),x,y)){v->selected=start+i;return plz_brerun_link_view_accept(v,s,a);}if(inside((PlzRect){65,579,130,48},x,y)){plz_brerun_link_view_move(v,s,-1,true);return PLZ_BR_VIEW_STAY;}if(inside((PlzRect){1085,579,130,48},x,y)){plz_brerun_link_view_move(v,s,1,true);return PLZ_BR_VIEW_STAY;}}
 else if(v->stage==PLZ_BR_VIEW_CONFIRM||v->stage==PLZ_BR_VIEW_REMOVE){if(inside(button(0),x,y))return plz_brerun_link_view_accept(v,s,a);if(inside(button(1),x,y))return plz_brerun_link_view_cancel(v);}
 if(inside((PlzRect){1010,657,205,44},x,y))return plz_brerun_link_view_cancel(v);
 return PLZ_BR_VIEW_STAY;
}
static void r(const PlzPaint*p,PlzRect q,int radius,uint32_t c){p->rect(p->ctx,q,radius,c);}
static void t(const PlzPaint*p,PlzRect q,int size,uint32_t c,PlzTextAlign align,const char*s){p->text(p->ctx,q,size,c,align,s);}
void plz_brerun_link_view_paint(const PlzBreRunLinkView*v,PlzSession*s,const PlzPaint*p,PlzStyle st,const PlzCustomColors*pal){
 if(!v||!p||!p->rect||!p->text||v->stage==PLZ_BR_VIEW_CLOSED)return;
 uint32_t bg=plz_theme_color(st,pal,PLZ_BG),card=plz_theme_color(st,pal,PLZ_SURFACE),txt=plz_theme_color(st,pal,PLZ_TEXT),accent=plz_theme_color(st,pal,PLZ_ACCENT),muted=plz_theme_color(st,pal,PLZ_MUTED);char text[180];
 r(p,(PlzRect){0,0,1280,720},0,bg);t(p,(PlzRect){65,20,1150,58},32,txt,PLZ_TEXT_LEFT,v->stage==PLZ_BR_VIEW_REMOVE?"Plaza-NX2 / Remove BreRun link":"Plaza-NX2 / Link existing BreRun shortcut");
 t(p,(PlzRect){65,85,1150,39},24,txt,PLZ_TEXT_LEFT,v->title);t(p,(PlzRect){65,126,1150,32},18,muted,PLZ_TEXT_LEFT,v->inventory);
 if(v->stage==PLZ_BR_VIEW_PICK){size_t n=plz_brerun_candidate_count(s),start=v->selected/PLZ_BR_PICK_PAGE*PLZ_BR_PICK_PAGE;
  for(unsigned i=0;i<PLZ_BR_PICK_PAGE&&start+i<n;i++){const PlzEntry*e=plz_brerun_candidate_at(s,start+i);if(!e)continue;PlzRect q=row(i);r(p,q,10,start+i==v->selected?accent:card);r(p,(PlzRect){q.x+3,q.y+3,q.w-6,q.h-6},8,card);t(p,(PlzRect){q.x+14,q.y+4,q.w-28,28},21,txt,PLZ_TEXT_LEFT,plz_entry_display_name(e));t(p,(PlzRect){q.x+14,q.y+32,q.w-28,24},17,muted,PLZ_TEXT_LEFT,e->path);}
  if(!n){t(p,(PlzRect){65,220,1150,50},26,txt,PLZ_TEXT_CENTER,"No generated BreRun NRO shortcuts found");t(p,(PlzRect){65,283,1150,40},20,muted,PLZ_TEXT_CENTER,"In BreRun 1.3: R3 → Show all games in kaiHEN → X Save.");t(p,(PlzRect){65,328,1150,40},20,muted,PLZ_TEXT_CENTER,"Wait for sync, then return and refresh Plaza's library.");}
  else{r(p,(PlzRect){65,579,130,48},8,card);t(p,(PlzRect){65,579,130,48},19,txt,PLZ_TEXT_CENTER,"L  Prev");r(p,(PlzRect){1085,579,130,48},8,card);t(p,(PlzRect){1085,579,130,48},19,txt,PLZ_TEXT_CENTER,"R  Next");snprintf(text,sizeof text,"Page %zu of %zu   |   Choose the exact shortcut",start/PLZ_BR_PICK_PAGE+1,(n+PLZ_BR_PICK_PAGE-1)/PLZ_BR_PICK_PAGE);t(p,(PlzRect){210,579,860,48},19,muted,PLZ_TEXT_CENTER,text);}
 }else{
  r(p,(PlzRect){65,178,1150,292},14,card);t(p,(PlzRect){85,192,1110,42},27,txt,PLZ_TEXT_LEFT,v->stage==PLZ_BR_VIEW_REMOVE?"Remove only this Plaza association?":"Confirm this specific generated shortcut");
  t(p,(PlzRect){85,245,1110,40},23,txt,PLZ_TEXT_LEFT,v->shortcut.title);t(p,(PlzRect){85,288,1110,35},18,muted,PLZ_TEXT_LEFT,v->shortcut.path);snprintf(text,sizeof text,"BreRun Title ID: %s    |    Version: %s",v->shortcut.title_id,*v->shortcut.version?v->shortcut.version:"Unknown");t(p,(PlzRect){85,330,1110,32},18,muted,PLZ_TEXT_LEFT,text);snprintf(text,sizeof text,"Opaque shortcut ID: %s",v->shortcut.id);t(p,(PlzRect){85,368,1110,32},18,muted,PLZ_TEXT_LEFT,text);t(p,(PlzRect){85,410,1110,42},18,txt,PLZ_TEXT_LEFT,"No launch now. BreRun keeps its configured launch method and save slot.");
  PlzRect yes=button(0),no=button(1);r(p,yes,10,accent);r(p,no,10,card);t(p,yes,24,card,PLZ_TEXT_CENTER,v->stage==PLZ_BR_VIEW_REMOVE?"A  Remove link":"A  Link only");t(p,no,24,txt,PLZ_TEXT_CENTER,"B  Cancel");
 }
 if(v->error)t(p,(PlzRect){65,630,1150,25},18,txt,PLZ_TEXT_CENTER,plz_brerun_result_text(v->result));
 t(p,(PlzRect){65,657,930,44},18,muted,PLZ_TEXT_LEFT,"D-pad Select   A Confirm   L/R Pages   |   No title-only association");r(p,(PlzRect){1010,657,205,44},8,card);t(p,(PlzRect){1010,657,205,44},19,txt,PLZ_TEXT_CENTER,"B  Back");
}
