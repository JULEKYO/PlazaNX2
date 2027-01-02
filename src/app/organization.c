/* SPDX-License-Identifier: ISC */
#include "organization.h"
#include <string.h>
static const char* const keys[]={"A","B","C","D","E","F","G","H","I","J","K","L","M","N","O","P","Q","R","S","T","U","V","W","X","Y","Z","0","1","2","3","4","5","6","7","8","9"," ","-","_","Done"};
static const char*const folder_symbols[]={"F","G","T","M","S","*","HB","A"};
static const char*const folder_icon_names[]={"Folder","Games","Tools","Media","System","Favourites","Homebrew","Archive"};
const char*plz_org_folder_symbol(unsigned i){return i<PLZ_FOLDER_ICON_COUNT?folder_symbols[i]:"F";}
const char*plz_org_folder_icon_name(unsigned i){return i<PLZ_FOLDER_ICON_COUNT?folder_icon_names[i]:"";}
static const uint32_t colors[]={0x597c9b,0xb38b42,0xc94e5b,0x3c9b75,0x447cbf,0x9b68ba,0xc97b45,0x6a757e,0x22252c,0xe6e1d0};
static const char*const color_names[]={"Slate","Gold","Red","Green","Blue","Purple","Orange","Gray","Charcoal","Ivory"};
size_t plz_org_color_count(void){return sizeof colors/sizeof colors[0];}
uint32_t plz_org_color(size_t i){return i<plz_org_color_count()?colors[i]:colors[0];}
const char*plz_org_color_name(size_t i){return i<plz_org_color_count()?color_names[i]:"";}
static void add(PlzOrganization*o,PlzOrgAction a){if(o->count<sizeof o->actions/sizeof o->actions[0])o->actions[o->count++]=a;}
const char*plz_org_action_name(PlzOrgAction a){
 switch(a){case PLZ_ORG_CREATE:return "Create virtual folder";case PLZ_ORG_RENAME_FOLDER:return "Rename folder";case PLZ_ORG_DELETE_FOLDER:return "Delete virtual folder";case PLZ_ORG_MOVE:return "Move to folder";case PLZ_ORG_REMOVE:return "Remove from folder";case PLZ_ORG_HIDE:return "Hide / unhide entry";case PLZ_ORG_FAVOURITE:return "Toggle favourite";case PLZ_ORG_SORT_ASC:return "Sort: name A-Z";case PLZ_ORG_SORT_DESC:return "Sort: name Z-A";case PLZ_ORG_SORT_FAV:return "Sort: favourites first";case PLZ_ORG_SORT_DISCOVERY:return "Sort: manual order";case PLZ_ORG_SORT_CATEGORY:return "Sort: category";case PLZ_ORG_SORT_RECENT:return "Sort: recently played / requested";case PLZ_ORG_EARLIER:return "Move earlier";case PLZ_ORG_LATER:return "Move later";case PLZ_ORG_SHOW_INFO:return "Information / custom icon";case PLZ_ORG_IMPORT_STARS:return "Import HBMenu favourites";case PLZ_ORG_ALIAS:return "Rename display label";case PLZ_ORG_CLEAR_ALIAS:return "Restore original title";case PLZ_ORG_FOLDER_COLOR:return "Folder color";case PLZ_ORG_FOLDER_ICON:return "Folder icon";case PLZ_ORG_FOLDER_STYLE:return "Folder presentation";case PLZ_ORG_PIN_HOME:return "Pin shortcut to Home";case PLZ_ORG_UNPIN_HOME:return "Remove shortcut from Home";case PLZ_ORG_HIDE_FOLDER:return "Hide folder";case PLZ_ORG_UNHIDE_FOLDER:return "Unhide folder";case PLZ_ORG_FOLDER_EARLIER:return "Move folder earlier";case PLZ_ORG_FOLDER_LATER:return "Move folder later";case PLZ_ORG_MULTI_SELECT:return "Select multiple applications";case PLZ_ORG_RELOAD_ARTWORK:return "Reload artwork";case PLZ_ORG_PLACEMENT:return "Home arrangement";case PLZ_ORG_LINK_BRERUN:return "Link existing BreRun shortcut";case PLZ_ORG_UNLINK_BRERUN:return "Remove BreRun link";}return "Unavailable";
}
const char*plz_org_key(size_t i){return i<plz_org_key_count()?keys[i]:"";}
size_t plz_org_key_count(void){return sizeof keys/sizeof keys[0];}
static const PlzFolder*folder_by_id(const PlzLibrary*l,uint32_t id){for(size_t i=0;i<plz_folder_count(l);i++){const PlzFolder*f=plz_folder_at(l,i);if(f&&f->id==id)return f;}return NULL;}
void plz_org_open(PlzOrganization*o,const PlzLibraryView*v,const PlzLibrary*l){
 if(!o||!v||!l)return;
 memset(o,0,sizeof*o);o->stage=PLZ_ORG_ACTIONS;
 const PlzVirtualApp*app=plz_library_view_virtual(v,v->selected);
 if(app){
  o->virtual_id=app->id;
  add(o,plz_library_view_virtual_on_home(v,l,app->id)?PLZ_ORG_UNPIN_HOME:PLZ_ORG_PIN_HOME);
  add(o,PLZ_ORG_MOVE);if(plz_library_view_virtual_folder_id(v,app->id))add(o,PLZ_ORG_REMOVE);
  add(o,PLZ_ORG_FAVOURITE);add(o,PLZ_ORG_CREATE);
  if(v->kind==PLZ_VIEW_HOME)add(o,PLZ_ORG_PLACEMENT);
  return;
 }
 add(o,PLZ_ORG_CREATE);
 const PlzEntry*e=plz_library_view_entry(v,l,v->selected);
 const PlzFolder*f=plz_library_view_folder(v,l,v->selected);
 if(!f&&v->kind==PLZ_VIEW_FOLDER)f=folder_by_id(l,v->folder);
 if(f&&folder_by_id(l,f->id)){o->folder=f->id;add(o,PLZ_ORG_RENAME_FOLDER);add(o,PLZ_ORG_DELETE_FOLDER);add(o,PLZ_ORG_FOLDER_COLOR);add(o,PLZ_ORG_FOLDER_ICON);
  add(o,f->hidden?PLZ_ORG_UNHIDE_FOLDER:PLZ_ORG_HIDE_FOLDER);
  bool earlier=false,later=false;bool all=v->kind!=PLZ_VIEW_HOME;
  for(size_t i=0;i<plz_folder_count(l);i++){const PlzFolder*x=plz_folder_at(l,i);if(!all&&x->hidden)continue;earlier|=x->manual_order<f->manual_order;later|=x->manual_order>f->manual_order;}
  if(earlier)add(o,PLZ_ORG_FOLDER_EARLIER);
  if(later)add(o,PLZ_ORG_FOLDER_LATER);
 }
 if(e){strcpy(o->identity,e->path);if(!e->hidden&&!e->content_only&&(e->kind==PLZ_NUP_INVENTORY||e->kind==PLZ_ARCHIVE_INVENTORY))add(o,PLZ_ORG_LINK_BRERUN);if(e->kind!=PLZ_HOME_BREW&&(e->on_home||!e->content_only))add(o,e->on_home?PLZ_ORG_UNPIN_HOME:PLZ_ORG_PIN_HOME);if(!e->content_only){add(o,PLZ_ORG_MOVE);if(e->folder)add(o,PLZ_ORG_REMOVE);}add(o,PLZ_ORG_HIDE);add(o,PLZ_ORG_FAVOURITE);add(o,PLZ_ORG_ALIAS);add(o,PLZ_ORG_SHOW_INFO);if(e->kind!=PLZ_ROM_SHORTCUT)add(o,PLZ_ORG_RELOAD_ARTWORK);if(e->alias[0])add(o,PLZ_ORG_CLEAR_ALIAS);}
 if(v->kind!=PLZ_VIEW_HOME&&v->kind!=PLZ_VIEW_SEARCH&&v->kind!=PLZ_VIEW_HIDDEN&&v->sort==PLZ_SORT_DISCOVERY&&v->count&&(!f||folder_by_id(l,f->id))){if(v->selected)add(o,PLZ_ORG_EARLIER);if(v->selected+1<v->count)add(o,PLZ_ORG_LATER);}
 if(v->kind==PLZ_VIEW_HOME)add(o,PLZ_ORG_PLACEMENT);
 add(o,PLZ_ORG_FOLDER_STYLE);add(o,PLZ_ORG_IMPORT_STARS);if(v->count)add(o,PLZ_ORG_MULTI_SELECT);if(v->kind==PLZ_VIEW_HOME||v->kind==PLZ_VIEW_SEARCH||v->kind==PLZ_VIEW_HIDDEN)return;add(o,PLZ_ORG_SORT_CATEGORY);add(o,PLZ_ORG_SORT_RECENT);add(o,PLZ_ORG_SORT_ASC);add(o,PLZ_ORG_SORT_DESC);add(o,PLZ_ORG_SORT_FAV);add(o,PLZ_ORG_SORT_DISCOVERY);
}
void plz_org_brerun_remove_option(PlzOrganization*o,bool linked){if(o&&linked&&o->stage==PLZ_ORG_ACTIONS&&o->identity[0])add(o,PLZ_ORG_UNLINK_BRERUN);}
void plz_org_move(PlzOrganization*o,const PlzLibrary*l,int dx,int dy){
 if(!o)return;
 size_t n=o->stage==PLZ_ORG_ACTIONS?o->count:o->stage==PLZ_ORG_NAME?plz_org_key_count():o->stage==PLZ_ORG_FOLDER_PICK?plz_folder_count(l)+1:o->stage==PLZ_ORG_CONFIRM?2:o->stage==PLZ_ORG_COLOR?plz_org_color_count():o->stage==PLZ_ORG_ICONS?PLZ_FOLDER_ICON_COUNT:o->stage==PLZ_ORG_FOLDER_STYLE_PICK?2:0;
 if(!n)return;
 dx=(dx>0)-(dx<0);dy=(dy>0)-(dy<0);
 int d=dx+(o->stage==PLZ_ORG_NAME?8:1)*dy;
 if(d<0){size_t m=(size_t)(-d)%n;o->selected=(o->selected+n-m)%n;}else o->selected=(o->selected+(size_t)d)%n;
}
void plz_org_backspace(PlzOrganization*o){
 if(!o||o->stage!=PLZ_ORG_NAME)return;
 size_t n=strlen(o->name);
 if(n){do n--;while(n&&((unsigned char)o->name[n]&0xc0)==0x80);o->name[n]=0;}
}
static PlzOrgOutcome done(PlzOrganization*o,PlzLibraryView*v,PlzLibrary*l,PlzResult r){
 o->result=r;if(r!=PLZ_OK)return PLZ_ORG_STAY;
 if(!plz_library_view_rebuild(v,l))plz_library_view_select(v,l,v->home_origin?PLZ_VIEW_HOME:PLZ_VIEW_ALL,0);
 o->stage=PLZ_ORG_CLOSED;return PLZ_ORG_CHANGED;
}
static PlzOrgOutcome done_virtual(PlzOrganization*o,PlzLibraryView*v,PlzLibrary*l,unsigned action,uint32_t folder){
 o->result=plz_library_view_virtual_action(v,l,o->virtual_id,action,folder);
 if(o->result!=PLZ_OK)return PLZ_ORG_STAY;
 o->stage=PLZ_ORG_CLOSED;return PLZ_ORG_VIRTUAL_CHANGED;
}
PlzOrgOutcome plz_org_finish_name(PlzOrganization*o,PlzLibraryView*v,PlzLibrary*l){
 if(!o||!v||!l||o->stage!=PLZ_ORG_NAME)return PLZ_ORG_STAY;
 if(o->pending==PLZ_ORG_CREATE){uint32_t id=0;PlzResult r=plz_folder_create(l,o->name,0x597c9b,&id);if(r==PLZ_OK&&v->kind!=PLZ_VIEW_HOME)plz_library_view_select(v,l,PLZ_VIEW_FOLDERS,0);return done(o,v,l,r);}
 if(o->pending==PLZ_ORG_RENAME_FOLDER)return done(o,v,l,plz_folder_rename(l,o->folder,o->name));
 if(o->pending==PLZ_ORG_ALIAS)return done(o,v,l,plz_entry_alias(l,o->identity,o->name));
 return PLZ_ORG_STAY;
}
PlzOrgOutcome plz_org_cancel(PlzOrganization*o){if(!o)return PLZ_ORG_CANCEL;o->stage=PLZ_ORG_CLOSED;return PLZ_ORG_CANCEL;}
PlzOrgOutcome plz_org_accept(PlzOrganization*o,PlzLibraryView*v,PlzLibrary*l){
 if(!o||!v||!l)return PLZ_ORG_STAY;
 if(o->stage==PLZ_ORG_NAME){
  if(o->selected>=plz_org_key_count())return PLZ_ORG_STAY;
  if(o->selected==plz_org_key_count()-1)return plz_org_finish_name(o,v,l);
  size_t n=strlen(o->name);if(n+1<sizeof o->name){o->name[n]=keys[o->selected][0];o->name[n+1]=0;o->result=PLZ_OK;}else o->result=PLZ_LIMIT;
  return PLZ_ORG_STAY;
 }
 if(o->stage==PLZ_ORG_INFO)return plz_org_cancel(o);
 if(o->stage==PLZ_ORG_ICONS){return done(o,v,l,plz_folder_icon(l,o->folder,(unsigned)o->selected));}
 if(o->stage==PLZ_ORG_FOLDER_STYLE_PICK){return done(o,v,l,plz_library_set_folder_style(l,(unsigned)o->selected));}
 if(o->stage==PLZ_ORG_COLOR){if(o->selected>=plz_org_color_count())return PLZ_ORG_STAY;return done(o,v,l,plz_folder_color(l,o->folder,plz_org_color(o->selected)));}
 if(o->stage==PLZ_ORG_FOLDER_PICK){
  const PlzFolder*f=o->selected?plz_folder_at(l,o->selected-1):NULL;
  if(o->selected&&!f){o->result=PLZ_NOT_FOUND;return PLZ_ORG_STAY;}
  if(o->virtual_id)return done_virtual(o,v,l,PLZ_VIRTUAL_MOVE,f?f->id:0);
  const char*ids[]={o->identity};return done(o,v,l,plz_entries_move_to_folder(l,ids,1,f?f->id:0));
 }
 if(o->stage==PLZ_ORG_CONFIRM){if(o->selected!=1)return plz_org_cancel(o);return done(o,v,l,plz_folder_delete(l,o->folder));}
 if(o->stage!=PLZ_ORG_ACTIONS||o->selected>=o->count)return PLZ_ORG_STAY;
 o->pending=o->actions[o->selected];o->result=PLZ_OK;
 switch(o->pending){
 case PLZ_ORG_CREATE:o->name[0]=0;o->selected=0;o->stage=PLZ_ORG_NAME;return PLZ_ORG_STAY;
 case PLZ_ORG_RENAME_FOLDER:{const PlzFolder*f=folder_by_id(l,o->folder);if(!f){o->result=PLZ_NOT_FOUND;return PLZ_ORG_STAY;}strcpy(o->name,f->name);o->selected=0;o->stage=PLZ_ORG_NAME;return PLZ_ORG_STAY;}
 case PLZ_ORG_FOLDER_STYLE:o->selected=plz_library_folder_style(l);o->stage=PLZ_ORG_FOLDER_STYLE_PICK;return PLZ_ORG_STAY;
 case PLZ_ORG_FOLDER_ICON:{const PlzFolder*f=folder_by_id(l,o->folder);if(!f){o->result=PLZ_NOT_FOUND;return PLZ_ORG_STAY;}o->selected=f->icon;o->stage=PLZ_ORG_ICONS;return PLZ_ORG_STAY;}
 case PLZ_ORG_FOLDER_COLOR:{const PlzFolder*f=folder_by_id(l,o->folder);if(!f){o->result=PLZ_NOT_FOUND;return PLZ_ORG_STAY;}o->selected=0;for(size_t i=0;i<plz_org_color_count();i++)if(plz_org_color(i)==f->color)o->selected=i;o->stage=PLZ_ORG_COLOR;return PLZ_ORG_STAY;}
 case PLZ_ORG_ALIAS:{const PlzEntry*e=plz_entry_find(l,o->identity);if(!e){o->result=PLZ_NOT_FOUND;return PLZ_ORG_STAY;}strcpy(o->name,plz_entry_display_name(e));o->selected=0;o->stage=PLZ_ORG_NAME;return PLZ_ORG_STAY;}
 case PLZ_ORG_IMPORT_STARS:o->stage=PLZ_ORG_CLOSED;return PLZ_ORG_IMPORT_REQUESTED;
 case PLZ_ORG_SHOW_INFO:o->stage=PLZ_ORG_INFO;return PLZ_ORG_STAY;
 case PLZ_ORG_CLEAR_ALIAS:return done(o,v,l,plz_entry_alias(l,o->identity,""));
 case PLZ_ORG_DELETE_FOLDER:o->selected=0;o->stage=PLZ_ORG_CONFIRM;return PLZ_ORG_STAY;
 case PLZ_ORG_PLACEMENT:o->stage=PLZ_ORG_CLOSED;return PLZ_ORG_PLACEMENT_REQUESTED;
 case PLZ_ORG_LINK_BRERUN:o->stage=PLZ_ORG_CLOSED;return PLZ_ORG_BRERUN_LINK_REQUESTED;
 case PLZ_ORG_UNLINK_BRERUN:o->stage=PLZ_ORG_CLOSED;return PLZ_ORG_BRERUN_UNLINK_REQUESTED;
 case PLZ_ORG_RELOAD_ARTWORK:o->stage=PLZ_ORG_CLOSED;return PLZ_ORG_RELOAD_ARTWORK_REQUESTED;
 case PLZ_ORG_MULTI_SELECT:o->stage=PLZ_ORG_CLOSED;return PLZ_ORG_MULTI_REQUESTED;
 case PLZ_ORG_MOVE:o->selected=0;o->stage=PLZ_ORG_FOLDER_PICK;return PLZ_ORG_STAY;
 case PLZ_ORG_PIN_HOME:case PLZ_ORG_UNPIN_HOME:if(o->virtual_id)return done_virtual(o,v,l,o->pending==PLZ_ORG_PIN_HOME?PLZ_VIRTUAL_PIN:PLZ_VIRTUAL_UNPIN,0);return done(o,v,l,plz_entry_on_home(l,o->identity,o->pending==PLZ_ORG_PIN_HOME));
 case PLZ_ORG_REMOVE:{if(o->virtual_id)return done_virtual(o,v,l,PLZ_VIRTUAL_MOVE,0);const char*ids[]={o->identity};return done(o,v,l,plz_entries_move_to_folder(l,ids,1,0));}
 case PLZ_ORG_HIDE_FOLDER:case PLZ_ORG_UNHIDE_FOLDER:return done(o,v,l,plz_folder_hidden(l,o->folder,o->pending==PLZ_ORG_HIDE_FOLDER));
 case PLZ_ORG_FOLDER_EARLIER:case PLZ_ORG_FOLDER_LATER:return done(o,v,l,plz_folder_move_order(l,o->folder,o->pending==PLZ_ORG_FOLDER_EARLIER?-1:1,v->kind!=PLZ_VIEW_HOME));
 case PLZ_ORG_HIDE:{const PlzEntry*e=plz_entry_find(l,o->identity);return done(o,v,l,e?plz_entry_hidden(l,o->identity,!e->hidden):PLZ_NOT_FOUND);}
 case PLZ_ORG_FAVOURITE:{if(o->virtual_id)return done_virtual(o,v,l,PLZ_VIRTUAL_FAVOURITE,0);const PlzEntry*e=plz_entry_find(l,o->identity);return done(o,v,l,e?plz_entry_favourite(l,o->identity,!e->favourite):PLZ_NOT_FOUND);}
 case PLZ_ORG_EARLIER:case PLZ_ORG_LATER:return done(o,v,l,plz_library_view_reorder(v,l,o->pending==PLZ_ORG_EARLIER?-1:1));
 case PLZ_ORG_SORT_CATEGORY:case PLZ_ORG_SORT_RECENT:case PLZ_ORG_SORT_ASC:case PLZ_ORG_SORT_DESC:case PLZ_ORG_SORT_FAV:case PLZ_ORG_SORT_DISCOVERY:{
  PlzSortMode m=o->pending==PLZ_ORG_SORT_ASC?PLZ_SORT_NAME_ASC:o->pending==PLZ_ORG_SORT_DESC?PLZ_SORT_NAME_DESC:o->pending==PLZ_ORG_SORT_FAV?PLZ_SORT_FAVOURITES:o->pending==PLZ_ORG_SORT_CATEGORY?PLZ_SORT_CATEGORY:o->pending==PLZ_ORG_SORT_RECENT?PLZ_SORT_RECENT:PLZ_SORT_DISCOVERY;
  if(!plz_library_view_sort(v,l,m)){o->result=PLZ_INVALID;return PLZ_ORG_STAY;}if(!v->scoped_sort)(void)plz_library_set_sort(l,m);o->stage=PLZ_ORG_CLOSED;return PLZ_ORG_VIEW_CHANGED;
 }
 }
 return PLZ_ORG_STAY;
}
