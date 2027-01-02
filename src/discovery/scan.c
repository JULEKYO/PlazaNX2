/* SPDX-License-Identifier: ISC */
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include "scan.h"
#include "nro_metadata.h"
#include "nup_metadata.h"
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#define ROOT_CAP 1024
#define DEPTH_CAP 32
#define STEP_CAP 128u

typedef struct { DIR *dir; char relative[PLZ_PATH_CAP-6];PlzScanDirectoryStamp opened;bool stamp_valid; } Level;
struct PlzScan { char root[ROOT_CAP]; Level levels[DEPTH_CAP+1]; unsigned count,depth; uint64_t limit; PlzScanState state; PlzScanStats stats; PlzScanFound found,audit; void *context,*audit_context;PlzScanDirectoryFound directory_audit;void *directory_context;PlzScanMetadataLookup metadata_lookup;void *metadata_context;bool recovery,switch_first,quick,background,quick_shallow;size_t quick_root;char selected[PLZ_PATH_CAP]; };
static unsigned char lower(unsigned char x){return x>='A'&&x<='Z'?(unsigned char)(x+32):x;}
static bool prefix(const char *s,const char *p){while(*p){if(!*s||lower((unsigned char)*s++)!=lower((unsigned char)*p++))return false;}return *s==0||*s=='/';}
static bool equals(const char *s,const char *p){while(*s&&*p)if(lower((unsigned char)*s++)!=lower((unsigned char)*p++))return false;return !*s&&!*p;}
static bool suffix(const char *s,const char *e){size_t n=strlen(s),m=strlen(e);return n>=m&&equals(s+n-m,e);}
static bool make_path(const PlzScan*s,const char*rel,char*out,size_t cap){int n=snprintf(out,cap,"%s%s%s",s->root,s->root[strlen(s->root)-1]=='/'?"":"/",rel);return n>=0&&(size_t)n<cap;}
static void stop(PlzScan*s,PlzScanState st){while(s->count){closedir(s->levels[--s->count].dir);s->levels[s->count].dir=NULL;}s->state=st;}
bool plz_scan_directory_stamp(const char*root,const char*rel,PlzScanDirectoryStamp*out){
 if(!root||!*root||strlen(root)>=ROOT_CAP||!rel||strlen(rel)>=PLZ_PATH_CAP-6||!out||(*rel&&!plz_homebrew_directory_allowed(rel)))return false;
 char path[ROOT_CAP+PLZ_PATH_CAP];struct stat st;size_t used=strlen(root);memcpy(path,root,used+1);if(lstat(path,&st)||!S_ISDIR(st.st_mode)||S_ISLNK(st.st_mode))return false;
 const char*p=rel;while(*p){const char*slash=strchr(p,'/');size_t n=slash?(size_t)(slash-p):strlen(p);if(!n||p[n-1]==' '||p[n-1]=='.'||used+n+2>sizeof path)return false;for(size_t i=0;i<n;i++){unsigned char c=(unsigned char)p[i];if(c<32||c==127||c=='\\'||c==':'||c=='*'||c=='?'||c=='"'||c=='<'||c=='>'||c=='|')return false;}if(path[used-1]!='/')path[used++]='/';memcpy(path+used,p,n);used+=n;path[used]=0;if(lstat(path,&st)||!S_ISDIR(st.st_mode)||S_ISLNK(st.st_mode))return false;if(!slash)break;p=slash+1;if(!*p)return false;}
 *out=(PlzScanDirectoryStamp){(uint64_t)st.st_mtime,(uint64_t)st.st_dev,(uint64_t)st.st_ino};return true;
}
static bool stamp_equal(PlzScanDirectoryStamp a,PlzScanDirectoryStamp b){return a.mtime==b.mtime&&a.device==b.device&&a.inode==b.inode;}
static bool push(PlzScan*s,const char*rel){
 char path[ROOT_CAP+PLZ_PATH_CAP];if(s->count>DEPTH_CAP||strlen(rel)>=sizeof s->levels[0].relative||!make_path(s,rel,path,sizeof path)){s->stats.depth_skipped++;return false;}
 DIR*d=NULL;
#if defined(O_DIRECTORY) && defined(O_NOFOLLOW) && defined(__linux__)
 int fd=open(path,O_RDONLY|O_DIRECTORY|O_NOFOLLOW);if(fd>=0){d=fdopendir(fd);if(!d)close(fd);}
#else
 d=opendir(path);
#endif
 if(!d){s->stats.errors++;return false;}
 Level*l=&s->levels[s->count++];l->dir=d;strcpy(l->relative,rel);l->stamp_valid=s->background&&plz_scan_directory_stamp(s->root,rel,&l->opened);s->stats.directories_opened++;return true;
}
static uint32_t le32(const unsigned char*p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static uint64_t le64(const unsigned char*p){return (uint64_t)le32(p)|((uint64_t)le32(p+4)<<32);}
static PlzHeaderStatus header(const char*path,PlzEntryKind kind,uint64_t*bytes){
 int flags=O_RDONLY;
#ifdef O_NOFOLLOW
 flags|=O_NOFOLLOW;
#endif
 int fd=open(path,flags);if(fd<0)return PLZ_HEADER_UNREADABLE;
 struct stat st;unsigned char b[0x104];size_t need=kind==PLZ_HOME_BREW?32:kind==PLZ_ARCHIVE_INVENTORY?(suffix(path,".xci")?0x104:16):128;
 if(fstat(fd,&st)||!S_ISREG(st.st_mode)||st.st_size<0){close(fd);return PLZ_HEADER_UNREADABLE;}*bytes=(uint64_t)st.st_size;
 if(*bytes<need){close(fd);return PLZ_HEADER_MALFORMED;}
 if(need>sizeof b){close(fd);return PLZ_HEADER_MALFORMED;}
 FILE*f=fdopen(fd,"rb");if(!f){close(fd);return PLZ_HEADER_UNREADABLE;}
 size_t got=fread(b,1,need,f);fclose(f);
 if(got!=need)return PLZ_HEADER_UNREADABLE;
 if(kind==PLZ_HOME_BREW){
  /* NRO0 at 0x10, declared image extent at 0x18. Asset tail may follow.
     Recognition is not execution permission or full binary validation. */
  if(memcmp(b+16,"NRO0",4))return PLZ_HEADER_MALFORMED;
  uint32_t size=le32(b+24);return size>=0x80&&size<=*bytes?PLZ_HEADER_RECOGNIZED:PLZ_HEADER_MALFORMED;
 }
 if(kind==PLZ_ARCHIVE_INVENTORY){
  if(suffix(path,".xci"))return *bytes>=0x200&&!memcmp(b+0x100,"HEAD",4)?PLZ_HEADER_RECOGNIZED:PLZ_HEADER_MALFORMED;
  if(memcmp(b,"PFS0",4))return PLZ_HEADER_MALFORMED;
  uint64_t count=le32(b+4),str=le32(b+8);
  return count&&count<=100000&&str&&16+count*24+str<=*bytes?PLZ_HEADER_RECOGNIZED:PLZ_HEADER_MALFORMED;
 }
 /* NUP v1 superblock magic/extent only. No TOC, program or game data is read. */
 if(memcmp(b,"NUP",3))return PLZ_HEADER_MALFORMED;
 if(b[3]!=1)return PLZ_HEADER_UNSUPPORTED;
 /* Published draft v1: inspect header size and overall file extent only. */
 if(b[4]!=128||b[5]!=0||b[6]!=1||b[7]!=0)return PLZ_HEADER_UNSUPPORTED;
 uint64_t toc=le64(b+8),toc_bytes=le64(b+16),blob=le64(b+56),extent=le64(b+64);
 if(extent<*bytes||toc!=128||toc>extent||toc_bytes>extent-toc||blob<toc+toc_bytes||blob>extent||blob%16||!le32(b+72))
    return PLZ_HEADER_MALFORMED;
 if(le32(b+76))return PLZ_HEADER_UNSUPPORTED;
 return PLZ_HEADER_RECOGNIZED;
}
/* Official ounce-hbmenu (17c8be969c8a29b0a49335181b35064904f126ff,
   common/menu-entry.c): the marker is .filename.star beside the selected NRO.
   Collapsing a directory replaces its path with the actual NRO before marking.
   A genuine folder also has .dirname.star beside that folder; accept that
   legacy folder star only if it now resolves to this exact app under the
   upstream matching-name / single non-hidden NRO rule. Read stat only. */
static bool marker_local(const char*local){
 const char*name=strrchr(local,'/');if(!name||!name[1])return false;name++;
 char path[ROOT_CAP+PLZ_PATH_CAP];size_t prefix_len=(size_t)(name-local);
 int n=snprintf(path,sizeof path,"%.*s.%s.star",(int)prefix_len,local,name);
 struct stat st;return n>0&&(size_t)n<sizeof path&&!lstat(path,&st)&&S_ISREG(st.st_mode);
}
static bool marker_for_nro(const char*rel,const char*local){
 if(marker_local(local))return true;
 /* No root marker or private backend folder import. */
 if(!prefix(rel,"switch")||!strchr(rel,'/')||!strchr(strchr(rel,'/')+1,'/'))return false;
 const char*slash=strrchr(local,'/');if(!slash||!slash[1])return false;
 const char*filename=slash+1;char dir[ROOT_CAP+PLZ_PATH_CAP],matching[ROOT_CAP+PLZ_PATH_CAP];size_t len=(size_t)(slash-local);
 if(!len||len>=sizeof dir||filename[0]=='.')return false;
 memcpy(dir,local,len);dir[len]=0;
 if(!marker_local(dir))return false;
 const char*dirname=strrchr(dir,'/');if(!dirname||!dirname[1])return false;dirname++;
 int n=snprintf(matching,sizeof matching,"%s/%s.nro",dir,dirname);if(n<=0||(size_t)n>=sizeof matching)return false;
 struct stat st;
 if(!lstat(matching,&st))return S_ISREG(st.st_mode)&&equals(matching,local);
 /* The original menu counts any nonhidden entry with .nro suffix before
    checking file type. Honor ambiguity and cap directory work. */
 DIR*d=opendir(dir);if(!d)return false;unsigned count=0,visited=0;bool found=false;struct dirent*entry;
 while((entry=readdir(d))){
  if(++visited>4096){found=false;break;}
  if(entry->d_name[0]=='.'||!suffix(entry->d_name,".nro"))continue;
  if(++count>1){found=false;break;}
  found=equals(entry->d_name,filename);
 }
 closedir(d);return count==1&&found;
}
static void audit_path(PlzScan*,const char*,PlzScanReason);
static PlzScanReason resolve_nro(const char*,const char*,char path[ROOT_CAP+PLZ_PATH_CAP]);
static void emit_file(PlzScan*s,const char*rel,const char*local,PlzEntryKind kind){
 char canonical[PLZ_PATH_CAP];int n=snprintf(canonical,sizeof canonical,"sdmc:/%s",rel);
 if(n<0||(size_t)n>=sizeof canonical){s->stats.depth_skipped++;return;}
 if(kind!=PLZ_HOME_BREW&&!plz_inventory_path_allowed(canonical)){s->stats.excluded++;audit_path(s,rel,PLZ_SCAN_REASON_PROTECTED);return;}
 const char*name=strrchr(rel,'/');name=name?name+1:rel;
 char display[PLZ_NAME_CAP];size_t name_len=strlen(name);
 if(kind==PLZ_NUP_INVENTORY&&name>rel&&(equals(name,"00")||equals(name,"01")||equals(name,"000")||equals(name,"001"))){const char*end=name-1,*start=end;while(start>rel&&start[-1]!='/')start--;if(end>start){name=start;name_len=(size_t)(end-start);}}
 plz_display_text(display,sizeof display,name,name_len);
 PlzScanItem item={.path=canonical,.display_name=display[0]?display:"Unnamed item",.kind=kind};
 item.status=header(local,kind,&item.bytes);
 item.reason=item.status==PLZ_HEADER_RECOGNIZED?PLZ_SCAN_REASON_NO_METADATA:item.status==PLZ_HEADER_MALFORMED?PLZ_SCAN_REASON_MALFORMED:item.status==PLZ_HEADER_UNSUPPORTED?PLZ_SCAN_REASON_UNSUPPORTED:PLZ_SCAN_REASON_UNREADABLE;
 if(!s->recovery&&item.status==PLZ_HEADER_RECOGNIZED&&kind==PLZ_HOME_BREW)item.hbmenu_favourite=s->selected[0]?marker_local(local):marker_for_nro(rel,local);
 PlzNroMetadata meta={0};
 if(item.status==PLZ_HEADER_RECOGNIZED&&kind==PLZ_HOME_BREW){
  bool cached=s->metadata_lookup&&s->metadata_lookup(s->metadata_context,canonical,&meta);if(cached)s->stats.metadata_cache_hits++;
  if(cached||plz_nro_metadata_read(local,&meta,NULL,0,NULL)){
   if(*meta.name)item.display_name=meta.name;
   item.publisher=meta.publisher;item.version=meta.version;item.icon_available=meta.icon_available;item.reason=meta.icon_available?PLZ_SCAN_REASON_ACCEPTED:PLZ_SCAN_REASON_NO_ARTWORK;
  }
 }
 else if(item.status==PLZ_HEADER_RECOGNIZED&&kind==PLZ_NUP_INVENTORY){
  bool base=false;if(plz_nup_metadata_read(local,&meta,NULL,0,NULL,&base)){
   if(*meta.name)item.display_name=meta.name;
   item.publisher=meta.publisher;item.version=meta.version;item.icon_available=meta.icon_available;item.reason=meta.icon_available?PLZ_SCAN_REASON_ACCEPTED:PLZ_SCAN_REASON_NO_ARTWORK;item.content_only=!base;item.platform=meta.platform;
  }
 }
 if(item.status==PLZ_HEADER_RECOGNIZED&&kind==PLZ_HOME_BREW&&strlen(canonical)>=512)item.reason=PLZ_SCAN_REASON_LONG_LOADER_PATH;
 s->stats.candidates++;if(s->found)s->found(&item,s->context);
}
/* Private profile roots are never traversed, even if they contain files
   with a game-like suffix; only the backend's known ordinary NRO is probed. */
static bool backend_root(const char*r){return equals(r,"switch/nx2-brerun")||equals(r,"switch/nx2-brerun-test")||equals(r,"iz2s/modules/nx2-brerun")||equals(r,"iz2s/modules/nx2-brerun-test");}
static bool reserved(const char*r){return plz_inventory_reserved_relative(r)||plz_inventory_private_relative(r)||suffix(r,".nxbrerun")||backend_root(r);}
static bool library_backend(const char*r){return plz_nup_library_relative(r)&&!prefix(r,"Games");}
/* Ordinary /switch applications can legitimately sit in a folder named
   "config", "bin" or "plugins". Exclude real protected roots and private
   save/profile/ROM image components, not every generic tool folder name. */
#define backend_technical plz_homebrew_backend_technical
#define ordinary_homebrew_dir plz_homebrew_directory_allowed
/* Startup does not visit common nested application resource trees. Full
 * refresh can still inspect an ordinary NRO placed in a tool subdirectory.
 * BreRun 1.3 generates its standard hbmenu shortcuts directly in /switch,
 * so this does not exclude those ordinary files. */
static bool quick_resource_dir(const char*rel){
 const char*last=strrchr(rel,'/');if(!last||(prefix(rel,"switch")&&last==strchr(rel,'/')))return false;last++;
 const char*names[]={"assets","resources","textures","shaders","fonts","music","audio","sounds","screenshots","themes","thumbnails","cache","logs","backups"};
 for(size_t i=0;i<sizeof names/sizeof*names;i++)if(equals(last,names[i]))return true;
 return false;
}
#define backend_nro plz_homebrew_backend_nro
PlzScanReason plz_scan_nro_path_policy(const char*canonical){switch(plz_homebrew_path_policy(canonical)){case PLZ_HB_PATH_ACCEPTED:return PLZ_SCAN_REASON_ACCEPTED;case PLZ_HB_PATH_LONG:return PLZ_SCAN_REASON_LONG_LOADER_PATH;case PLZ_HB_PATH_PROTECTED:return PLZ_SCAN_REASON_PROTECTED;default:return PLZ_SCAN_REASON_INVALID_PATH;}}
const char*plz_scan_reason_name(PlzScanReason reason){static const char*const text[]={"Accepted","Accepted - no metadata/artwork","Intentionally hidden","Malformed header","Unsupported header/version","Unreadable file","Protected/private location","Invalid path","Library capacity reached","Accepted - loader path exceeds 511 bytes","Resource subtree deferred","Not scanned","Accepted - artwork unavailable","Emulator core or internal resource"};return (unsigned)reason<PLZ_SCAN_REASON_COUNT?text[reason]:"Unknown";}
static bool quick_known_root(const char*r){const char*roots[]={"switch","roms","Games","nx2-relink","iz2s/modules/nx2-brerun","nx2-brerun/games","nx2"};for(size_t i=0;i<sizeof roots/sizeof*roots;i++)if(prefix(r,roots[i]))return true;return false;}
/* Read only documented application/game roots. Validate every parent
   component so a host symlink cannot redirect a quick check into private
   paths. Missing optional roots are normal, inaccessible roots are partial. */
static bool quick_safe_root(PlzScan*s,const char*rel){
 char path[ROOT_CAP+PLZ_PATH_CAP];struct stat st;if(!make_path(s,"",path,sizeof path))return false;
 size_t used=strlen(path);if(*rel&&used&&path[used-1]!='/')path[used++]='/';path[used]=0;
 const char*p=rel;while(*p){const char*slash=strchr(p,'/');size_t n=slash?(size_t)(slash-p):strlen(p);if(!n||used+n+2>sizeof path)return false;
  memcpy(path+used,p,n);used+=n;path[used]=0;if(lstat(path,&st)){if(errno!=ENOENT&&errno!=ENOTDIR)s->stats.errors++;return false;}
  if(S_ISLNK(st.st_mode)){s->stats.symlinks++;return false;}if(!S_ISDIR(st.st_mode))return false;
  if(!slash)break;
  path[used++]='/';path[used]=0;p=slash+1;
 }
 return true;
}
static bool quick_next_root(PlzScan*s){
 /* switch already contains switch/nx2-brerun and switch/nx2-relink. */
 static const char*const roots[][3]={{"switch","Switch","SWITCH"},{"roms","ROMS","Roms"},{"Games","games","GAMES"},{"nx2-relink",NULL,NULL},{"iz2s/modules/nx2-brerun",NULL,NULL},{"nx2-brerun/games",NULL,NULL},{"nx2",NULL,NULL},{"",NULL,NULL}};
 while(s->quick_root<sizeof roots/sizeof*roots){size_t index=s->quick_root++;const char*r=NULL;
  /* FAT is case-insensitive; host fixtures can provide the usual spelling
     variants. Stop after the first actual path to avoid duplicate scans. */
  for(unsigned i=0;i<3&&roots[index][i];i++)if(quick_safe_root(s,roots[index][i])){r=roots[index][i];break;}
  if(!r)continue;
  s->quick_shallow=!*r;if(push(s,r))return true;
 }
 return false;
}
PlzScan *plz_scan_new_scope(const char*root,unsigned max_depth,uint64_t max_entries,PlzScanFound found,void*context,PlzScanScope scope){
 if(!root||!*root||strlen(root)>=ROOT_CAP||(unsigned)scope>PLZ_SCAN_SCOPE_BACKGROUND)return NULL;
 PlzScan*s=calloc(1,sizeof*s);if(!s)return NULL;strcpy(s->root,root);
 s->depth=max_depth&&max_depth<DEPTH_CAP?max_depth:DEPTH_CAP;s->limit=max_entries?max_entries:UINT64_MAX;s->found=found;s->context=context;s->recovery=scope==PLZ_SCAN_SCOPE_RECOVERY;s->quick=scope==PLZ_SCAN_SCOPE_QUICK;s->background=scope==PLZ_SCAN_SCOPE_BACKGROUND;s->stats.quick_scope=s->quick;s->stats.background_scope=s->background;
 struct stat st;if(lstat(root,&st)||!S_ISDIR(st.st_mode)||S_ISLNK(st.st_mode)){stop(s,PLZ_SCAN_PARTIAL);s->stats.errors++;return s;}
 if(s->quick){if(!quick_next_root(s))stop(s,s->stats.errors?PLZ_SCAN_PARTIAL:PLZ_SCAN_DONE);return s;}
 if(!push(s,"")){stop(s,PLZ_SCAN_PARTIAL);s->stats.errors++;}
 else if(!s->background){const char*spellings[]={"switch","Switch","SWITCH"};for(size_t i=0;i<3;i++)if(quick_safe_root(s,spellings[i])){s->switch_first=push(s,spellings[i]);break;}}
 return s;
}

PlzScanReason plz_scan_nro_selected_policy(const char*canonical){
 if(canonical&&!strncmp(canonical,"sdmc:/",6)&&plz_homebrew_internal_component(canonical+6))return PLZ_SCAN_REASON_INTERNAL_COMPONENT;
 PlzScanReason policy=plz_scan_nro_path_policy(canonical);if(policy!=PLZ_SCAN_REASON_ACCEPTED)return policy;
 const char*rel=canonical+6;
 /* No backend/system helpers, Plaza executable, updater or private staging. */
 if(plz_homebrew_backend_technical(rel)||equals(rel,"switch/Plaza-NX2/Plaza-NX2.nro")||prefix(rel,"switch/Plaza-NX2/update-inbox")||prefix(rel,"switch/Plaza-NX2/.plaza-update"))return PLZ_SCAN_REASON_PROTECTED;
 return PLZ_SCAN_REASON_ACCEPTED;
}
PlzScan *plz_scan_new_selected(const char*root,const char*canonical,PlzScanFound found,void*context){
 if(!root||!*root||strlen(root)>=ROOT_CAP||plz_scan_nro_selected_policy(canonical)!=PLZ_SCAN_REASON_ACCEPTED||!found)return NULL;
 PlzScan*s=calloc(1,sizeof*s);if(!s)return NULL;
 strcpy(s->root,root);strcpy(s->selected,canonical);s->found=found;s->context=context;s->state=PLZ_SCAN_ACTIVE;return s;
}
PlzScan *plz_scan_new_mode(const char*root,unsigned max_depth,uint64_t max_entries,PlzScanFound found,void*context,bool recovery){return plz_scan_new_scope(root,max_depth,max_entries,found,context,recovery?PLZ_SCAN_SCOPE_RECOVERY:PLZ_SCAN_SCOPE_FULL);}
PlzScan *plz_scan_new(const char*root,unsigned max_depth,uint64_t max_entries,PlzScanFound found,void*context){return plz_scan_new_mode(root,max_depth,max_entries,found,context,false);}
void plz_scan_set_metadata_lookup(PlzScan*s,PlzScanMetadataLookup lookup,void*context){if(s&&!s->recovery){s->metadata_lookup=lookup;s->metadata_context=context;}}
void plz_scan_set_directory_audit(PlzScan*s,PlzScanDirectoryFound found,void*context){if(s){s->directory_audit=found;s->directory_context=context;}}
void plz_scan_set_audit(PlzScan*s,PlzScanFound found,void*context){if(s){s->audit=found;s->audit_context=context;}}
static void audit_path(PlzScan*s,const char*rel,PlzScanReason reason){if(!s->audit||!rel)return;char p[PLZ_PATH_CAP];int n=snprintf(p,sizeof p,"sdmc:/%s",rel);if(n<=0||(size_t)n>=sizeof p)return;PlzScanItem item={.path=p,.display_name="",.kind=PLZ_HOME_BREW,.status=PLZ_HEADER_UNSUPPORTED,.reason=reason,.diagnostic_only=true};s->audit(&item,s->audit_context);}
PlzScanState plz_scan_step(PlzScan*s,unsigned budget){
 if(!s)return PLZ_SCAN_PARTIAL;
 if(budget>STEP_CAP)budget=STEP_CAP;
 if(budget&&s->state==PLZ_SCAN_ACTIVE&&s->selected[0]){
  char local[ROOT_CAP+PLZ_PATH_CAP];PlzScanReason reason=resolve_nro(s->root,s->selected,local);s->stats.visited=1;
  if(reason==PLZ_SCAN_REASON_ACCEPTED)emit_file(s,s->selected+6,local,PLZ_HOME_BREW);
  else {PlzScanItem item={.path=s->selected,.display_name="",.kind=PLZ_HOME_BREW,.status=PLZ_HEADER_UNREADABLE,.reason=reason,.diagnostic_only=true};s->found(&item,s->context);}
  stop(s,PLZ_SCAN_DONE);return s->state;
 }
 while(budget--&&s->state==PLZ_SCAN_ACTIVE){
  if(!s->count){if(s->quick&&quick_next_root(s))continue;stop(s,(s->stats.errors||s->stats.depth_skipped)?PLZ_SCAN_PARTIAL:PLZ_SCAN_DONE);break;}
  if(s->stats.visited>=s->limit){stop(s,PLZ_SCAN_CAPPED);break;}
  Level*l=&s->levels[s->count-1];errno=0;struct dirent*d=readdir(l->dir);
  if(!d){if(errno)s->stats.errors++;else if(s->directory_audit){PlzScanDirectoryStamp completed={0};bool valid=l->stamp_valid&&plz_scan_directory_stamp(s->root,l->relative,&completed);if(valid&&!stamp_equal(l->opened,completed))s->stats.errors++;else s->directory_audit(l->relative,completed,s->directory_context);}closedir(l->dir);s->count--;continue;}
  if(!strcmp(d->d_name,".")||!strcmp(d->d_name,".."))continue;
  s->stats.visited++;
  if(s->switch_first&&!*l->relative&&equals(d->d_name,"switch"))continue;
  char rel[PLZ_PATH_CAP-6],path[ROOT_CAP+PLZ_PATH_CAP];
  int n=snprintf(rel,sizeof rel,"%s%s%s",l->relative,*l->relative?"/":"",d->d_name);
  if(n<0||(size_t)n>=sizeof rel||strchr(d->d_name,'/')||!make_path(s,rel,path,sizeof path)){s->stats.depth_skipped++;continue;}
  if(s->quick_shallow){char canonical[PLZ_PATH_CAP];int cn=snprintf(canonical,sizeof canonical,"sdmc:/%s",rel);
   if(!(cn>0&&(size_t)cn<sizeof canonical&&plz_nup_candidate_path(canonical))&&!suffix(rel,".nsp")&&!suffix(rel,".nsz")&&!suffix(rel,".xci")&&!suffix(rel,".nro"))continue;
  }
  if(plz_homebrew_internal_component(rel)){s->stats.excluded++;audit_path(s,rel,PLZ_SCAN_REASON_INTERNAL_COMPONENT);continue;}
  /* A directory listing already supplies the type on FAT/host adapters
   * which support d_type. Skip known regular non-candidates without one
   * stat per unrelated asset. DT_UNKNOWN still uses the original stat;
   * candidate and directory paths always get their original validation. */
#if defined(DT_REG)
  if(d->d_type==DT_REG){
   char candidate[PLZ_PATH_CAP];int cn=snprintf(candidate,sizeof candidate,"sdmc:/%s",rel);
   if(!suffix(rel,".nro")&&!suffix(rel,".nsp")&&!suffix(rel,".nsz")&&!suffix(rel,".xci")&&
      !(cn>0&&(size_t)cn<sizeof candidate&&plz_nup_candidate_path(candidate))){s->stats.irrelevant_regular_skipped++;continue;}
  }
#endif
  struct stat st;if(lstat(path,&st)){s->stats.errors++;audit_path(s,rel,PLZ_SCAN_REASON_UNREADABLE);continue;}if(S_ISLNK(st.st_mode)){s->stats.symlinks++;audit_path(s,rel,PLZ_SCAN_REASON_PROTECTED);continue;}
  if(S_ISDIR(st.st_mode)){
   if(prefix(rel,"switch/Plaza-NX2/update-inbox")||prefix(rel,"switch/Plaza-NX2/.plaza-update")){s->stats.excluded++;audit_path(s,rel,PLZ_SCAN_REASON_PROTECTED);continue;}
   if(s->quick_shallow)continue;
   if(s->quick&&quick_resource_dir(rel)){s->stats.resource_deferred++;audit_path(s,rel,PLZ_SCAN_REASON_RESOURCE_DEFERRED);continue;}
   /* The slow scope searches previously unvisited/nonstandard roots only.
      It may inspect normal deferred resource dirs under known roots only on
      an explicit Full refresh; that avoids repeated huge asset traversal. */
   if(s->background&&quick_known_root(rel))continue;
   if(s->background&&quick_resource_dir(rel)){s->stats.resource_deferred++;audit_path(s,rel,PLZ_SCAN_REASON_RESOURCE_DEFERRED);continue;}
   if((backend_technical(rel)&&!library_backend(rel)&&!backend_root(rel)&&!equals(rel,"iz2s/modules")&&!equals(rel,"nx2-brerun"))||(reserved(rel)&&!ordinary_homebrew_dir(rel)&&!(backend_root(rel)&&library_backend(rel)&&!s->recovery))||(s->recovery&&!prefix(rel,"switch"))){
    s->stats.excluded++;audit_path(s,rel,PLZ_SCAN_REASON_PROTECTED);
    if(!s->recovery&&backend_root(rel)){
     char item[PLZ_PATH_CAP-6],file[ROOT_CAP+PLZ_PATH_CAP];
     int k=snprintf(item,sizeof item,"%s/nx2-brerun.nro",rel);
     struct stat b;
     if(k>0&&(size_t)k<sizeof item&&make_path(s,item,file,sizeof file)&&!lstat(file,&b)&&S_ISREG(b.st_mode))emit_file(s,item,file,PLZ_HOME_BREW);
    }
    continue;
   }
   if(s->count>s->depth)s->stats.depth_skipped++;else push(s,rel);
  }else if(S_ISREG(st.st_mode)){
   if(equals(rel,"switch/Plaza-NX2/Plaza-NX2.nro"))continue;
   if(s->background&&!*l->relative)continue;
   if(s->recovery){if(prefix(rel,"switch")&&suffix(rel,".nro"))emit_file(s,rel,path,PLZ_HOME_BREW);continue;}
   char canonical[PLZ_PATH_CAP];int cn=snprintf(canonical,sizeof canonical,"sdmc:/%s",rel);
   if(cn>0&&(size_t)cn<sizeof canonical&&plz_nup_candidate_path(canonical))emit_file(s,rel,path,PLZ_NUP_INVENTORY);
   else if((suffix(rel,".nsp")||suffix(rel,".nsz")||suffix(rel,".xci"))&&!suffix(rel,".update.nsp")&&!suffix(rel,".update.nsz")&&!suffix(rel,".update.xci"))emit_file(s,rel,path,PLZ_ARCHIVE_INVENTORY);
   else if(suffix(rel,".nro")){PlzScanReason policy=plz_scan_nro_path_policy(canonical);if(policy==PLZ_SCAN_REASON_ACCEPTED||policy==PLZ_SCAN_REASON_LONG_LOADER_PATH)emit_file(s,rel,path,PLZ_HOME_BREW);else{s->stats.excluded++;audit_path(s,rel,policy);}}
  }
 }
 return s->state;
}
PlzScanStats plz_scan_stats(const PlzScan*s){return s?s->stats:(PlzScanStats){0};}
void plz_scan_cancel(PlzScan*s){if(s&&s->state==PLZ_SCAN_ACTIVE)stop(s,PLZ_SCAN_CANCELLED);}
void plz_scan_free(PlzScan*s){if(s){plz_scan_cancel(s);free(s);}}

static PlzScanReason resolve_nro(const char*root,const char*canonical,char path[ROOT_CAP+PLZ_PATH_CAP]){
 if(!root||!*root||strlen(root)>=ROOT_CAP)return PLZ_SCAN_REASON_INVALID_PATH;
 PlzScanReason policy=plz_scan_nro_path_policy(canonical);if(policy!=PLZ_SCAN_REASON_ACCEPTED&&policy!=PLZ_SCAN_REASON_LONG_LOADER_PATH)return policy;
 const char*rel=canonical+6;bool backend=backend_nro(rel);
 char prefix_path[PLZ_PATH_CAP];struct stat st;
 if(lstat(root,&st))return PLZ_SCAN_REASON_UNREADABLE;
 if(!S_ISDIR(st.st_mode)||S_ISLNK(st.st_mode))return PLZ_SCAN_REASON_PROTECTED;
 int n=snprintf(path,(ROOT_CAP+PLZ_PATH_CAP),"%s%s",root,root[strlen(root)-1]=='/'?"":"/");
 if(n<=0||(size_t)n>=(ROOT_CAP+PLZ_PATH_CAP))return PLZ_SCAN_REASON_INVALID_PATH;
 size_t full=(size_t)n;
 const char*p=rel;
 while(*p){
  const char*slash=strchr(p,'/');size_t part=slash?(size_t)(slash-p):strlen(p);
  if(!part||(part==1&&p[0]=='.')||(part==2&&p[0]=='.'&&p[1]=='.')||full+part+2>(ROOT_CAP+PLZ_PATH_CAP))return PLZ_SCAN_REASON_INVALID_PATH;
  size_t plen=(size_t)(p-rel)+part;if(plen>=sizeof prefix_path)return PLZ_SCAN_REASON_INVALID_PATH;memcpy(prefix_path,rel,plen);prefix_path[plen]=0;if(reserved(prefix_path)&&!ordinary_homebrew_dir(prefix_path)&&!(backend&&backend_root(prefix_path)))return PLZ_SCAN_REASON_PROTECTED;
  memcpy(path+full,p,part);full+=part;path[full]=0;
  if(lstat(path,&st))return PLZ_SCAN_REASON_UNREADABLE;
 if(S_ISLNK(st.st_mode))return PLZ_SCAN_REASON_PROTECTED;
  if(!slash){if(!S_ISREG(st.st_mode))return PLZ_SCAN_REASON_INVALID_PATH;break;}
  if(!S_ISDIR(st.st_mode)||!slash[1])return PLZ_SCAN_REASON_INVALID_PATH;
  path[full++]='/';path[full]=0;p=slash+1;
 }
 return PLZ_SCAN_REASON_ACCEPTED;
}

bool plz_scan_revalidate_nro(const char*root,const char*canonical){
 char path[ROOT_CAP+PLZ_PATH_CAP];uint64_t bytes=0;return resolve_nro(root,canonical,path)==PLZ_SCAN_REASON_ACCEPTED&&header(path,PLZ_HOME_BREW,&bytes)==PLZ_HEADER_RECOGNIZED;
}

bool plz_scan_hbmenu_favourite(const char*root,const char*canonical){
 if(!plz_scan_revalidate_nro(root,canonical))return false;
 char path[ROOT_CAP+PLZ_PATH_CAP];int n=snprintf(path,sizeof path,"%s%s%s",root,root[strlen(root)-1]=='/'?"":"/",canonical+6);
 return n>0&&(size_t)n<sizeof path&&marker_for_nro(canonical+6,path);
}

bool plz_scan_read_nro_icon(const char*root,const char*canonical,unsigned char*icon,size_t cap,size_t*size){
 if(size)*size=0;
 if(!icon||!size||!plz_scan_revalidate_nro(root,canonical))return false;
 char path[ROOT_CAP+PLZ_PATH_CAP];
 int n=snprintf(path,sizeof path,"%s%s%s",root,root[strlen(root)-1]=='/'?"":"/",canonical+6);
 if(n<0||(size_t)n>=sizeof path)return false;
 PlzNroMetadata meta;return plz_nro_metadata_read(path,&meta,icon,cap,size)&&*size>0;
}

bool plz_scan_read_nup_icon(const char*root,const char*canonical,unsigned char*icon,size_t cap,size_t*size){
 if(size)*size=0;
 if(!root||!*root||strlen(root)>=ROOT_CAP||!canonical||strncmp(canonical,"sdmc:/",6)||strlen(canonical)>=PLZ_PATH_CAP||!plz_nup_candidate_path(canonical)||!plz_inventory_path_allowed(canonical)||!icon||!size)return false;
 const char*rel=canonical+6;if(!*rel||strchr(rel,'\\')||strchr(rel,':')||strchr(rel,'"'))return false;
 char path[ROOT_CAP+PLZ_PATH_CAP],prefix_path[PLZ_PATH_CAP];struct stat st;
 if(lstat(root,&st)||!S_ISDIR(st.st_mode))return false;
 int n=snprintf(path,sizeof path,"%s%s",root,root[strlen(root)-1]=='/'?"":"/");if(n<=0||(size_t)n>=sizeof path)return false;
 size_t full=(size_t)n;const char*p=rel;
 while(*p){const char*slash=strchr(p,'/');size_t part=slash?(size_t)(slash-p):strlen(p);
  if(!part||(part==1&&p[0]=='.')||(part==2&&p[0]=='.'&&p[1]=='.')||full+part+2>sizeof path)return false;
  size_t plen=(size_t)(p-rel)+part;if(plen>=sizeof prefix_path)return false;memcpy(prefix_path,rel,plen);prefix_path[plen]=0;if(reserved(prefix_path)&&!(backend_root(prefix_path)&&library_backend(prefix_path)))return false;
  memcpy(path+full,p,part);full+=part;path[full]=0;if(lstat(path,&st)||S_ISLNK(st.st_mode))return false;
  if(!slash){if(!S_ISREG(st.st_mode))return false;break;}
  if(!S_ISDIR(st.st_mode)||!slash[1])return false;
  path[full++]='/';path[full]=0;p=slash+1;
 }
 PlzNroMetadata meta;bool base=false;return plz_nup_metadata_read(path,&meta,icon,cap,size,&base)&&*size>0;
}
