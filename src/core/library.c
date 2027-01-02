/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "library.h"
#include "config_replace.h"
#include <stdio.h>
#include <inttypes.h>
#include <errno.h>
#include <sys/stat.h>
#ifndef __SWITCH__
#include <unistd.h>
#endif
#include <stdlib.h>
#include <string.h>
struct PlzLibrary { PlzEntry *entries;uint16_t*identity_index;size_t identity_slots; size_t count,capacity,folder_count; uint32_t next_folder,last_launch;PlzSortMode sort;unsigned folder_style; PlzFolder folders[PLZ_FOLDER_MAX]; };
static size_t bounded_len(const char *s,size_t cap){size_t n=0;if(!s)return cap;while(n<cap&&s[n])n++;return n;}
static unsigned char fold(unsigned char x){return x>='A'&&x<='Z'?(unsigned char)(x+32):x;}
static bool equal_fold(const char *a,const char *b){while(*a&&*b)if(fold((unsigned char)*a++)!=fold((unsigned char)*b++))return false;return *a==*b;}
static bool path_prefix(const char*s,const char*p){while(*p){if(!*s||fold((unsigned char)*s++)!=fold((unsigned char)*p++))return false;}return *s==0||*s=='/';}
/* Reserved system and application roots, not arbitrary directories named
   "mods" or "games". kaiHEN 1.0 names its code and mod archives under
   /kaihen/bin and /kaihen/contents; exclude the complete dedicated root. */
bool plz_inventory_reserved_relative(const char*rel){
 if(!rel)return true;
 const char*roots[]={"Nintendo","kaihen","atmosphere","BreRun","switch/Plaza-NX2","config/plazanx2","config/plazanx2-rewrite"};
 for(size_t i=0;i<sizeof roots/sizeof*roots;i++)if(path_prefix(rel,roots[i]))return true;
 return false;
}
static bool component(const char*s,size_t n,const char*word){if(n!=strlen(word))return false;for(size_t i=0;i<n;i++)if(fold((unsigned char)s[i])!=fold((unsigned char)word[i]))return false;return true;}
bool plz_inventory_private_relative(const char*rel){
 if(!rel)return true;
 const char*blocked[]={"save","saves","savedata","save_data","profile","profiles","config","cache","logs","backups","contents","romfs","exefs","system","bin","lib","preload","plugins","patches","staging","tmp","temp"};
 const char*p=rel;while(*p){const char*slash=strchr(p,'/');size_t n=slash?(size_t)(slash-p):strlen(p);
  for(size_t i=0;i<sizeof blocked/sizeof*blocked;i++)if(component(p,n,blocked[i]))return true;
  if(n>=9&&component(p+n-9,9,".nxbrerun"))return true;
  if(!slash)break;
  p=slash+1;
 }
 return false;
}
bool plz_nup_library_relative(const char*rel){
 if(!rel)return false;
 const char*roots[]={"Games","roms","nx2-relink","iz2s/modules/nx2-brerun","nx2-brerun/games","nx2","switch/nx2-brerun","switch/nx2-relink"};
 for(size_t i=0;i<sizeof roots/sizeof*roots;i++)if(path_prefix(rel,roots[i]))return true;
 return false;
}
static bool suffix_fold(const char*s,const char*t){size_t n=strlen(s),m=strlen(t);return n>=m&&equal_fold(s+n-m,t);}
static bool first_number(const char*s,size_t n){return component(s,n,"0")||component(s,n,"1")||component(s,n,"00")||component(s,n,"01")||component(s,n,"000")||component(s,n,"001");}
static bool numeric(const char*s,size_t n){if(!n||n>3)return false;for(size_t i=0;i<n;i++)if(s[i]<'0'||s[i]>'9')return false;return true;}
bool plz_nup_candidate_path(const char*path){
 if(!path||bounded_len(path,PLZ_PATH_CAP)>=PLZ_PATH_CAP||strncmp(path,"sdmc:/",6))return false;
 const char*rel=path+6,*slash=strrchr(rel,'/'),*name=slash?slash+1:rel;size_t n=strlen(name);
 if(!n||name[0]=='.')return false;
 if(suffix_fold(name,".nup")){
  const char*end=name+n-4;const char*dot=end;while(dot>name&&dot[-1]!='.')dot--;
  if(dot>name){size_t m=(size_t)(end-dot);if(numeric(dot,m)&&m>=2)return first_number(dot,m);if(m>4&&component(dot,4,"part")&&numeric(dot+4,m-4))return first_number(dot+4,m-4);}
  return true;
 }
 const char*first_suffix[]={".nup.000",".nup.001",".nup.00",".nup.01",".nup.aa",".nup.part0",".nup.part1",".nup.part00",".nup.part01",".nu0"};
 for(size_t i=0;i<sizeof first_suffix/sizeof*first_suffix;i++)if(suffix_fold(name,first_suffix[i]))return true;
 /* BreRun's transfer splitter uses Games/<game>/001, and supports 00/01. */
 return slash&&strchr(rel,'/')!=slash&&plz_nup_library_relative(rel)&&n>=2&&first_number(name,n);
}
bool plz_inventory_path_allowed(const char*path){
 if(!path||bounded_len(path,PLZ_PATH_CAP)>=PLZ_PATH_CAP||strncmp(path,"sdmc:/",6))return false;
 const char*rel=path+6;if(!*rel||plz_inventory_reserved_relative(rel)||plz_inventory_private_relative(rel))return false;
 const char*name=strrchr(rel,'/');name=name?name+1:rel;
 if(equal_fold(name,"exefs.nsp")||equal_fold(name,"reload.nsp"))return false;
 const char*restricted[]={"iz2s/modules","switch/nx2-brerun","switch/nx2-brerun-test","nx2-brerun","nx2-relink","switch/nx2-relink","nx2"};
 for(size_t i=0;i<sizeof restricted/sizeof*restricted;i++)if(path_prefix(rel,restricted[i]))return plz_nup_library_relative(rel)&&plz_nup_candidate_path(path);
 return true;
}
/* Presentation-only classification for documented emulator core/resource
 * layouts. Ordinary standalone NROs retain their identity and on-disk files;
 * generic directories elsewhere (e.g. /switch/Tools/cores) are not excluded. */
