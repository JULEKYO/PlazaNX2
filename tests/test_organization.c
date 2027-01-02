#include "organization.h"
#include "organization_view.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef struct {PlzRect box[80];size_t n;} Bounds;
static void rect(void*c,PlzRect b,int r,uint32_t col){(void)c;(void)r;(void)col;assert(b.x>=0&&b.y>=0&&b.w>0&&b.h>0&&b.x+b.w<=1280&&b.y+b.h<=720);}
static void txt(void*c,PlzRect b,int s,uint32_t col,PlzTextAlign a,const char*t){(void)a;assert(s>0&&t);rect(c,b,0,col);Bounds*x=c;assert(x->n<80);for(size_t i=0;i<x->n;i++){PlzRect q=x->box[i];assert(b.x>=q.x+q.w||q.x>=b.x+b.w||b.y>=q.y+q.h||q.y>=b.y+b.h);}x->box[x->n++]=b;}
static void paint(const PlzOrganization*o,const PlzLibrary*l){Bounds b={0};PlzPaint p={rect,txt,&b,NULL};for(unsigned st=0;st<PLZ_STYLE_COUNT;st++){b.n=0;plz_org_paint(o,l,&p,(PlzStyle)st,NULL);}}
static void select(PlzOrganization*o,PlzOrgAction a){for(size_t i=0;i<o->count;i++)if(o->actions[i]==a){o->selected=i;return;}assert(0);}
static void type(PlzOrganization*o,PlzLibraryView*v,PlzLibrary*l,const char*s){for(;*s;s++){size_t i;for(i=0;i<plz_org_key_count()-1;i++)if(plz_org_key(i)[0]==*s)break;assert(i<plz_org_key_count()-1);o->selected=i;assert(plz_org_accept(o,v,l)==PLZ_ORG_STAY);}}
int main(void){
 PlzLibrary*l=plz_library_new(8);assert(l);const char*a="sdmc:/switch/a.nro",*g="sdmc:/Games/g.nup";
 assert(plz_entry_discover(l,a,"App",PLZ_HOME_BREW)==PLZ_OK);assert(plz_entry_discover(l,g,"Game",PLZ_NUP_INVENTORY)==PLZ_OK);
 PlzLibraryView v;plz_library_view_init(&v);assert(plz_library_view_rebuild(&v,l));
 PlzOrganization o;plz_org_open(&o,&v,l);paint(&o,l);select(&o,PLZ_ORG_CREATE);assert(plz_org_accept(&o,&v,l)==PLZ_ORG_STAY);
 assert(plz_org_pointer(&o,l,105,242)==PLZ_ORG_PTR_ACCEPT&&plz_org_accept(&o,&v,l)==PLZ_ORG_STAY);
 assert(strlen(o.name)==1);assert(plz_org_pointer(&o,l,235,591)==PLZ_ORG_PTR_BACKSPACE);plz_org_backspace(&o);assert(!*o.name);
 assert(plz_org_pointer(&o,l,1050,590)==PLZ_ORG_PTR_BACK);assert(plz_org_cancel(&o)==PLZ_ORG_CANCEL&&plz_folder_count(l)==0);
 plz_org_open(&o,&v,l);assert(o.count>8);assert(plz_org_pointer(&o,l,765,604)==PLZ_ORG_PTR_NONE&&o.selected==8);paint(&o,l);assert(plz_org_pointer(&o,l,765,604)==PLZ_ORG_PTR_NONE&&o.selected==8);assert(plz_org_pointer(&o,l,175,604)==PLZ_ORG_PTR_NONE&&o.selected==0);
 select(&o,PLZ_ORG_CREATE);assert(plz_org_accept(&o,&v,l)==PLZ_ORG_STAY);type(&o,&v,l,"RETRO");paint(&o,l);assert(plz_org_pointer(&o,l,625,590)==PLZ_ORG_PTR_SAVE);assert(plz_org_finish_name(&o,&v,l)==PLZ_ORG_CHANGED&&plz_folder_count(l)==1);
 uint32_t f=plz_folder_at(l,0)->id;
 plz_org_open(&o,&v,l);select(&o,PLZ_ORG_RENAME_FOLDER);assert(plz_org_accept(&o,&v,l)==PLZ_ORG_STAY);
 while(*o.name)plz_org_backspace(&o);
 type(&o,&v,l,"GAMES");assert(plz_org_finish_name(&o,&v,l)==PLZ_ORG_CHANGED&&!strcmp(plz_folder_at(l,0)->name,"GAMES"));
 plz_org_open(&o,&v,l);select(&o,PLZ_ORG_FOLDER_COLOR);assert(plz_org_accept(&o,&v,l)==PLZ_ORG_STAY);paint(&o,l);
 o.selected=4;assert(plz_org_accept(&o,&v,l)==PLZ_ORG_CHANGED&&plz_folder_at(l,0)->color==plz_org_color(4));
 plz_org_open(&o,&v,l);select(&o,PLZ_ORG_FOLDER_ICON);assert(plz_org_accept(&o,&v,l)==PLZ_ORG_STAY);paint(&o,l);
 o.selected=6;assert(plz_org_accept(&o,&v,l)==PLZ_ORG_CHANGED&&plz_folder_at(l,0)->icon==6);
 plz_org_open(&o,&v,l);select(&o,PLZ_ORG_FOLDER_STYLE);assert(plz_org_accept(&o,&v,l)==PLZ_ORG_STAY);paint(&o,l);
 o.selected=1;assert(plz_org_accept(&o,&v,l)==PLZ_ORG_CHANGED&&plz_library_folder_style(l)==1);
 assert(plz_library_view_select(&v,l,PLZ_VIEW_ALL,0));plz_org_open(&o,&v,l);select(&o,PLZ_ORG_MOVE);assert(plz_org_accept(&o,&v,l)==PLZ_ORG_STAY);paint(&o,l);
 plz_org_move(&o,l,0,1);assert(plz_org_accept(&o,&v,l)==PLZ_ORG_CHANGED&&plz_entry_find(l,a)->folder==f);
 assert(plz_library_view_choose(&v,1));plz_org_open(&o,&v,l);select(&o,PLZ_ORG_MOVE);assert(plz_org_accept(&o,&v,l)==PLZ_ORG_STAY);plz_org_move(&o,l,0,1);assert(plz_org_accept(&o,&v,l)==PLZ_ORG_CHANGED&&plz_entry_find(l,g)->folder==f);
 plz_org_open(&o,&v,l);select(&o,PLZ_ORG_FAVOURITE);assert(plz_org_accept(&o,&v,l)==PLZ_ORG_CHANGED&&plz_entry_find(l,g)->favourite);
 plz_org_open(&o,&v,l);select(&o,PLZ_ORG_HIDE);assert(plz_org_accept(&o,&v,l)==PLZ_ORG_CHANGED&&plz_entry_find(l,g)->hidden);
 assert(plz_library_view_select(&v,l,PLZ_VIEW_HIDDEN,0));plz_org_open(&o,&v,l);select(&o,PLZ_ORG_HIDE);assert(plz_org_accept(&o,&v,l)==PLZ_ORG_CHANGED&&!plz_entry_find(l,g)->hidden);
 assert(plz_library_view_select(&v,l,PLZ_VIEW_FOLDER,f));plz_org_open(&o,&v,l);select(&o,PLZ_ORG_DELETE_FOLDER);assert(plz_org_accept(&o,&v,l)==PLZ_ORG_STAY);paint(&o,l);assert(plz_org_accept(&o,&v,l)==PLZ_ORG_CANCEL&&plz_folder_count(l)==1);
 plz_org_open(&o,&v,l);select(&o,PLZ_ORG_DELETE_FOLDER);plz_org_accept(&o,&v,l);plz_org_move(&o,l,0,1);
 assert(plz_org_accept(&o,&v,l)==PLZ_ORG_CHANGED&&plz_folder_count(l)==0&&v.kind==PLZ_VIEW_ALL);
 assert(!plz_entry_find(l,a)->folder&&!plz_entry_find(l,g)->folder&&plz_entry_find(l,g)->favourite);
 assert(!strcmp(plz_entry_find(l,a)->path,a)&&!strcmp(plz_entry_find(l,g)->path,g));
 plz_org_open(&o,&v,l);select(&o,PLZ_ORG_SORT_DESC);assert(plz_org_accept(&o,&v,l)==PLZ_ORG_VIEW_CHANGED&&v.sort==PLZ_SORT_NAME_DESC);
 assert(plz_library_view_choose(&v,1));assert(!strcmp(plz_library_view_entry(&v,l,1)->path,a));
 plz_org_open(&o,&v,l);select(&o,PLZ_ORG_ALIAS);assert(plz_org_accept(&o,&v,l)==PLZ_ORG_STAY);paint(&o,l);
 while(*o.name)plz_org_backspace(&o);
 type(&o,&v,l,"Z APP");
 assert(plz_org_finish_name(&o,&v,l)==PLZ_ORG_CHANGED&&v.selected==0);
 assert(!strcmp(plz_entry_display_name(plz_library_view_entry(&v,l,0)),"Z APP"));
 assert(!strcmp(plz_entry_find(l,a)->name,"App")&&!strcmp(plz_entry_find(l,a)->path,a));
 plz_org_open(&o,&v,l);select(&o,PLZ_ORG_CLEAR_ALIAS);assert(plz_org_accept(&o,&v,l)==PLZ_ORG_CHANGED&&v.selected==1);
 plz_org_open(&o,&v,l);select(&o,PLZ_ORG_SORT_DISCOVERY);assert(plz_org_accept(&o,&v,l)==PLZ_ORG_VIEW_CHANGED&&plz_library_sort_mode(l)==PLZ_SORT_DISCOVERY);
 assert(plz_library_view_choose(&v,0));plz_org_open(&o,&v,l);select(&o,PLZ_ORG_LATER);assert(plz_org_accept(&o,&v,l)==PLZ_ORG_CHANGED&&v.selected==1);
 assert(!strcmp(plz_library_view_entry(&v,l,1)->path,a));
 plz_org_open(&o,&v,l);select(&o,PLZ_ORG_SORT_CATEGORY);assert(plz_org_accept(&o,&v,l)==PLZ_ORG_VIEW_CHANGED&&plz_library_sort_mode(l)==PLZ_SORT_CATEGORY);
 plz_org_open(&o,&v,l);select(&o,PLZ_ORG_SHOW_INFO);assert(plz_org_accept(&o,&v,l)==PLZ_ORG_STAY&&o.stage==PLZ_ORG_INFO);paint(&o,l);PlzArtworkReport report={.state=PLZ_ARTWORK_DECODED,.width=8,.height=8,.bytes=120};strcpy(report.filename,"0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef.png");Bounds bounds={0};PlzPaint pp={rect,txt,&bounds,NULL};for(unsigned st=0;st<PLZ_STYLE_COUNT;st++){bounds.n=0;plz_org_paint_artwork(&o,l,&pp,(PlzStyle)st,NULL,&report,"Cache ready",true);}assert(plz_org_artwork_reload_touch(100,600)&&!plz_org_artwork_reload_touch(500,600)&&!plz_org_artwork_reload_touch(100,640));assert(plz_org_accept(&o,&v,l)==PLZ_ORG_CANCEL);
 plz_org_open(&o,&v,l);select(&o,PLZ_ORG_IMPORT_STARS);assert(plz_org_accept(&o,&v,l)==PLZ_ORG_IMPORT_REQUESTED);
 /* The same ordinary folder picker accepts typed built-ins, no fake NRO path. */
 uint32_t typed_folder=0;assert(plz_folder_create(l,"PLAZA TOOLS",0x597c9b,&typed_folder)==PLZ_OK);
 v.virtual_enabled=true;assert(plz_library_view_select(&v,l,PLZ_VIEW_ALL,0));size_t typed=SIZE_MAX;for(size_t i=0;i<v.count;i++){const PlzVirtualApp*app=plz_library_view_virtual(&v,i);if(app&&app->id==PLZ_VAPP_MUSIC)typed=i;}assert(typed!=SIZE_MAX&&plz_library_view_choose(&v,typed));
 plz_org_open(&o,&v,l);assert(o.virtual_id==PLZ_VAPP_MUSIC&&!o.identity[0]&&o.actions[0]==PLZ_ORG_PIN_HOME);paint(&o,l);
 select(&o,PLZ_ORG_MOVE);assert(plz_org_accept(&o,&v,l)==PLZ_ORG_STAY&&o.stage==PLZ_ORG_FOLDER_PICK);paint(&o,l);plz_org_move(&o,l,0,1);assert(plz_org_accept(&o,&v,l)==PLZ_ORG_VIRTUAL_CHANGED&&plz_library_view_virtual_folder_id(&v,PLZ_VAPP_MUSIC)==typed_folder);
 assert(plz_library_view_open_folder(&v,l,typed_folder)&&v.count==1&&plz_library_view_virtual(&v,0)->id==PLZ_VAPP_MUSIC);
 plz_org_open(&o,&v,l);select(&o,PLZ_ORG_FAVOURITE);assert(plz_org_accept(&o,&v,l)==PLZ_ORG_VIRTUAL_CHANGED&&plz_library_view_virtual_favourite(&v,PLZ_VAPP_MUSIC));
 plz_org_open(&o,&v,l);select(&o,PLZ_ORG_REMOVE);assert(plz_org_accept(&o,&v,l)==PLZ_ORG_VIRTUAL_CHANGED&&v.count==0);
 assert(plz_library_view_select(&v,l,PLZ_VIEW_HOME,0)&&plz_library_view_virtual_on_home(&v,l,PLZ_VAPP_MUSIC)&&plz_library_view_virtual_favourite(&v,PLZ_VAPP_MUSIC));
 assert(plz_entry_count(l)==2);
 plz_library_free(l);puts("PASS folder create/rename/move apps and games/delete-confirm, hide/unhide/favourite/sort, exact paths, controller keyboard and nonoverlapping views");
}
