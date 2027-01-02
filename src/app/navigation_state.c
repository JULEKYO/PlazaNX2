/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "navigation_state.h"
#include "../core/config_replace.h"
#include <string.h>
#define PATH_CAP 2048
#define NAV_HEADER 40u
#define NAV_SIZE (NAV_HEADER+PLZ_PATH_CAP+PLZ_SEARCH_QUERY_CAP+4u)
static size_t length(const char*s,size_t cap){size_t n=0;if(!s)return cap;while(n<cap&&s[n])n++;return n;}
static bool safe_text(const char*s,size_t cap){
 size_t n=length(s,cap);if(n>=cap)return false;
 for(size_t i=0;i<n;i++)if((unsigned char)s[i]<32||(unsigned char)s[i]==127)return false;
 return true;
}
static uint32_t auto_id(PlzViewKind kind){
 switch(kind){case PLZ_VIEW_SWITCH1:return PLZ_FOLDER_AUTO_SWITCH1;case PLZ_VIEW_SWITCH2:return PLZ_FOLDER_AUTO_SWITCH2;case PLZ_VIEW_UNKNOWN_GAMES:return PLZ_FOLDER_AUTO_UNKNOWN;default:return 0;}
}
static bool valid_identity(const char*s){
 if(!safe_text(s,PLZ_PATH_CAP))return false;
 if(!*s)return true;
 /* Identity is opaque metadata. It is never opened, passed to a loader,
    interpreted as a filesystem path, or returned as a launch request. */
 if(!strncmp(s,"sdmc:/",6)){
  size_t n=strlen(s),start=6;if(n<10)return false;
  for(size_t i=6;i<=n;i++){unsigned char c=(unsigned char)s[i];
   if(c=='/'||!c){size_t m=i-start;if(!m||(m==1&&s[start]=='.')||(m==2&&s[start]=='.'&&s[start+1]=='.')||s[i-1]==' '||s[i-1]=='.')return false;start=i+1;}
   else if(c=='\\'||c==':'||c=='*'||c=='?'||c=='"'||c=='<'||c=='>'||c=='|')return false;
  }return true;
 }
 if(plz_rom_shortcut_identity(s))return true;
 if(strncmp(s,"title:",6)||strlen(s)!=22)return false;
 bool nonzero=false;
 for(unsigned i=6;i<22;i++){if(!((s[i]>='0'&&s[i]<='9')||(s[i]>='a'&&s[i]<='f')))return false;nonzero|=s[i]!='0';}
 return nonzero;
}
bool plz_navigation_valid(const PlzNavigationState*s){
 if(!s||(unsigned)s->kind>=PLZ_VIEW_COUNT||(unsigned)s->sort>=PLZ_SORT_COUNT||(unsigned)s->restore_sort>=PLZ_SORT_COUNT||
    s->fallback>=PLZ_VIEW_MAX||(unsigned)s->filter>=PLZ_SEARCH_FILTER_COUNT||!valid_identity(s->identity)||
    !safe_text(s->query,sizeof s->query)||(s->identity[0]&&s->selected_folder))return false;
 if(s->selected_virtual&&(!plz_virtual_app_find(s->selected_virtual)||s->identity[0]||s->selected_folder||(s->kind!=PLZ_VIEW_HOME&&s->kind!=PLZ_VIEW_ALL&&s->kind!=PLZ_VIEW_SEARCH&&s->kind!=PLZ_VIEW_FOLDER&&s->kind!=PLZ_VIEW_FAVOURITES)))return false;
 if(s->kind==PLZ_VIEW_FOLDER){if(!s->folder||plz_library_view_is_auto_folder(s->folder)||s->generated_folder)return false;}
 else if(s->generated_folder){if(!auto_id(s->kind)||s->folder!=auto_id(s->kind))return false;}
 else if(s->folder||s->home_origin)return false;
 if(s->kind!=PLZ_VIEW_SEARCH&&(s->query[0]||s->filter!=PLZ_SEARCH_ALL))return false;
 return true;
}
bool plz_navigation_capture(const PlzLibraryView*v,const PlzLibrary*l,PlzNavigationState*out){
 if(!v||!l||!out||(unsigned)v->kind>=PLZ_VIEW_COUNT||v->selected>=PLZ_VIEW_MAX||v->count>PLZ_VIEW_MAX)return false;
 PlzNavigationState s={0};s.kind=v->kind;s.sort=v->sort;s.restore_sort=v->scoped_sort?v->restore_sort:v->sort;
 s.generated_folder=v->generated_folder;s.home_origin=v->home_origin&&(v->kind==PLZ_VIEW_FOLDER||v->generated_folder);
 s.folder=v->kind==PLZ_VIEW_FOLDER?v->folder:v->generated_folder?auto_id(v->kind):0;
 s.fallback=(uint32_t)(v->count&&v->selected<v->count?v->selected:0);
 if(v->kind==PLZ_VIEW_SEARCH){if(length(v->query,sizeof v->query)>=sizeof v->query)return false;strcpy(s.query,v->query);s.filter=v->search_filter;}
 if(v->count&&v->selected<v->count){
  const PlzEntry*e=plz_library_view_entry(v,l,v->selected);const PlzFolder*f=plz_library_view_folder(v,l,v->selected);
  if(e){if(length(e->path,sizeof e->path)>=sizeof e->path)return false;strcpy(s.identity,e->path);}
  else if(f)s.selected_folder=f->id;else{const PlzVirtualApp*app=plz_library_view_virtual(v,v->selected);if(app)s.selected_virtual=app->id;}
 }
 if(!plz_navigation_valid(&s))return false;
 *out=s;return true;
}
static const PlzFolder*actual_folder(const PlzLibrary*l,uint32_t id){for(size_t i=0;i<plz_folder_count(l);i++){const PlzFolder*f=plz_folder_at(l,i);if(f&&f->id==id)return f;}return NULL;}
PlzNavigationRestore plz_navigation_restore_organization(const PlzNavigationState*s,const PlzLibrary*l,PlzLibraryView*v,bool enabled,const PlzVirtualOrganization*org){
 if(!l||!v)return PLZ_NAV_HOME_FALLBACK;
 plz_library_view_init(v);v->virtual_enabled=enabled;if(org)plz_library_view_virtual_org(v,org);
 if(!plz_navigation_valid(s)){(void)plz_library_view_select(v,l,PLZ_VIEW_HOME,0);return PLZ_NAV_HOME_FALLBACK;}
 v->sort=s->restore_sort;
 bool ok=false,home_fallback=false;
 if(s->kind==PLZ_VIEW_SEARCH)ok=plz_library_view_search(v,l,s->query,s->filter);
 else if(s->kind==PLZ_VIEW_FOLDER){
  const PlzFolder*f=actual_folder(l,s->folder);
  if(f&&!f->hidden){ok=plz_library_view_open_folder(v,l,s->folder);if(ok)v->home_origin=s->home_origin;}
 }else if(s->generated_folder){ok=plz_library_view_open_folder(v,l,s->folder);if(ok)v->home_origin=s->home_origin;}
 else ok=plz_library_view_select(v,l,s->kind,0);
 if(!ok){(void)plz_library_view_select(v,l,PLZ_VIEW_HOME,0);home_fallback=true;}
 else if(v->kind!=PLZ_VIEW_HOME&&v->kind!=PLZ_VIEW_SEARCH)(void)plz_library_view_sort(v,l,s->sort);
 for(size_t i=0;i<v->count;i++){
  const PlzEntry*e=plz_library_view_entry(v,l,i);const PlzFolder*f=plz_library_view_folder(v,l,i);
  const PlzVirtualApp*app=plz_library_view_virtual(v,i);if((e&&s->identity[0]&&!strcmp(e->path,s->identity))||(f&&s->selected_folder&&f->id==s->selected_folder)||(app&&s->selected_virtual==app->id)){
   (void)plz_library_view_choose(v,i);return home_fallback?PLZ_NAV_HOME_FALLBACK:PLZ_NAV_EXACT;
  }
 }
 if(v->count)(void)plz_library_view_choose(v,s->fallback<v->count?s->fallback:v->count-1);
 return home_fallback?PLZ_NAV_HOME_FALLBACK:PLZ_NAV_ROW_FALLBACK;
}
PlzNavigationRestore plz_navigation_restore_virtual(const PlzNavigationState*s,const PlzLibrary*l,PlzLibraryView*v,bool enabled,unsigned home_mask){PlzVirtualOrganization o={.home=home_mask};return plz_navigation_restore_organization(s,l,v,enabled,&o);}
PlzNavigationRestore plz_navigation_restore(const PlzNavigationState*s,const PlzLibrary*l,PlzLibraryView*v){return plz_navigation_restore_virtual(s,l,v,false,0);}
static void put32(unsigned char*b,uint32_t x){for(unsigned i=0;i<4;i++)b[i]=(unsigned char)(x>>(i*8));}
static uint32_t get32(const unsigned char*b){return(uint32_t)b[0]|((uint32_t)b[1]<<8)|((uint32_t)b[2]<<16)|((uint32_t)b[3]<<24);}
static uint32_t crc(const unsigned char*b,size_t n){uint32_t c=UINT32_MAX;for(size_t i=0;i<n;i++){c^=b[i];for(unsigned j=0;j<8;j++)c=(c>>1)^((0u-(c&1u))&0xedb88320u);}return c^UINT32_MAX;}
static void encode(const PlzNavigationState*s,unsigned char*b){
 memset(b,0,NAV_SIZE);memcpy(b,s->selected_virtual?"PLZNAV02":"PLZNAV01",8);
 put32(b+8,(uint32_t)s->kind);put32(b+12,(uint32_t)s->sort);put32(b+16,(uint32_t)s->restore_sort);put32(b+20,s->folder);put32(b+24,s->selected_virtual?s->selected_virtual:s->selected_folder);put32(b+28,s->fallback);put32(b+32,(uint32_t)s->filter);put32(b+36,(s->generated_folder?1u:0u)|(s->home_origin?2u:0u));
 memcpy(b+NAV_HEADER,s->identity,strlen(s->identity));memcpy(b+NAV_HEADER+PLZ_PATH_CAP,s->query,strlen(s->query));put32(b+NAV_SIZE-4,crc(b,NAV_SIZE-4));
}
static bool read_string(const unsigned char*b,size_t cap,char*out){
 size_t n=0;while(n<cap&&b[n])n++;
 if(n==cap)return false;
 for(size_t i=n;i<cap;i++)if(b[i])return false;
 memcpy(out,b,n+1);return true;
}
static bool decode(const unsigned char*b,PlzNavigationState*out){
 bool virtual_id=!memcmp(b,"PLZNAV02",8);if((!virtual_id&&memcmp(b,"PLZNAV01",8))||get32(b+NAV_SIZE-4)!=crc(b,NAV_SIZE-4))return false;
 uint32_t flags=get32(b+36);if(flags&~3u)return false;
 PlzNavigationState s={0};s.kind=(PlzViewKind)get32(b+8);s.sort=(PlzSortMode)get32(b+12);s.restore_sort=(PlzSortMode)get32(b+16);s.folder=get32(b+20);if(virtual_id){s.selected_virtual=get32(b+24);if(!s.selected_virtual)return false;}else s.selected_folder=get32(b+24);s.fallback=get32(b+28);s.filter=(PlzSearchFilter)get32(b+32);s.generated_folder=(flags&1u)!=0;s.home_origin=(flags&2u)!=0;
 if(!read_string(b+NAV_HEADER,PLZ_PATH_CAP,s.identity)||!read_string(b+NAV_HEADER+PLZ_PATH_CAP,PLZ_SEARCH_QUERY_CAP,s.query)||!plz_navigation_valid(&s))return false;
 *out=s;return true;
}
static bool path(char*out,const char*d,const char*n){
 if(!d||!*d)return false;
#ifdef __SWITCH__
 if(strcmp(d,"sdmc:/switch/Plaza-NX2/config"))return false;
#endif
 struct stat st;if(plz_config_stat(d,&st)||!S_ISDIR(st.st_mode))return false;
 int len=snprintf(out,PATH_CAP,"%s/%s",d,n);return len>0&&len<PATH_CAP;
}
static PlzNavigationResult read_pref(const char*p,PlzNavigationState*out){
 struct stat st;if(plz_config_stat(p,&st))return errno==ENOENT?PLZ_NAV_MISSING:PLZ_NAV_IO;
 if(!S_ISREG(st.st_mode)||st.st_size!=NAV_SIZE)return PLZ_NAV_INVALID;
 FILE*f=fopen(p,"rb");if(!f)return PLZ_NAV_IO;unsigned char b[NAV_SIZE];bool ok=fread(b,1,sizeof b,f)==sizeof b&&fgetc(f)==EOF;
 bool io=ferror(f);if(fclose(f))io=true;if(io)return PLZ_NAV_IO;
 return ok&&decode(b,out)?PLZ_NAV_OK:PLZ_NAV_INVALID;
}
static PlzReplaceState validator(const char*p){PlzNavigationState x;PlzNavigationResult r=read_pref(p,&x);return r==PLZ_NAV_OK?PLZ_REPLACE_VALID:r==PLZ_NAV_MISSING?PLZ_REPLACE_MISSING:r==PLZ_NAV_INVALID?PLZ_REPLACE_INVALID:PLZ_REPLACE_IO;}
PlzNavigationResult plz_navigation_load(const char*d,PlzNavigationState*out){
 char p[PATH_CAP],bak[PATH_CAP],tmp[PATH_CAP];if(!out||!path(p,d,"navigation.v1")||!path(bak,d,"navigation.v1.bak")||!path(tmp,d,"navigation.v1.tmp"))return PLZ_NAV_IO;
 PlzNavigationResult r=read_pref(p,out);if(r!=PLZ_NAV_INVALID&&r!=PLZ_NAV_MISSING)return r;
 PlzNavigationResult b=read_pref(bak,out);if(b==PLZ_NAV_OK)return b;
 if(r==PLZ_NAV_MISSING&&b==PLZ_NAV_MISSING&&read_pref(tmp,out)==PLZ_NAV_OK)return PLZ_NAV_OK;
 return b==PLZ_NAV_MISSING?r:b;
}
PlzNavigationResult plz_navigation_save(const char*d,const PlzNavigationState*s){
 if(!plz_navigation_valid(s))return PLZ_NAV_INVALID;
 char p[PATH_CAP],bak[PATH_CAP],tmp[PATH_CAP],q[PATH_CAP];
 if(!path(p,d,"navigation.v1")||!path(bak,d,"navigation.v1.bak")||!path(tmp,d,"navigation.v1.tmp")||!path(q,d,"navigation.v1.corrupt"))return PLZ_NAV_IO;
 PlzReplaceState prepared=plz_config_prepare(d,p,bak,tmp,q,validator);
 if(prepared!=PLZ_REPLACE_VALID)return prepared==PLZ_REPLACE_INVALID?PLZ_NAV_INVALID:PLZ_NAV_IO;
 unsigned char b[NAV_SIZE];encode(s,b);FILE*f=fopen(tmp,"wbx");if(!f)return PLZ_NAV_IO;
 bool ok=fwrite(b,1,sizeof b,f)==sizeof b&&fflush(f)==0;if(ok&&fsync(fileno(f)))ok=false;if(fclose(f))ok=false;
 if(!ok){remove(tmp);return PLZ_NAV_IO;}
 return plz_config_commit(d,p,bak,tmp,q,validator)?PLZ_NAV_OK:PLZ_NAV_IO;
}