bool plz_homebrew_internal_component(const char*r){
 if(!r)return false;
 const char*name=strrchr(r,'/');name=name?name+1:r;
 if(suffix_fold(name,"_libretro_libnx.nro")||suffix_fold(name,"_libretro.nro"))return true;
 static const char* const roots[]={"retroarch","switch/retroarch","switch/retroarch-s2","retroarch-s2"};
 static const char* const dirs[]={"cores","assets","autoconfig","database","filters","info","overlays","playlists","shaders","thumbnails"};
 for(size_t i=0;i<sizeof roots/sizeof*roots;i++)if(path_prefix(r,roots[i])&&r[strlen(roots[i])]=='/'){
  const char*rest=r+strlen(roots[i])+1;
  for(size_t j=0;j<sizeof dirs/sizeof*dirs;j++)if(path_prefix(rest,dirs[j]))return true;
 }
 return false;
}
bool plz_homebrew_backend_technical(const char*r){if(!r)return true;const char*roots[]={"iz2s/modules","switch/nx2-brerun","switch/nx2-brerun-test","switch/nx2-relink","nx2-brerun","nx2-relink","nx2"};for(size_t i=0;i<sizeof roots/sizeof*roots;i++)if(path_prefix(r,roots[i]))return true;return false;}
bool plz_homebrew_backend_nro(const char*r){return r&&(equal_fold(r,"switch/nx2-relink/nx2-relink.nro")||equal_fold(r,"switch/nx2-brerun/nx2-brerun.nro")||equal_fold(r,"switch/nx2-brerun-test/nx2-brerun.nro")||equal_fold(r,"iz2s/modules/nx2-brerun/nx2-brerun.nro")||equal_fold(r,"iz2s/modules/nx2-brerun-test/nx2-brerun.nro"));}
bool plz_homebrew_directory_allowed(const char*r){
 if(!r||plz_homebrew_backend_technical(r)||plz_inventory_reserved_relative(r))return false;
 /* App-local config/bin/plugins may contain ordinary NROs. Distinguish
    real private save/profile/system roots from generic developer names. */
 const char*root_block[]={"config","cache","logs","backups","bin","lib","plugins","preload","patches","staging","tmp","temp"};
 for(size_t i=0;i<sizeof root_block/sizeof*root_block;i++)if(path_prefix(r,root_block[i]))return false;
 const char*blocked[]={"save","saves","savedata","save_data","profile","profiles","romfs","exefs","system","contents","cache","logs","backups","preload","patches","staging","tmp","temp"};
 const char*p=r;while(*p){const char*slash=strchr(p,'/');size_t n=slash?(size_t)(slash-p):strlen(p);
  if(n>=9&&component(p+n-9,9,".nxbrerun"))return false;
  for(size_t i=0;i<sizeof blocked/sizeof*blocked;i++)if(component(p,n,blocked[i]))return false;
  if(!slash)break;
  p=slash+1;
 }
 return true;
}
PlzHomebrewPathPolicy plz_homebrew_path_policy(const char*canonical){
 size_t len=bounded_len(canonical,PLZ_PATH_CAP);if(!canonical||len>=PLZ_PATH_CAP||len<10||strncmp(canonical,"sdmc:/",6)||!suffix_fold(canonical,".nro"))return PLZ_HB_PATH_INVALID;
 const char*r=canonical+6,*p=r;if(!*p)return PLZ_HB_PATH_INVALID;
 while(*p){const char*slash=strchr(p,'/');size_t n=slash?(size_t)(slash-p):strlen(p);if(!n||p[n-1]==' '||p[n-1]=='.')return PLZ_HB_PATH_INVALID;
  for(size_t i=0;i<n;i++){unsigned char c=(unsigned char)p[i];if(c<32||c==127||c=='\\'||c==':'||c=='*'||c=='?'||c=='"'||c=='<'||c=='>'||c=='|')return PLZ_HB_PATH_INVALID;}
  if(!slash)break;
  p=slash+1;if(!*p)return PLZ_HB_PATH_INVALID;
 }
 if(!plz_homebrew_backend_nro(r)&&!plz_homebrew_directory_allowed(r))return PLZ_HB_PATH_PROTECTED;
 return len>=512?PLZ_HB_PATH_LONG:PLZ_HB_PATH_ACCEPTED;
}
bool plz_homebrew_path_allowed(const char*canonical){PlzHomebrewPathPolicy p=plz_homebrew_path_policy(canonical);return p==PLZ_HB_PATH_ACCEPTED||p==PLZ_HB_PATH_LONG;}
static bool valid_name(const char *s){size_t n=bounded_len(s,PLZ_NAME_CAP);if(!n||n==PLZ_NAME_CAP)return false;for(size_t i=0;i<n;i++)if((unsigned char)s[i]<32||(unsigned char)s[i]==127||s[i]=='/'||s[i]=='\\')return false;return true;}
bool plz_rom_shortcut_identity(const char*p){
 if(bounded_len(p,PLZ_PATH_CAP)!=68||memcmp(p,"rom:",4))return false;
 for(size_t i=4;i<68;i++)if(!((p[i]>='0'&&p[i]<='9')||(p[i]>='a'&&p[i]<='f')))return false;
 return true;
}
static bool valid_path(const char *p,PlzEntryKind k){
 size_t n=bounded_len(p,PLZ_PATH_CAP);
 if(k==PLZ_ROM_SHORTCUT)return plz_rom_shortcut_identity(p);
 if(k==PLZ_INSTALLED_TITLE){
  if(n!=22||memcmp(p,"title:",6))return false;
  bool nonzero=false;
  for(size_t i=6;i<n;i++){char c=p[i];if(!((c>='0'&&c<='9')||(c>='a'&&c<='f')))return false;if(c!='0')nonzero=true;}
  return nonzero;
 }
 if(n<10||n>=PLZ_PATH_CAP||memcmp(p,"sdmc:/",6))return false;
 size_t start=6;
 for(size_t i=6;i<=n;i++){
  unsigned char c=(unsigned char)p[i];
  if(c=='/'||!c){size_t l=i-start;if(!l||(l==1&&p[start]=='.')||(l==2&&p[start]=='.'&&p[start+1]=='.')||p[i-1]==' '||p[i-1]=='.')return false;start=i+1;}
  else if(c<32||c==127||c=='\\'||c==':'||c=='*'||c=='?'||c=='"'||c=='<'||c=='>'||c=='|')return false;
 }
 if(k==PLZ_HOME_BREW)return equal_fold(p+n-4,".nro");
 if(k==PLZ_NUP_INVENTORY)return plz_nup_candidate_path(p);
 if(k==PLZ_ARCHIVE_INVENTORY)return equal_fold(p+n-4,".nsp")||equal_fold(p+n-4,".nsz")||equal_fold(p+n-4,".xci");
 return false;
}
/* Small, explicit publisher title catalog for organization only. Keep the
 * verified package field independent; aliases are whole normalized strings,
 * never substring matches, arbitrary user aliases or numeric title IDs.
 * Source: Nintendo official announcement, 2026-11-05, Switch 2 exclusive
 * https://www.nintendo.com/us/whatsnew/its-time-experience-the-legend-of-zelda-ocarina-of-time-reborn-exclusively-for-nintendo-switch-2/ */
