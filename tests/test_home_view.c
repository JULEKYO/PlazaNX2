/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "library_view.h"
#include "organization.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
static void action(PlzOrganization*o,PlzOrgAction a){for(size_t i=0;i<o->count;i++)if(o->actions[i]==a){o->selected=i;return;}assert(!"missing organization action");}
static size_t row_for(const PlzLibraryView*v,const PlzLibrary*l,const char*path){
 for(size_t i=0;i<v->count;i++){const PlzEntry*e=plz_library_view_entry(v,l,i);if(e&&!strcmp(e->path,path))return i;}
 return SIZE_MAX;
}
static uint32_t folder_for(const PlzLibraryView*v,const PlzLibrary*l,const char*name){
 for(size_t i=0;i<v->count;i++){const PlzFolder*f=plz_library_view_folder(v,l,i);if(f&&!strcmp(f->name,name))return f->id;}
 return 0;
}
static void cleanup(const char*d){char p[512];snprintf(p,sizeof p,"%s/plz-library.v1",d);assert(!unlink(p));snprintf(p,sizeof p,"%s/plz-library.v1.bak",d);assert(!unlink(p));assert(!rmdir(d));}
static void home(void){
 PlzLibrary*l=plz_library_new(32);assert(l);PlzLibraryView v;plz_library_view_init(&v);PlzOrganization o;
 const char*a="sdmc:/switch/a.nro",*z="sdmc:/switch/z.nro",*hidden="sdmc:/switch/hidden.nro",*grouped="sdmc:/switch/grouped.nro";
 const char*sw1="title:0000000000000001",*sw2="title:0000000000000002",*unknown="title:0000000000000003";
 const char*content="sdmc:/Games/content.nup",*private_file="sdmc:/kaiHEN/bin/private.nsp";
 assert(plz_entry_discover(l,a,"Alpha",PLZ_HOME_BREW)==PLZ_OK&&plz_entry_discover(l,z,"Zulu",PLZ_HOME_BREW)==PLZ_OK);
 assert(plz_entry_favourite(l,z,true)==PLZ_OK&&plz_entry_discover(l,hidden,"Hidden",PLZ_HOME_BREW)==PLZ_OK&&plz_entry_hidden(l,hidden,true)==PLZ_OK);
 assert(plz_entry_discover(l,grouped,"Grouped",PLZ_HOME_BREW)==PLZ_OK);
 uint32_t f;assert(plz_folder_create(l,"Tools",0,&f)==PLZ_OK&&plz_entry_folder(l,grouped,f)==PLZ_OK);
 assert(plz_entry_discover_installed(l,1,"SW1",PLZ_PLATFORM_SWITCH1)==PLZ_OK&&plz_entry_discover_installed(l,2,"SW2",PLZ_PLATFORM_SWITCH2)==PLZ_OK&&plz_entry_discover_installed(l,3,"Unknown",PLZ_PLATFORM_UNKNOWN)==PLZ_OK);
 assert(plz_entry_discover(l,content,"Update content",PLZ_NUP_INVENTORY)==PLZ_OK&&plz_entry_content_only(l,content,true)==PLZ_OK);
 assert(plz_entry_discover(l,private_file,"Private",PLZ_ARCHIVE_INVENTORY)==PLZ_OK);
 assert(plz_entry_on_home(l,content,true)==PLZ_INVALID&&plz_entry_on_home(l,private_file,true)==PLZ_INVALID&&plz_entry_on_home(l,a,true)==PLZ_INVALID);
 assert(plz_library_view_select(&v,l,PLZ_VIEW_HOME,0)&&v.count==6);
 assert(plz_library_view_entry(&v,l,0)&&!strcmp(plz_library_view_entry(&v,l,0)->path,z)&&plz_library_view_folder(&v,l,1));
 uint32_t auto1=folder_for(&v,l,"Switch games"),auto2=folder_for(&v,l,"Switch 2 games"),autou=folder_for(&v,l,"Unknown games");
 assert(auto1&&auto2&&autou&&folder_for(&v,l,"Tools")==f&&plz_library_view_is_auto_folder(autou));
 assert(row_for(&v,l,z)==0&&row_for(&v,l,a)==5&&row_for(&v,l,hidden)==SIZE_MAX&&row_for(&v,l,grouped)==SIZE_MAX&&row_for(&v,l,sw1)==SIZE_MAX);
 assert(plz_library_view_open_folder(&v,l,auto1)&&v.generated_folder&&v.home_origin&&v.count==1&&row_for(&v,l,sw1)==0);
 plz_org_open(&o,&v,l);action(&o,PLZ_ORG_PIN_HOME);assert(plz_org_accept(&o,&v,l)==PLZ_ORG_CHANGED&&plz_entry_find(l,sw1)->on_home);
 assert(plz_library_view_select(&v,l,PLZ_VIEW_HOME,0)&&v.count==7&&row_for(&v,l,sw1)==6);
 assert(plz_library_view_open_folder(&v,l,auto1)&&row_for(&v,l,sw1)==0); /* shortcut preserves auto membership */
 assert(plz_library_view_open_folder(&v,l,autou)&&v.generated_folder&&row_for(&v,l,unknown)!=SIZE_MAX);
 assert(plz_library_view_select(&v,l,PLZ_VIEW_HOME,0)&&plz_library_view_open_folder(&v,l,f)&&row_for(&v,l,grouped)==0);
 assert(plz_library_view_select(&v,l,PLZ_VIEW_HOME,0)&&plz_library_view_choose(&v,row_for(&v,l,sw1)));
 assert(plz_library_view_rebuild(&v,l)&&v.selected==row_for(&v,l,sw1));
 v.home_emulators=true;assert(plz_library_view_select(&v,l,PLZ_VIEW_HOME,0));assert(folder_for(&v,l,"Emulators")==PLZ_FOLDER_AUTO_EMULATORS);
 assert(row_for(&v,l,z)==0&&row_for(&v,l,a)>0);size_t em=SIZE_MAX;for(size_t i=0;i<v.count;i++){const PlzFolder*ef=plz_library_view_folder(&v,l,i);if(ef&&ef->id==PLZ_FOLDER_AUTO_EMULATORS)em=i;}assert(em>0&&em<row_for(&v,l,a));assert(plz_library_view_choose(&v,em)&&plz_library_view_rebuild(&v,l)&&v.selected==em);assert(!plz_library_view_open_folder(&v,l,PLZ_FOLDER_AUTO_EMULATORS));
 char d[]="/tmp/plz-home-XXXXXX";assert(mkdtemp(d));assert(plz_library_save(l,d)==PLZ_CONFIG_OK);
 PlzLibrary*loaded=plz_library_new(32);assert(loaded&&plz_library_load(loaded,d)==PLZ_CONFIG_OK);
 assert(plz_entry_find(loaded,sw1)->on_home&&!plz_entry_find(loaded,sw2)->on_home&&!plz_entry_find(loaded,a)->on_home);
 /* Metadata refreshed from scan does not reset pinned shortcut. */
 assert(plz_entry_discover_installed(loaded,1,"Refreshed",PLZ_PLATFORM_SWITCH1)==PLZ_OK&&plz_entry_find(loaded,sw1)->on_home);
 assert(plz_library_view_select(&v,loaded,PLZ_VIEW_HOME,0)&&plz_library_view_choose(&v,row_for(&v,loaded,sw1)));
 plz_org_open(&o,&v,loaded);action(&o,PLZ_ORG_UNPIN_HOME);assert(plz_org_accept(&o,&v,loaded)==PLZ_ORG_CHANGED&&row_for(&v,loaded,sw1)==SIZE_MAX);
 assert(plz_library_view_open_folder(&v,loaded,auto1)&&row_for(&v,loaded,sw1)==0);
 assert(plz_library_save(loaded,d)==PLZ_CONFIG_OK);assert(plz_library_load(l,d)==PLZ_CONFIG_OK&&!plz_entry_find(l,sw1)->on_home);
 cleanup(d);plz_library_free(loaded);plz_library_free(l);
}
static void max_home(void){
 PlzLibrary*l=plz_library_new(PLZ_LIBRARY_MAX);assert(l);PlzLibraryView*v=malloc(sizeof*v);assert(v);plz_library_view_init(v);
 for(unsigned i=0;i<3;i++){char id[32];snprintf(id,sizeof id,"title:%016x",i+1);assert(plz_entry_discover_installed(l,i+1,"Game",(PlzGamePlatform)i)==PLZ_OK&&plz_entry_on_home(l,id,true)==PLZ_OK);}
 for(unsigned i=3;i<PLZ_LIBRARY_MAX;i++){char p[64],name[32];snprintf(p,sizeof p,"sdmc:/switch/%04u.nro",i);snprintf(name,sizeof name,"App %04u",i);assert(plz_entry_discover(l,p,name,PLZ_HOME_BREW)==PLZ_OK);}
 for(unsigned i=0;i<PLZ_FOLDER_MAX;i++){char name[32];uint32_t id;snprintf(name,sizeof name,"Folder %03u",i);assert(plz_folder_create(l,name,0,&id)==PLZ_OK);}
 v->home_emulators=true;v->virtual_enabled=true;v->virtual_home=PLZ_VAPP_HOME_ALL;assert(plz_library_view_select(v,l,PLZ_VIEW_HOME,0)&&v->count==PLZ_VIEW_MAX);
 assert(folder_for(v,l,"Emulators")==PLZ_FOLDER_AUTO_EMULATORS);
 for(size_t i=0;i<v->count;i++)assert((plz_library_view_entry(v,l,i)!=NULL)+(plz_library_view_folder(v,l,i)!=NULL)+(plz_library_view_virtual(v,i)!=NULL)==1);
 assert(!plz_library_view_entry(v,l,v->count)&&!plz_library_view_folder(v,l,v->count));
 free(v);plz_library_free(l);
}
int main(void){home();max_home();puts("PASS mixed Home rows, automatic game folders, persistent game shortcuts, hidden/content guards, and full Home capacity including Emulators");}
