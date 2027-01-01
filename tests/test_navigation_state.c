/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "navigation_state.h"
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
int __real_rename(const char*,const char*);
static int fail_after_rotate;
static unsigned calls,overwrites;
int __wrap_rename(const char*from,const char*to){
 struct stat st;calls++;
 if(!lstat(to,&st)){overwrites++;errno=EEXIST;return -1;}
 if(errno!=ENOENT)return -1;
 if(fail_after_rotate==2){errno=EIO;return -1;}
 int r=__real_rename(from,to);size_t n=strlen(to);
 if(!r&&fail_after_rotate==1&&n>=4&&!strcmp(to+n-4,".bak"))fail_after_rotate=2;
 return r;
}
static size_t row(const PlzLibraryView*v,const PlzLibrary*l,const char*id){for(size_t i=0;i<v->count;i++){const PlzEntry*e=plz_library_view_entry(v,l,i);if(e&&!strcmp(e->path,id))return i;}return SIZE_MAX;}
static size_t folder_row(const PlzLibraryView*v,const PlzLibrary*l,uint32_t id){for(size_t i=0;i<v->count;i++){const PlzFolder*f=plz_library_view_folder(v,l,i);if(f&&f->id==id)return i;}return SIZE_MAX;}
static void paths(char*out,const char*d,const char*n){assert(snprintf(out,512,"%s/%s",d,n)<512);}
int main(void){
 PlzLibrary*l=plz_library_new(64);assert(l);PlzLibraryView*v=malloc(sizeof*v),*restored=malloc(sizeof*restored);assert(v&&restored);plz_library_view_init(v);
 const char*game="title:0000000000000012",*target="sdmc:/switch/a23.nro";
 for(unsigned i=0;i<32;i++){char path[64],name[32];snprintf(path,sizeof path,"sdmc:/switch/a%02u.nro",i);snprintf(name,sizeof name,"App %02u",i);assert(plz_entry_discover(l,path,name,PLZ_HOME_BREW)==PLZ_OK);}
 assert(plz_entry_discover_installed(l,0x12,"Game",PLZ_PLATFORM_SWITCH2)==PLZ_OK);
 uint32_t f;assert(plz_folder_create(l,"Tools",0,&f)==PLZ_OK);
 assert(plz_library_view_select(v,l,PLZ_VIEW_HOME,0)&&plz_library_view_choose(v,row(v,l,target))&&v->selected>=23);
 PlzNavigationState s,q;assert(plz_navigation_capture(v,l,&s)&&plz_navigation_valid(&s)&&!strcmp(s.identity,target));
 char d[]="/tmp/plz-nav-XXXXXX";assert(mkdtemp(d));
 assert(plz_navigation_load(d,&q)==PLZ_NAV_MISSING&&plz_navigation_save(d,&s)==PLZ_NAV_OK&&plz_navigation_load(d,&q)==PLZ_NAV_OK);
 assert(plz_navigation_restore(&q,l,restored)==PLZ_NAV_EXACT&&restored->kind==PLZ_VIEW_HOME&&restored->selected==v->selected);
 /* Sort/metadata changes alter row/page but exact identity wins. */
 assert(plz_entry_favourite(l,target,true)==PLZ_OK);
 assert(plz_navigation_restore(&q,l,restored)==PLZ_NAV_EXACT&&restored->selected==row(restored,l,target)&&restored->selected!=v->selected);
 assert(plz_entry_hidden(l,target,true)==PLZ_OK);
 assert(plz_navigation_restore(&q,l,restored)==PLZ_NAV_ROW_FALLBACK&&restored->selected<restored->count&&row(restored,l,target)==SIZE_MAX);
 assert(plz_entry_hidden(l,target,false)==PLZ_OK&&plz_entry_folder(l,target,f)==PLZ_OK);
 assert(plz_library_view_select(v,l,PLZ_VIEW_HOME,0)&&plz_library_view_choose(v,folder_row(v,l,f))&&plz_navigation_capture(v,l,&s)&&s.selected_folder==f);
 assert(plz_navigation_restore(&s,l,restored)==PLZ_NAV_EXACT&&plz_library_view_folder(restored,l,restored->selected)->id==f);
 assert(plz_library_view_open_folder(v,l,f)&&plz_library_view_sort(v,l,PLZ_SORT_NAME_DESC)&&plz_navigation_capture(v,l,&s)&&s.kind==PLZ_VIEW_FOLDER&&s.home_origin);
 assert(plz_navigation_restore(&s,l,restored)==PLZ_NAV_EXACT&&restored->folder==f&&restored->sort==PLZ_SORT_NAME_DESC&&restored->home_origin);
 assert(plz_navigation_save(d,&s)==PLZ_NAV_OK);
 /* Hidden/deleted custom folders safely drop back to Home; deleting never changes identity. */
 assert(plz_folder_hidden(l,f,true)==PLZ_OK&&plz_navigation_restore(&s,l,restored)==PLZ_NAV_HOME_FALLBACK&&restored->kind==PLZ_VIEW_HOME);
 assert(plz_folder_delete(l,f)==PLZ_OK&&plz_navigation_restore(&s,l,restored)==PLZ_NAV_HOME_FALLBACK&&restored->kind==PLZ_VIEW_HOME&&restored->selected==row(restored,l,target));
 /* Generated Switch 2 folder tracks exact system identity and scoped order. */
 assert(plz_library_view_open_folder(v,l,PLZ_FOLDER_AUTO_SWITCH2)&&plz_navigation_capture(v,l,&s)&&s.generated_folder&&s.folder==PLZ_FOLDER_AUTO_SWITCH2&&!strcmp(s.identity,game));
 assert(plz_navigation_restore(&s,l,restored)==PLZ_NAV_EXACT&&restored->generated_folder&&restored->kind==PLZ_VIEW_SWITCH2);
 assert(plz_entry_game_platform(l,game,PLZ_PLATFORM_UNKNOWN)==PLZ_OK&&plz_navigation_restore(&s,l,restored)==PLZ_NAV_ROW_FALLBACK&&!restored->count);
 assert(plz_entry_game_platform(l,game,PLZ_PLATFORM_SWITCH2)==PLZ_OK&&plz_navigation_restore(&s,l,restored)==PLZ_NAV_EXACT);
 /* Search context captured exactly; not persisted for any other view. */
 assert(plz_library_view_search(v,l,"App 23",PLZ_SEARCH_HOMEBREW)&&plz_navigation_capture(v,l,&s)&&!strcmp(s.query,"App 23")&&s.filter==PLZ_SEARCH_HOMEBREW);
 assert(plz_navigation_restore(&s,l,restored)==PLZ_NAV_EXACT&&restored->kind==PLZ_VIEW_SEARCH&&!strcmp(restored->query,"App 23"));
 assert(plz_navigation_save(d,&s)==PLZ_NAV_OK);
 PlzNavigationState old=s;
 assert(plz_library_view_select(v,l,PLZ_VIEW_HOME,0)&&plz_navigation_capture(v,l,&s)&&!s.query[0]&&s.filter==PLZ_SEARCH_ALL);
 fail_after_rotate=1;assert(plz_navigation_save(d,&s)==PLZ_NAV_IO);fail_after_rotate=0;
 assert(plz_navigation_load(d,&q)==PLZ_NAV_OK&&q.kind==old.kind&&!strcmp(q.identity,old.identity));
 assert(plz_navigation_save(d,&s)==PLZ_NAV_OK&&plz_navigation_load(d,&q)==PLZ_NAV_OK&&q.kind==PLZ_VIEW_HOME);
 PlzNavigationState invalid=s;strcpy(invalid.identity,"sdmc:/../save.nro");assert(plz_navigation_save(d,&invalid)==PLZ_NAV_INVALID);
 invalid=s;invalid.fallback=PLZ_VIEW_MAX;assert(plz_navigation_save(d,&invalid)==PLZ_NAV_INVALID);
 invalid=s;strcpy(invalid.query,"leaked");assert(plz_navigation_save(d,&invalid)==PLZ_NAV_INVALID);
 char primary[512],bak[512],tmp[512],corrupt[512],outside[512];paths(primary,d,"navigation.v1");paths(bak,d,"navigation.v1.bak");paths(tmp,d,"navigation.v1.tmp");paths(corrupt,d,"navigation.v1.corrupt");paths(outside,d,"outside");
 FILE*file=fopen(tmp,"wb");assert(file&&fputs("unknown",file)>=0&&!fclose(file));assert(plz_navigation_save(d,&s)==PLZ_NAV_IO&&!unlink(tmp));
 file=fopen(outside,"wb");assert(file&&fputs("outside",file)>=0&&!fclose(file));assert(!symlink(outside,tmp));assert(plz_navigation_save(d,&s)==PLZ_NAV_IO&&!unlink(tmp));
 file=fopen(primary,"r+b");assert(file&&fseek(file,8,SEEK_SET)==0&&fputc(255,file)==255&&!fclose(file));
 assert(plz_navigation_load(d,&q)==PLZ_NAV_OK&&q.kind==PLZ_VIEW_SEARCH);
 assert(plz_navigation_save(d,&s)==PLZ_NAV_OK&&!access(corrupt,F_OK));
 assert(!unlink(primary)&&!unlink(bak)&&!unlink(corrupt)&&!unlink(outside)&&!rmdir(d)&&calls>8&&overwrites==0);
 free(v);free(restored);plz_library_free(l);
 printf("PASS navigation exact identity, page/folder/search restore, hidden/deleted fallback, deferred platform and FAT %u non-overwrite renames\n",calls);
}