typedef struct {PlzGamePlatform platform;const char*title,*icon_key;const char*const*aliases;size_t alias_count;} NameCatalog;
static const char*const oot_aliases[]={
 "the legend of zelda ocarina of time","legend of zelda ocarina of time","zelda ocarina of time","ocarina of time",
 "the legend of zelda ocarina of time remake","legend of zelda ocarina of time remake","zelda ocarina of time remake","ocarina of time remake",
 "the legend of zelda ocarina of time reborn","legend of zelda ocarina of time reborn","zelda ocarina of time reborn","ocarina of time reborn",
 "the legend of zelda ocarina of time switch 2","legend of zelda ocarina of time switch 2","zelda ocarina of time switch 2","ocarina of time switch 2",
 "the legend of zelda ocarina of time nintendo switch 2","legend of zelda ocarina of time nintendo switch 2","zelda ocarina of time nintendo switch 2","ocarina of time nintendo switch 2"
};
static const NameCatalog name_catalog[]={ {PLZ_PLATFORM_SWITCH2,"The Legend of Zelda: Ocarina of Time","catalog-ocarina-of-time-switch2",oot_aliases,sizeof oot_aliases/sizeof oot_aliases[0]} };
static bool span_suffix(const char*s,size_t n,const char*end){size_t m=strlen(end);return n>=m&&component(s+n-m,m,end);}
static bool hex_digit(char c){return(c>='0'&&c<='9')||(c>='a'&&c<='f')||(c>='A'&&c<='F');}
/* Remove only exact recognized terminal container suffixes and bracketed
 * filename metadata [16 hexadecimal characters] / [v digits]. No arbitrary
 * words such as Update, DLC, Demo, fan ports, editions, or extra titles. */
static size_t strip_catalog_suffix(const char*s,size_t n){
 static const char*const endings[]={".nup.part00",".nup.part01",".nup.part0",".nup.part1",".nup.000",".nup.001",".nup.00",".nup.01",".nup.aa",".part00.nup",".part01.nup",".part0.nup",".part1.nup",".000.nup",".001.nup",".00.nup",".01.nup",".nu0",".nup"};
 for(size_t i=0;i<sizeof endings/sizeof endings[0];i++)if(span_suffix(s,n,endings[i])){n-=strlen(endings[i]);break;}
 while(n&&s[n-1]==' ')n--;
 for(unsigned tags=0;tags<2&&n&&s[n-1]==']';tags++){
  size_t open=n-1;while(open&&s[open]!='[')open--;if(s[open]!='[')break;
  size_t body=n-open-2;bool ok=body==16;
  if(ok){for(size_t i=0;i<body;i++)if(!hex_digit(s[open+1+i])){ok=false;break;}}
  if(!ok&&body>=2&&body<=11&&(s[open+1]=='v'||s[open+1]=='V')){ok=true;for(size_t i=1;i<body;i++)if(s[open+1+i]<'0'||s[open+1+i]>'9'){ok=false;break;}}
  if(!ok)break;
  n=open;while(n&&s[n-1]==' ')n--;
 }
 return n;
}
static bool normalize_catalog(const char*s,size_t n,char out[PLZ_NAME_CAP*2]){
 n=strip_catalog_suffix(s,n);size_t pos=0;bool gap=false;
 for(size_t i=0;i<n;i++){
  unsigned char c=(unsigned char)s[i];if(c>='A'&&c<='Z')c=(unsigned char)(c-'A'+'a');
  if((c>='a'&&c<='z')||(c>='0'&&c<='9')){if(gap&&pos){if(pos+1>=PLZ_NAME_CAP*2)return false;out[pos++]=' ';}gap=false;if(pos+1>=PLZ_NAME_CAP*2)return false;out[pos++]=(char)c;}
  else if(c==' '||c=='-'||c=='_'||c==':'||c=='.')gap=true;
  else if(c==0xc2&&i+1<n&&(unsigned char)s[i+1]==0xae)i++;
  else if(c==0xe2&&i+2<n&&(unsigned char)s[i+1]==0x84&&(unsigned char)s[i+2]==0xa2)i+=2;
  else if(c==0xe2&&i+2<n&&(unsigned char)s[i+1]==0x80&&((unsigned char)s[i+2]==0x93||(unsigned char)s[i+2]==0x94)){gap=true;i+=2;}
  else return false;
 }
 out[pos]=0;return pos!=0;
}
static uint16_t name_match_span(const char*s,size_t n){char normalized[PLZ_NAME_CAP*2];if(!normalize_catalog(s,n,normalized))return 0;
 for(size_t i=0;i<sizeof name_catalog/sizeof name_catalog[0];i++)for(size_t j=0;j<name_catalog[i].alias_count;j++)if(!strcmp(normalized,name_catalog[i].aliases[j]))return(uint16_t)(i+1);
 return 0;
}
static uint16_t discover_name_catalog(const PlzEntry*e){
 if(!e)return 0;
 if(e->kind==PLZ_INSTALLED_TITLE)return name_match_span(e->name,strlen(e->name));
 if(e->kind!=PLZ_NUP_INVENTORY||!plz_inventory_path_allowed(e->path)||!plz_nup_candidate_path(e->path))return 0;
 uint16_t match=name_match_span(e->name,strlen(e->name));if(match)return match;
 const char*slash=strrchr(e->path,'/');const char*name=slash?slash+1:e->path;size_t n=strlen(name);
 match=name_match_span(name,n);if(match)return match;
 /* Numeric split root is a known format of the existing scanner. Only its
    immediate parent is eligible, never arbitrary ancestor directories. */
 if(slash&&first_number(name,n)){const char*start=slash;while(start>e->path&&start[-1]!='/')start--;return name_match_span(start,(size_t)(slash-start));}
 return 0;
}
static const NameCatalog*entry_name_catalog(const PlzEntry*e){
 if(!e||e->kind!=PLZ_NUP_INVENTORY||e->content_only||e->platform!=PLZ_PLATFORM_UNKNOWN||!e->name_catalog||e->name_catalog>sizeof name_catalog/sizeof name_catalog[0])return NULL;
 return &name_catalog[e->name_catalog-1];
}
PlzGamePlatform plz_entry_suggested_platform(const PlzEntry*e){const NameCatalog*c=entry_name_catalog(e);return c?c->platform:PLZ_PLATFORM_UNKNOWN;}
PlzGamePlatform plz_entry_organization_platform(const PlzEntry*e){return !e?PLZ_PLATFORM_UNKNOWN:e->platform!=PLZ_PLATFORM_UNKNOWN?e->platform:plz_entry_suggested_platform(e);}
const char*plz_entry_name_match(const PlzEntry*e){const NameCatalog*c=entry_name_catalog(e);return c?c->title:NULL;}
const char*plz_entry_catalog_icon_key(const PlzEntry*e){
 if(!e||e->content_only)return NULL;
 const NameCatalog*c=entry_name_catalog(e);if(c)return c->icon_key;
 /* Verified platform must agree with the exact catalog title. No arbitrary
    user alias, unverified system record, or other platform gets this key. */
 uint16_t id=0;
 if(e->kind==PLZ_NUP_INVENTORY||e->kind==PLZ_INSTALLED_TITLE)id=e->name_catalog;
 if(!id||id>sizeof name_catalog/sizeof name_catalog[0])return NULL;
 c=&name_catalog[id-1];return e->platform==c->platform?c->icon_key:NULL;
}
/* Entries have append-only identities; display ordering and folder moves
 * never move their slots. A bounded optional in-memory index avoids repeated
 * O(n) ASCII-folded path comparisons while consuming scan records or loading
 * a cached library. Exact equal_fold still resolves every hash collision. */
_Static_assert(PLZ_LIBRARY_MAX<UINT16_MAX,"identity row index must fit");
static size_t identity_hash(const char*p,size_t slots){
 uint64_t h=UINT64_C(14695981039346656037);for(;*p;p++)h=(h^fold((unsigned char)*p))*UINT64_C(1099511628211);
 return (size_t)h&(slots-1);
}
static void index_insert(PlzLibrary*l,size_t row){
 if(!l->identity_index)return;
 size_t pos=identity_hash(l->entries[row].path,l->identity_slots),mask=l->identity_slots-1;
 for(size_t probe=0;probe<l->identity_slots;probe++,pos=(pos+1)&mask){
  if(!l->identity_index[pos]){l->identity_index[pos]=(uint16_t)(row+1);return;}
 }
 /* Cannot be full at <=50% capacity, but a failed index must never hide
  * an entry. Preserve exact legacy lookup instead. */
 free(l->identity_index);l->identity_index=NULL;l->identity_slots=0;
}
PlzLibrary *plz_library_new(size_t cap){if(!cap||cap>PLZ_LIBRARY_MAX)return NULL;PlzLibrary*l=calloc(1,sizeof*l);if(!l)return NULL;l->entries=calloc(cap,sizeof*l->entries);if(!l->entries){free(l);return NULL;}
 size_t slots=2;while(slots<cap*2)slots*=2;l->identity_index=calloc(slots,sizeof*l->identity_index);l->identity_slots=l->identity_index?slots:0;
 l->capacity=cap;l->next_folder=1;l->sort=PLZ_SORT_NAME_ASC;return l;}
void plz_library_free(PlzLibrary*l){if(l){free(l->identity_index);free(l->entries);free(l);}}
size_t plz_entry_count(const PlzLibrary*l){return l?l->count:0;}
size_t plz_folder_count(const PlzLibrary*l){return l?l->folder_count:0;}
const PlzEntry *plz_entry_at(const PlzLibrary*l,size_t i){return l&&i<l->count?&l->entries[i]:NULL;}
const PlzFolder *plz_folder_at(const PlzLibrary*l,size_t i){return l&&i<l->folder_count?&l->folders[i]:NULL;}
static ptrdiff_t find_index(const PlzLibrary*l,const char*p){
 if(!l||!p||bounded_len(p,PLZ_PATH_CAP)>=PLZ_PATH_CAP)return -1;
 if(l->identity_index){size_t pos=identity_hash(p,l->identity_slots),mask=l->identity_slots-1;
  for(size_t probe=0;probe<l->identity_slots;probe++,pos=(pos+1)&mask){
   uint16_t encoded=l->identity_index[pos];if(!encoded)return -1;size_t i=(size_t)encoded-1;
   if(i>=l->count)break; /* Unexpected invalid slot: use legacy fallback. */
   if(equal_fold(l->entries[i].path,p))return (ptrdiff_t)i;
  }
 }
 for(size_t i=0;i<l->count;i++)if(equal_fold(l->entries[i].path,p))return (ptrdiff_t)i;
 return -1;
}
size_t plz_entry_index(const PlzLibrary*l,const char*p){ptrdiff_t i=find_index(l,p);return i<0?SIZE_MAX:(size_t)i;}
const PlzEntry *plz_entry_find(const PlzLibrary*l,const char*p){ptrdiff_t i=find_index(l,p);return i<0?NULL:&l->entries[i];}
PlzResult plz_entry_discover(PlzLibrary*l,const char*p,const char*n,PlzEntryKind k){if(!l||!valid_path(p,k)||!valid_name(n))return PLZ_INVALID;ptrdiff_t i=find_index(l,p);
 if(i>=0){/* Refresh metadata only. Never lose user organization. */if(l->entries[i].kind!=k)return PLZ_INVALID;strcpy(l->entries[i].name,n);l->entries[i].platform=PLZ_PLATFORM_UNKNOWN;l->entries[i].publisher[0]=0;l->entries[i].version[0]=0;l->entries[i].icon_available=false;l->entries[i].content_only=false;l->entries[i].play_age_known=false;l->entries[i].play_age_minutes=0;l->entries[i].name_catalog=discover_name_catalog(&l->entries[i]);return PLZ_OK;}
 if(l->count==l->capacity)return PLZ_LIMIT;
 PlzEntry*e=&l->entries[l->count++];strcpy(e->path,p);strcpy(e->name,n);e->kind=k;e->manual_order=(uint32_t)l->count;e->name_catalog=discover_name_catalog(e);index_insert(l,l->count-1);return PLZ_OK;
}
PlzResult plz_entry_game_platform(PlzLibrary*l,const char*identity,PlzGamePlatform platform){
 if((unsigned)platform>PLZ_PLATFORM_SWITCH2)return PLZ_INVALID;
 ptrdiff_t i=find_index(l,identity);if(i<0)return PLZ_NOT_FOUND;
 PlzEntry*e=&l->entries[i];if(e->kind==PLZ_HOME_BREW||e->kind==PLZ_ROM_SHORTCUT)return PLZ_INVALID;
 e->platform=platform;if(platform==PLZ_PLATFORM_UNKNOWN){e->play_age_known=false;e->play_age_minutes=0;}return PLZ_OK;
}
PlzResult plz_entry_content_only(PlzLibrary*l,const char*p,bool value){ptrdiff_t i=find_index(l,p);if(i<0)return PLZ_NOT_FOUND;if(l->entries[i].kind!=PLZ_NUP_INVENTORY)return PLZ_INVALID;l->entries[i].content_only=value;return PLZ_OK;}
PlzResult plz_entry_metadata(PlzLibrary*l,const char*p,const char*publisher,const char*version,bool icon_available){
 ptrdiff_t i=find_index(l,p);if(i<0)return PLZ_NOT_FOUND;
 PlzEntry*e=&l->entries[i];
 if(bounded_len(publisher,sizeof e->publisher)>=sizeof e->publisher||bounded_len(version,sizeof e->version)>=sizeof e->version)return PLZ_INVALID;
 strcpy(e->publisher,publisher);strcpy(e->version,version);e->icon_available=icon_available;return PLZ_OK;
}
PlzResult plz_entry_discover_installed(PlzLibrary*l,uint64_t title_id,const char*name,PlzGamePlatform platform){
 if(!title_id||(unsigned)platform>PLZ_PLATFORM_SWITCH2)return PLZ_INVALID;
 char identity[23];int n=snprintf(identity,sizeof identity,"title:%016" PRIx64,title_id);
 if(n!=22)return PLZ_INVALID;
 PlzResult r=plz_entry_discover(l,identity,name,PLZ_INSTALLED_TITLE);
 return r==PLZ_OK?plz_entry_game_platform(l,identity,platform):r;
}
static ptrdiff_t folder_index(const PlzLibrary*l,uint32_t id){if(!l||!id)return -1;for(size_t i=0;i<l->folder_count;i++)if(l->folders[i].id==id)return(ptrdiff_t)i;return -1;}
static bool folder_name_exists(const PlzLibrary*l,const char*n,uint32_t ignore){for(size_t i=0;i<l->folder_count;i++)if(l->folders[i].id!=ignore&&equal_fold(l->folders[i].name,n))return true;return false;}
PlzResult plz_folder_create(PlzLibrary*l,const char*n,uint32_t color,uint32_t*id){if(!l||!id||!valid_name(n))return PLZ_INVALID;if(folder_name_exists(l,n,0))return PLZ_EXISTS;if(l->folder_count==PLZ_FOLDER_MAX||(l->next_folder==0||l->next_folder>=PLZ_FOLDER_AUTO_EMULATORS))return PLZ_LIMIT;PlzFolder*f=&l->folders[l->folder_count++];memset(f,0,sizeof *f);f->id=l->next_folder++;strcpy(f->name,n);f->color=color;f->icon=0;f->manual_order=(uint32_t)l->folder_count;*id=f->id;return PLZ_OK;}
PlzResult plz_folder_rename(PlzLibrary*l,uint32_t id,const char*n){if(!l||!valid_name(n)||!id)return PLZ_INVALID;ptrdiff_t i=folder_index(l,id);if(i<0)return PLZ_NOT_FOUND;if(folder_name_exists(l,n,id))return PLZ_EXISTS;strcpy(l->folders[i].name,n);return PLZ_OK;}
unsigned plz_library_folder_style(const PlzLibrary*l){return l?l->folder_style:0;}
PlzResult plz_library_set_folder_style(PlzLibrary*l,unsigned style){if(!l||style>1)return PLZ_INVALID;l->folder_style=style;return PLZ_OK;}
PlzResult plz_folder_icon(PlzLibrary*l,uint32_t id,unsigned icon){if(!l||!id||icon>=PLZ_FOLDER_ICON_COUNT)return PLZ_INVALID;ptrdiff_t i=folder_index(l,id);if(i<0)return PLZ_NOT_FOUND;l->folders[i].icon=icon;return PLZ_OK;}
PlzResult plz_folder_color(PlzLibrary*l,uint32_t id,uint32_t color){if(!l||!id||color>0xffffff)return PLZ_INVALID;ptrdiff_t i=folder_index(l,id);if(i<0)return PLZ_NOT_FOUND;l->folders[i].color=color;return PLZ_OK;}
PlzSortMode plz_library_sort_mode(const PlzLibrary*l){return l?l->sort:PLZ_SORT_NAME_ASC;}
PlzResult plz_library_set_sort(PlzLibrary*l,PlzSortMode m){if(!l||(unsigned)m>=PLZ_SORT_COUNT)return PLZ_INVALID;l->sort=m;return PLZ_OK;}
PlzResult plz_folder_hidden(PlzLibrary*l,uint32_t id,bool hidden){
 ptrdiff_t i=folder_index(l,id);if(i<0)return PLZ_NOT_FOUND;l->folders[i].hidden=hidden;return PLZ_OK;
}
PlzResult plz_folder_move_order(PlzLibrary*l,uint32_t id,int direction,bool include_hidden){
 ptrdiff_t from=folder_index(l,id);if(from<0)return PLZ_NOT_FOUND;if(!direction)return PLZ_INVALID;
 PlzFolder*f=&l->folders[from];if(f->hidden&&!include_hidden)return PLZ_INVALID;
 ptrdiff_t best=-1;uint32_t rank=f->manual_order;
 for(size_t i=0;i<l->folder_count;i++){
  const PlzFolder*c=&l->folders[i];if(c->id==id||(!include_hidden&&c->hidden))continue;
  if((direction<0&&c->manual_order<rank&&(best<0||c->manual_order>l->folders[best].manual_order))||
     (direction>0&&c->manual_order>rank&&(best<0||c->manual_order<l->folders[best].manual_order)))best=(ptrdiff_t)i;
 }
 if(best<0)return PLZ_INVALID;
 f->manual_order=l->folders[best].manual_order;l->folders[best].manual_order=rank;return PLZ_OK;
}
static bool folder_visible_entry(const PlzEntry*e){
 return e&&(e->kind!=PLZ_ROM_SHORTCUT||e->on_home)&&(e->kind!=PLZ_HOME_BREW||(plz_homebrew_path_allowed(e->path)&&!plz_homebrew_internal_component(e->path+6)))&&((e->kind!=PLZ_NUP_INVENTORY&&e->kind!=PLZ_ARCHIVE_INVENTORY)||plz_inventory_path_allowed(e->path));
}
static bool eligible_home_game(const PlzEntry*e){return folder_visible_entry(e)&&!e->content_only&&e->kind!=PLZ_HOME_BREW&&e->kind!=PLZ_ROM_SHORTCUT;}
bool plz_folder_summary(const PlzLibrary*l,uint32_t id,PlzFolderSummary*out){
 if(!l||!out||!id)return false;
 bool user=folder_index(l,id)>=0;PlzGamePlatform platform=PLZ_PLATFORM_UNKNOWN;
 if(!user){if(id==PLZ_FOLDER_AUTO_SWITCH1)platform=PLZ_PLATFORM_SWITCH1;else if(id==PLZ_FOLDER_AUTO_SWITCH2)platform=PLZ_PLATFORM_SWITCH2;else if(id!=PLZ_FOLDER_AUTO_UNKNOWN)return false;}
 memset(out,0,sizeof *out);
 for(size_t i=0;i<l->count;i++){
  /* Membership is a cheap metadata check. Only potential members need the
     unchanged protected/internal path admission check for this summary. */
  const PlzEntry*e=&l->entries[i];if((user?e->folder!=id:e->kind==PLZ_HOME_BREW||e->kind==PLZ_ROM_SHORTCUT||e->platform!=platform)||!folder_visible_entry(e))continue;
  if(e->hidden){out->hidden_count++;continue;}out->visible_count++;
  /* Stable preview order: favourite first, then explicit manual rank. */
  size_t insert=out->preview_count;for(size_t j=0;j<out->preview_count;j++){const PlzEntry*x=&l->entries[out->preview[j]];if((e->favourite&&!x->favourite)||(e->favourite==x->favourite&&e->manual_order<x->manual_order)){insert=j;break;}}
  if(insert<PLZ_FOLDER_PREVIEW_MAX){size_t n=out->preview_count;if(n<PLZ_FOLDER_PREVIEW_MAX)out->preview_count++;else n--;for(size_t j=n;j>insert;j--)out->preview[j]=out->preview[j-1];out->preview[insert]=i;}
 }
 return true;
}
PlzResult plz_folder_swap_order(PlzLibrary*l,uint32_t a,uint32_t b){ptrdiff_t i=folder_index(l,a),j=folder_index(l,b);if(i<0||j<0)return PLZ_NOT_FOUND;uint32_t t=l->folders[i].manual_order;l->folders[i].manual_order=l->folders[j].manual_order;l->folders[j].manual_order=t;return PLZ_OK;}
PlzResult plz_entry_swap_order(PlzLibrary*l,const char*a,const char*b){ptrdiff_t i=find_index(l,a),j=find_index(l,b);if(i<0||j<0)return PLZ_NOT_FOUND;uint32_t t=l->entries[i].manual_order;l->entries[i].manual_order=l->entries[j].manual_order;l->entries[j].manual_order=t;return PLZ_OK;}
PlzResult plz_entry_play_age(PlzLibrary*l,const char*identity,bool known,uint32_t minutes){ptrdiff_t i=find_index(l,identity);if(i<0)return PLZ_NOT_FOUND;PlzEntry*e=&l->entries[i];if(e->kind!=PLZ_INSTALLED_TITLE)return PLZ_INVALID;e->play_age_known=known;e->play_age_minutes=known?minutes:0;return PLZ_OK;}
PlzResult plz_entry_record_launch(PlzLibrary*l,const char*p){ptrdiff_t i=find_index(l,p);if(i<0)return PLZ_NOT_FOUND;if(l->entries[i].kind!=PLZ_HOME_BREW&&l->entries[i].kind!=PLZ_INSTALLED_TITLE)return PLZ_INVALID;if(l->last_launch==UINT32_MAX)return PLZ_LIMIT;l->entries[i].last_used=++l->last_launch;return PLZ_OK;}
PlzResult plz_folder_delete(PlzLibrary*l,uint32_t id){if(!l||!id)return PLZ_INVALID;ptrdiff_t n=folder_index(l,id);if(n<0)return PLZ_NOT_FOUND;for(size_t i=0;i<l->count;i++)if(l->entries[i].folder==id){l->entries[i].folder=0;if(eligible_home_game(&l->entries[i]))l->entries[i].on_home=true;}uint32_t rank=l->folders[n].manual_order;for(size_t i=0;i<l->folder_count;i++)if(l->folders[i].manual_order>rank)l->folders[i].manual_order--;memmove(&l->folders[n],&l->folders[n+1],(l->folder_count-(size_t)n-1)*sizeof(PlzFolder));l->folder_count--;return PLZ_OK;}
PlzResult plz_entries_move_to_folder(PlzLibrary*l,const char*const*ids,size_t count,uint32_t folder){
 if(!l||!ids||!count||count>l->count||count>PLZ_LIBRARY_MAX)return PLZ_INVALID;
 if(folder&&folder_index(l,folder)<0)return PLZ_NOT_FOUND;
 bool selected[PLZ_LIBRARY_MAX]={0};
 for(size_t i=0;i<count;i++){
  ptrdiff_t j=find_index(l,ids[i]);if(j<0)return PLZ_NOT_FOUND;
  if(selected[j]||!folder_visible_entry(&l->entries[j])||l->entries[j].content_only)return PLZ_INVALID;
  selected[j]=true;
 }
 for(size_t i=0;i<l->count;i++)if(selected[i]){
  PlzEntry*e=&l->entries[i];e->folder=folder;
  if(e->kind!=PLZ_HOME_BREW&&e->kind!=PLZ_ROM_SHORTCUT)e->on_home=folder==0;
 }
 return PLZ_OK;
}
PlzResult plz_entry_folder(PlzLibrary*l,const char*p,uint32_t id){ptrdiff_t i=find_index(l,p);if(i<0)return PLZ_NOT_FOUND;if(id&&folder_index(l,id)<0)return PLZ_NOT_FOUND;l->entries[i].folder=id;if(id&&l->entries[i].kind!=PLZ_ROM_SHORTCUT)l->entries[i].on_home=false;return PLZ_OK;}
PlzResult plz_entry_favourite(PlzLibrary*l,const char*p,bool v){ptrdiff_t i=find_index(l,p);if(i<0)return PLZ_NOT_FOUND;l->entries[i].favourite=v;return PLZ_OK;}
const char *plz_entry_display_name(const PlzEntry*e){if(!e)return "";if(*e->alias)return e->alias;const char*catalog=plz_entry_name_match(e);return catalog?catalog:e->name;}
PlzResult plz_entry_alias(PlzLibrary*l,const char*p,const char*a){ptrdiff_t i=find_index(l,p);if(i<0)return PLZ_NOT_FOUND;if(!a||(*a&&!valid_name(a)))return PLZ_INVALID;memmove(l->entries[i].alias,a,strlen(a)+1);return PLZ_OK;}
PlzResult plz_entry_on_home(PlzLibrary*l,const char*p,bool value){
 ptrdiff_t i=find_index(l,p);if(i<0)return PLZ_NOT_FOUND;PlzEntry*e=&l->entries[i];
 if(e->kind==PLZ_HOME_BREW)return PLZ_INVALID;
 if(value&&(e->content_only||((e->kind==PLZ_NUP_INVENTORY||e->kind==PLZ_ARCHIVE_INVENTORY)&&!plz_inventory_path_allowed(e->path))))return PLZ_INVALID;
 e->on_home=value;return PLZ_OK;
}
PlzResult plz_entry_hidden(PlzLibrary*l,const char*p,bool v){ptrdiff_t i=find_index(l,p);if(i<0)return PLZ_NOT_FOUND;l->entries[i].hidden=v;return PLZ_OK;}

/* V1 configuration codec: explicit little-endian lengths, bounded counts,
 * CRC32 over header and payload, no ABI struct serialization. */
#define CONFIG_PATH_CAP 2048
#define CONFIG_FILE "plz-library.v1"
#define CONFIG_BACKUP CONFIG_FILE ".bak"
#define CONFIG_TEMP CONFIG_FILE ".tmp"
#define CONFIG_BACKUP_TEMP CONFIG_FILE ".bak.tmp"
#define CONFIG_QUARANTINE CONFIG_FILE ".corrupt"
typedef struct {FILE *f;uint32_t crc;bool ok;} Codec;
static uint32_t crc_byte(uint32_t c,unsigned char b){
 c^=b;for(unsigned bit=0;bit<8;bit++)c=(c>>1)^((0u-(c&1u))&0xedb88320u);return c;
}
static void write_bytes(Codec*c,const void*src,size_t n){
 const unsigned char*p=src;if(!c->ok)return;
 if(fwrite(p,1,n,c->f)!=n){c->ok=false;return;}
 for(size_t i=0;i<n;i++)c->crc=crc_byte(c->crc,p[i]);
}
static void read_bytes(Codec*c,void*dst,size_t n){
 unsigned char*p=dst;if(!c->ok)return;
 if(fread(p,1,n,c->f)!=n){c->ok=false;return;}
 for(size_t i=0;i<n;i++)c->crc=crc_byte(c->crc,p[i]);
}
static void put32(Codec*c,uint32_t v){
 unsigned char b[4];for(unsigned i=0;i<4;i++)b[i]=(unsigned char)(v>>(i*8));write_bytes(c,b,4);
}
static uint32_t get32(Codec*c){
 unsigned char b[4]={0};read_bytes(c,b,4);return (uint32_t)b[0]|((uint32_t)b[1]<<8)|((uint32_t)b[2]<<16)|((uint32_t)b[3]<<24);
}
static void putstr(Codec*c,const char*s){size_t n=strlen(s);put32(c,(uint32_t)n);write_bytes(c,s,n);}
static bool getstr_optional(Codec*c,char*s,size_t cap,bool optional){
 uint32_t n=get32(c);if(!c->ok||(!n&&!optional)||n>=cap){c->ok=false;return false;}
 read_bytes(c,s,n);if(!c->ok||memchr(s,0,n)){c->ok=false;return false;}s[n]=0;return true;
}
static bool getstr(Codec*c,char*s,size_t cap){return getstr_optional(c,s,cap,false);}
static bool config_path(char*out,const char*dir,const char*name){
 size_t n=bounded_len(dir,CONFIG_PATH_CAP);if(!n||n>=CONFIG_PATH_CAP)return false;
 int ret=snprintf(out,CONFIG_PATH_CAP,"%s%s%s",dir,dir[n-1]=='/'?"":"/",name);
 return ret>0&&(unsigned)ret<CONFIG_PATH_CAP;
}
static bool config_directory(const char*dir){
#ifdef __SWITCH__
 if(!dir||strcmp(dir,"sdmc:/switch/Plaza-NX2/config"))return false;
#endif
 struct stat st;return dir&&bounded_len(dir,CONFIG_PATH_CAP)<CONFIG_PATH_CAP&&!plz_config_stat(dir,&st)&&S_ISDIR(st.st_mode);
}
/* Distinguish ENOENT from other errors; refuse nonregular targets. */
static PlzConfigResult regular_or_missing(const char*path){
 struct stat st;if(plz_config_stat(path,&st))return errno==ENOENT?PLZ_CONFIG_MISSING:PLZ_CONFIG_IO;
 return S_ISREG(st.st_mode)?PLZ_CONFIG_OK:PLZ_CONFIG_INVALID;
}
static PlzConfigResult encode_file(const PlzLibrary*l,const char*path){
 if(regular_or_missing(path)!=PLZ_CONFIG_MISSING)return PLZ_CONFIG_IO;
 /* Exclusive creation avoids replacing an existing temp file. */
 FILE*f=fopen(path,"wbx");if(!f)return PLZ_CONFIG_IO;
 Codec c={f,UINT32_MAX,true};
 unsigned version=1;for(size_t i=0;i<l->count;i++){if(l->entries[i].alias[0]&&version<3)version=3;if(l->entries[i].kind>=PLZ_ARCHIVE_INVENTORY&&version<2)version=2;if(l->entries[i].manual_order!=i+1||l->entries[i].last_used)version=4;}
 for(size_t i=0;i<l->folder_count;i++)if(l->folders[i].manual_order!=i+1)version=4;
 if(l->sort!=PLZ_SORT_NAME_ASC)version=4;
 if(l->folder_style)version=5;
 for(size_t i=0;i<l->folder_count;i++)if(l->folders[i].icon)version=5;
 for(size_t i=0;i<l->count;i++)if(l->entries[i].on_home)version=6;
 for(size_t i=0;i<l->folder_count;i++)if(l->folders[i].hidden)version=7;
 for(size_t i=0;i<l->count;i++)if(l->entries[i].kind==PLZ_ROM_SHORTCUT)version=8;
 write_bytes(&c,version==8?"PLZLIB08":version==7?"PLZLIB07":version==6?"PLZLIB06":version==5?"PLZLIB05":version==4?"PLZLIB04":version==3?"PLZLIB03":version==2?"PLZLIB02":"PLZLIB01",8);put32(&c,version);put32(&c,(uint32_t)l->folder_count);put32(&c,(uint32_t)l->count);put32(&c,l->next_folder);if(version>=4)put32(&c,(uint32_t)l->sort);if(version>=5)put32(&c,l->folder_style);
 for(size_t i=0;i<l->folder_count;i++){
  const PlzFolder*x=&l->folders[i];put32(&c,x->id);put32(&c,x->color);putstr(&c,x->name);if(version>=4)put32(&c,x->manual_order);if(version>=5)put32(&c,x->icon);if(version>=7)put32(&c,x->hidden?1u:0u);
 }
 for(size_t i=0;i<l->count;i++){
  const PlzEntry*x=&l->entries[i];put32(&c,(uint32_t)x->kind);put32(&c,x->folder);
  put32(&c,(x->favourite?1u:0u)|(x->hidden?2u:0u)|(x->on_home?4u:0u));putstr(&c,x->path);putstr(&c,x->name);if(version>=3)putstr(&c,x->alias);if(version>=4){put32(&c,x->manual_order);put32(&c,x->last_used);}
 }
 uint32_t crc=c.crc^UINT32_MAX;
 put32(&c,crc);
 bool ok=c.ok&&fflush(f)==0;
 if(ok&&fsync(fileno(f)))ok=false;
 if(fclose(f))ok=false;
 if(!ok){remove(path);return PLZ_CONFIG_IO;}return PLZ_CONFIG_OK;
}
static PlzConfigResult decode_file(const char*path,size_t capacity,PlzLibrary**out){
 *out=NULL;PlzConfigResult r=regular_or_missing(path);if(r!=PLZ_CONFIG_OK)return r;
 FILE*f=fopen(path,"rb");if(!f)return PLZ_CONFIG_IO;
 Codec c={f,UINT32_MAX,true};char magic[8]={0};read_bytes(&c,magic,8);
 uint32_t version=get32(&c),nf=get32(&c),ne=get32(&c),next=get32(&c);
 r=PLZ_CONFIG_INVALID;PlzLibrary*l=NULL;
 if(!c.ok||!((!memcmp(magic,"PLZLIB01",8)&&version==1)||(!memcmp(magic,"PLZLIB02",8)&&version==2)||(!memcmp(magic,"PLZLIB03",8)&&version==3)||(!memcmp(magic,"PLZLIB04",8)&&version==4)||(!memcmp(magic,"PLZLIB05",8)&&version==5)||(!memcmp(magic,"PLZLIB06",8)&&version==6)||(!memcmp(magic,"PLZLIB07",8)&&version==7)||(!memcmp(magic,"PLZLIB08",8)&&version==8))||nf>PLZ_FOLDER_MAX||ne>PLZ_LIBRARY_MAX)goto done;
 if(ne>capacity){r=PLZ_CONFIG_CAPACITY;goto done;}
 l=plz_library_new(capacity);if(!l){r=PLZ_CONFIG_NO_MEMORY;goto done;}
 l->next_folder=next;
 if(version>=4){uint32_t mode=get32(&c);if(mode>=PLZ_SORT_COUNT)goto done;l->sort=(PlzSortMode)mode;}
 if(version>=5){l->folder_style=get32(&c);if(l->folder_style>1)goto done;}
 bool folder_rank[PLZ_FOLDER_MAX+1]={0},entry_rank[PLZ_LIBRARY_MAX+1]={0};
 for(uint32_t i=0;i<nf;i++){
  PlzFolder x={0};x.id=get32(&c);x.color=get32(&c);
  if(!getstr(&c,x.name,sizeof x.name)||!x.id||!valid_name(x.name)||
     folder_index(l,x.id)>=0||folder_name_exists(l,x.name,0)||
     (next!=0&&x.id>=next))goto done;
  x.manual_order=version>=4?get32(&c):i+1;if(!x.manual_order||x.manual_order>nf||folder_rank[x.manual_order])goto done;folder_rank[x.manual_order]=true;if(version>=5){x.icon=get32(&c);if(x.icon>=PLZ_FOLDER_ICON_COUNT)goto done;}if(version>=7){uint32_t hidden=get32(&c);if(hidden>1)goto done;x.hidden=hidden!=0;}
  l->folders[l->folder_count++]=x;
 }
 for(uint32_t i=0;i<ne;i++){
  PlzEntry x={0};uint32_t kind=get32(&c);x.folder=get32(&c);uint32_t flags=get32(&c);
  if(kind!=PLZ_HOME_BREW&&kind!=PLZ_NUP_INVENTORY&&(version<2||(kind!=PLZ_ARCHIVE_INVENTORY&&kind!=PLZ_INSTALLED_TITLE&&(version<8||kind!=PLZ_ROM_SHORTCUT))))goto done;
  x.kind=(PlzEntryKind)kind;
  if((flags&~(version>=6?7u:3u))||((flags&4u)&&kind==PLZ_HOME_BREW)||(x.folder&&folder_index(l,x.folder)<0)||
     !getstr(&c,x.path,sizeof x.path)||!getstr(&c,x.name,sizeof x.name)||
     !valid_path(x.path,x.kind)||!valid_name(x.name)||find_index(l,x.path)>=0)goto done;
  if(version>=3&&(!getstr_optional(&c,x.alias,sizeof x.alias,true)||(*x.alias&&!valid_name(x.alias))))goto done;
  x.manual_order=version>=4?get32(&c):i+1;x.last_used=version>=4?get32(&c):0;if(!x.manual_order||x.manual_order>ne||entry_rank[x.manual_order])goto done;entry_rank[x.manual_order]=true;
  if(x.last_used){if(x.kind!=PLZ_HOME_BREW&&x.kind!=PLZ_INSTALLED_TITLE)goto done;for(size_t j=0;j<l->count;j++)if(l->entries[j].last_used==x.last_used)goto done;if(x.last_used>l->last_launch)l->last_launch=x.last_used;}
  x.favourite=(flags&1u)!=0;x.hidden=(flags&2u)!=0;x.on_home=(flags&4u)!=0;l->entries[l->count++]=x;index_insert(l,l->count-1);
 }
 {uint32_t crc=c.crc^UINT32_MAX;uint32_t stored=get32(&c);
  if(!c.ok||stored!=crc||fgetc(f)!=EOF||ferror(f))goto done;}
 r=PLZ_CONFIG_OK;
 done:
 if(ferror(f)&&r!=PLZ_CONFIG_OK)r=PLZ_CONFIG_IO;
 if(fclose(f)&&r==PLZ_CONFIG_OK)r=PLZ_CONFIG_IO;
 if(r==PLZ_CONFIG_OK)*out=l;else plz_library_free(l);
 return r;
}
static void adopt_library(PlzLibrary*dest,PlzLibrary*parsed){
 PlzEntry*old=dest->entries;uint16_t*old_index=dest->identity_index;*dest=*parsed;parsed->entries=old;parsed->identity_index=old_index;plz_library_free(parsed);
}
PlzConfigResult plz_library_load(PlzLibrary*l,const char*dir){
 char path[CONFIG_PATH_CAP],backup[CONFIG_PATH_CAP],tmp[CONFIG_PATH_CAP];
 if(!l||!config_directory(dir)||!config_path(path,dir,CONFIG_FILE)||!config_path(backup,dir,CONFIG_BACKUP)||!config_path(tmp,dir,CONFIG_TEMP))return PLZ_CONFIG_IO;
 PlzLibrary*parsed=NULL;PlzConfigResult r=decode_file(path,l->capacity,&parsed);
 if(r==PLZ_CONFIG_OK){adopt_library(l,parsed);return r;}
 /* Backup only recovers a missing or invalid primary; don't silently
  * downgrade a valid but too-large or temporarily inaccessible file. */
 if(r!=PLZ_CONFIG_INVALID&&r!=PLZ_CONFIG_MISSING)return r;
 PlzConfigResult rb=decode_file(backup,l->capacity,&parsed);
 if(rb==PLZ_CONFIG_OK){adopt_library(l,parsed);return PLZ_CONFIG_BACKUP;}
 if(r==PLZ_CONFIG_MISSING&&rb==PLZ_CONFIG_MISSING){PlzConfigResult t=decode_file(tmp,l->capacity,&parsed);if(t==PLZ_CONFIG_OK){adopt_library(l,parsed);return PLZ_CONFIG_BACKUP;}}
 return rb==PLZ_CONFIG_MISSING?r:rb;
}
static PlzReplaceState library_validate_generation(const char*p){
 PlzLibrary*l=NULL;PlzConfigResult r=decode_file(p,PLZ_LIBRARY_MAX,&l);plz_library_free(l);
 return r==PLZ_CONFIG_OK?PLZ_REPLACE_VALID:r==PLZ_CONFIG_MISSING?PLZ_REPLACE_MISSING:r==PLZ_CONFIG_INVALID?PLZ_REPLACE_INVALID:PLZ_REPLACE_IO;
}
PlzConfigResult plz_library_save(const PlzLibrary*l,const char*dir){
 char path[CONFIG_PATH_CAP],backup[CONFIG_PATH_CAP],tmp[CONFIG_PATH_CAP],legacy[CONFIG_PATH_CAP],quarantine[CONFIG_PATH_CAP];
 if(!l||!config_directory(dir)||!config_path(path,dir,CONFIG_FILE)||!config_path(backup,dir,CONFIG_BACKUP)||
    !config_path(tmp,dir,CONFIG_TEMP)||!config_path(legacy,dir,CONFIG_BACKUP_TEMP)||!config_path(quarantine,dir,CONFIG_QUARANTINE))return PLZ_CONFIG_IO;
 if(regular_or_missing(legacy)!=PLZ_CONFIG_MISSING)return PLZ_CONFIG_IO;
 PlzReplaceState prepared=plz_config_prepare(dir,path,backup,tmp,quarantine,library_validate_generation);
 if(prepared!=PLZ_REPLACE_VALID)return prepared==PLZ_REPLACE_INVALID?PLZ_CONFIG_INVALID:PLZ_CONFIG_IO;
 PlzConfigResult r=encode_file(l,tmp);if(r!=PLZ_CONFIG_OK)return r;
 return plz_config_commit(dir,path,backup,tmp,quarantine,library_validate_generation)?PLZ_CONFIG_OK:PLZ_CONFIG_IO;
}

void plz_display_text(char*out,size_t cap,const char*in,size_t input_cap){
 if(!out||!cap)return;
 size_t n=0;if(in)for(size_t i=0;i<input_cap&&in[i]&&n+1<cap;){
  unsigned char ch=(unsigned char)in[i];
  if(ch<0x80){out[n++]=(ch<32||ch==127||ch=='/'||ch=='\\')?' ': (char)ch;i++;continue;}
  size_t len=ch>=0xc2&&ch<=0xdf?2:ch>=0xe0&&ch<=0xef?3:ch>=0xf0&&ch<=0xf4?4:0;
  bool valid=len&&len<=input_cap-i;
  for(size_t j=1;valid&&j<len;j++){unsigned char b=(unsigned char)in[i+j];if((b&0xc0)!=0x80||(j==1&&((ch==0xe0&&b<0xa0)||(ch==0xed&&b>=0xa0)||(ch==0xf0&&b<0x90)||(ch==0xf4&&b>=0x90))))valid=false;}
  if(!valid){out[n++]='?';i++;continue;}if(n+len>=cap)break;memcpy(out+n,in+i,len);n+=len;i+=len;
 }
 while(n&&out[n-1]==' ')n--;
 out[n]=0;
}
