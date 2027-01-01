/* SPDX-License-Identifier: ISC
 * Original bounded reader of existing public-format local shortcut metadata.
 * Only standard NRO handoff is available. CRC is integrity, not authenticity. */
#define _POSIX_C_SOURCE 200809L
#include "brerun_association.h"
#include "../core/config_replace.h"
#include "../core/sha256.h"
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <limits.h>
#define SHORTCUT_MAX (2u*1024u*1024u)
#define FOOTER_SIZE 280u
#define SHORTCUT_PREFIX "sdmc:/switch/brerun-"
#define CFG_PATH_CAP 2048u
#define CFG_MAX (2u*1024u*1024u)
typedef struct {char inventory[PLZ_PATH_CAP],source_name[PLZ_NAME_CAP],source_publisher[PLZ_NAME_CAP],source_version[24];PlzEntryKind kind;PlzGamePlatform platform;PlzBreRunShortcut shortcut;} Link;
struct PlzBreRunAssociations {Link*links;size_t n,cap;};
static bool hex(const char*s,size_t n){if(!s)return false;for(size_t i=0;i<n;i++)if(!s[i]||!strchr("0123456789abcdef",s[i]))return false;return s[n]==0;}
static bool shortcut_path(const char*p,char id[33]){size_t prefix=sizeof SHORTCUT_PREFIX-1;if(!p||strlen(p)!=prefix+36||memcmp(p,SHORTCUT_PREFIX,prefix)||strcmp(p+prefix+32,".nro"))return false;char text[33];memcpy(text,p+prefix,32);text[32]=0;if(!hex(text,32))return false;if(id)memcpy(id,text,33);return true;}
bool plz_brerun_shortcut_candidate(const PlzEntry*e){return e&&e->kind==PLZ_HOME_BREW&&!e->hidden&&shortcut_path(e->path,NULL);}
static bool clean(const unsigned char*p,size_t n,bool optional){const unsigned char*end=memchr(p,0,n);if(!end||(!optional&&end==p))return false;for(const unsigned char*q=p;q<end;q++)if(*q<32||*q==127)return false;return true;}
static bool zero(const unsigned char*p,size_t n){for(size_t i=0;i<n;i++)if(p[i])return false;return true;}
static uint32_t le32(const unsigned char*p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static void crc_table(uint32_t t[256]){for(unsigned i=0;i<256;i++){uint32_t c=i;for(unsigned j=0;j<8;j++)c=(c>>1)^((0u-(c&1u))&0xedb88320u);t[i]=c;}}
static uint32_t crc_update(uint32_t c,const uint32_t t[256],const unsigned char*p,size_t n){for(size_t i=0;i<n;i++)c=(c>>8)^t[(c^p[i])&255u];return c;}
/* The public 256-byte record is documented by BreRun; the surrounding 280-byte
 * standard hbmenu footer is observed in pinned v1.3. We read only fixed fields,
 * never derive opaque IDs, reproduce upstream code, or construct a shortcut. */
static bool footer_read(const unsigned char b[FOOTER_SIZE],const char*id,PlzBreRunShortcut*out){
 const unsigned char*r=b+8;
 if(memcmp(b,"BRHBC01\n",8)||!hex((const char*)r,32)||strcmp((const char*)r,id)||!clean(r+33,96,false)||!clean(r+129,16,true)||!clean(r+145,16,true)||!hex((const char*)r+161,16)||r[178]<1||r[178]>3||r[179]!=1||(!zero(r+180,17)&&!hex((const char*)r+180,16))||!hex((const char*)r+197,32)||!zero(r+230,26))return false;
 memcpy(out->id,r,33);memcpy(out->title,r+33,96);memcpy(out->version,r+129,16);memcpy(out->title_id,r+161,17);memcpy(out->revision,r+197,33);out->platform=r[178];return true;
}
static bool inspect_file(const char*root,const char*canonical,PlzBreRunShortcut*out){
 char id[33],local[CFG_PATH_CAP];if(!shortcut_path(canonical,id)||!root||!*root)return false;
 int n=snprintf(local,sizeof local,"%s%s%s",root,root[strlen(root)-1]=='/'?"":"/",canonical+6);if(n<=0||(size_t)n>=sizeof local)return false;
 int flags=O_RDONLY|O_NONBLOCK;
#ifdef O_NOFOLLOW
 flags|=O_NOFOLLOW;
#endif
 int fd=open(local,flags);if(fd<0)return false;struct stat st;if(fstat(fd,&st)||!S_ISREG(st.st_mode)||st.st_size<0x4000+FOOTER_SIZE+128||st.st_size>SHORTCUT_MAX){close(fd);return false;}
 FILE*f=fdopen(fd,"rb");if(!f){close(fd);return false;}
 unsigned char footer[FOOTER_SIZE],block[8192];bool ok=!fseeko(f,st.st_size-FOOTER_SIZE,SEEK_SET)&&fread(footer,1,sizeof footer,f)==sizeof footer&&footer_read(footer,id,out)&&!fseeko(f,0,SEEK_SET);
 PlzSha256 h;plz_sha256_init(&h);uint32_t table[256];crc_table(table);uint32_t crc=UINT32_MAX;size_t left=(size_t)st.st_size,offset=0;
 while(ok&&left){size_t take=left<sizeof block?left:sizeof block;ok=fread(block,1,take,f)==take;if(!ok)break;
  plz_sha256_update(&h,block,take);size_t crc_left=(size_t)st.st_size-4>offset?(size_t)st.st_size-4-offset:0;if(crc_left>take)crc_left=take;crc=crc_update(crc,table,block,crc_left);offset+=take;left-=take;}
 if(ok)ok=fgetc(f)==EOF&&!ferror(f)&&~crc==le32(footer+FOOTER_SIZE-4);
 struct stat after;if(ok)ok=!fstat(fd,&after)&&after.st_size==st.st_size&&after.st_mtime==st.st_mtime;
 if(fclose(f))ok=false;
 if(ok){plz_sha256_final(&h,out->digest);strcpy(out->path,canonical);}else memset(out,0,sizeof*out);
 return ok;
}
PlzBreRunResult plz_brerun_shortcut_inspect(PlzSession*s,const char*path,PlzBreRunShortcut*out){
 if(!out)return PLZ_BR_INVALID_SHORTCUT;
 memset(out,0,sizeof*out);
 if(!s||plz_session_scan_scope(s)==PLZ_SCAN_SCOPE_RECOVERY)return PLZ_BR_NOT_FRESH;
 const PlzEntry*e=plz_entry_find(plz_session_library(s),path);if(!plz_brerun_shortcut_candidate(e))return PLZ_BR_INVALID_SHORTCUT;
 char canonical[PLZ_BR_SHORTCUT_PATH_CAP];if(!plz_session_homebrew_path(s,e->path,canonical,sizeof canonical))return PLZ_BR_NOT_FRESH;
 return inspect_file(plz_session_sd_root(s),canonical,out)?PLZ_BR_OK:PLZ_BR_INVALID_SHORTCUT;
}
const char*plz_brerun_result_text(PlzBreRunResult r){static const char*names[]={"Link ready","No shortcut linked","Refresh source or shortcut first","Not eligible game inventory","Invalid or unsupported BreRun shortcut","Source or shortcut changed - reconfirm link","Shortcut is already linked to another game","Link limit reached","Not enough memory","Cancelled"};return(unsigned)r<sizeof names/sizeof names[0]?names[r]:"Unavailable";}
size_t plz_brerun_candidate_count(PlzSession*s){PlzLibrary*l=plz_session_library(s);size_t n=0;for(size_t i=0;i<plz_entry_count(l);i++)if(plz_brerun_shortcut_candidate(plz_entry_at(l,i)))n++;return n;}
const PlzEntry*plz_brerun_candidate_at(PlzSession*s,size_t row){PlzLibrary*l=plz_session_library(s);for(size_t i=0;i<plz_entry_count(l);i++){const PlzEntry*e=plz_entry_at(l,i);if(plz_brerun_shortcut_candidate(e)){if(!row)return e;row--;}}return NULL;}
static bool inventory_shape(const char*p){if(!p||strncmp(p,"sdmc:/",6)||strlen(p)>=PLZ_PATH_CAP||!plz_inventory_path_allowed(p))return false;
 const char*s=p+6,*part=s;for(;;s++){unsigned char c=(unsigned char)*s;if(!c||c=='/'){size_t n=(size_t)(s-part);if(!n||(n==1&&part[0]=='.')||(n==2&&part[0]=='.'&&part[1]=='.')||part[n-1]==' '||part[n-1]=='.')return false;if(!c)break;part=s+1;}else if(c<32||c==127||c=='\\'||c==':'||c=='"'||c=='*'||c=='?'||c=='<'||c=='>'||c=='|')return false;}
 size_t n=strlen(p);if(plz_nup_candidate_path(p))return true;if(n<4)return false;const char*x=p+n-4;return !strcasecmp(x,".nsp")||!strcasecmp(x,".nsz")||!strcasecmp(x,".xci");
}
static PlzBreRunResult source(PlzSession*s,const char*path,const PlzEntry**out){
 if(!s||plz_session_scan_scope(s)==PLZ_SCAN_SCOPE_RECOVERY)return PLZ_BR_NOT_FRESH;
 if(!inventory_shape(path))return PLZ_BR_INVALID_SOURCE;
 PlzLibrary*l=plz_session_library(s);const PlzEntry*e=plz_entry_find(l,path);if(!e||(e->kind!=PLZ_NUP_INVENTORY&&e->kind!=PLZ_ARCHIVE_INVENTORY)||e->content_only||e->hidden)return PLZ_BR_INVALID_SOURCE;
 for(size_t i=0;i<plz_entry_count(l);i++)if(plz_entry_at(l,i)==e){if(!plz_session_index_fresh(s,i)||(e->kind==PLZ_NUP_INVENTORY&&!plz_session_index_metadata_fresh(s,i)))return PLZ_BR_NOT_FRESH;*out=e;return PLZ_BR_OK;}
 return PLZ_BR_NOT_FRESH;
}
PlzBreRunAssociations*plz_brerun_associations_new(void){return calloc(1,sizeof(PlzBreRunAssociations));}
void plz_brerun_associations_free(PlzBreRunAssociations*a){if(a){free(a->links);free(a);}}
static size_t index_for(const PlzBreRunAssociations*a,const char*inventory){if(a&&inventory)for(size_t i=0;i<a->n;i++)if(!strcmp(a->links[i].inventory,inventory))return i;return SIZE_MAX;}
static bool reserve(PlzBreRunAssociations*a,size_t n){if(n<=a->cap)return true;if(n>PLZ_BR_ASSOC_MAX)return false;size_t cap=a->cap?a->cap*2:8;if(cap<n)cap=n;if(cap>PLZ_BR_ASSOC_MAX)cap=PLZ_BR_ASSOC_MAX;Link*p=realloc(a->links,cap*sizeof*p);if(!p)return false;a->links=p;a->cap=cap;return true;}
static bool same(const PlzBreRunShortcut*a,const PlzBreRunShortcut*b){return !strncmp(a->path,b->path,sizeof a->path)&&!strncmp(a->id,b->id,sizeof a->id)&&!strncmp(a->revision,b->revision,sizeof a->revision)&&!strncmp(a->title_id,b->title_id,sizeof a->title_id)&&!memcmp(a->digest,b->digest,sizeof a->digest);}
PlzBreRunResult plz_brerun_association_set(PlzBreRunAssociations*a,PlzSession*s,const char*inventory,const PlzBreRunShortcut*selected,bool confirmed){
 if(!confirmed)return PLZ_BR_CANCELLED;
 if(!a||!selected||strnlen(selected->path,sizeof selected->path)>=sizeof selected->path)return PLZ_BR_INVALID_SHORTCUT;
 const PlzEntry*e=NULL;PlzBreRunResult r=source(s,inventory,&e);if(r!=PLZ_BR_OK)return r;
 PlzBreRunShortcut actual;r=plz_brerun_shortcut_inspect(s,selected->path,&actual);if(r!=PLZ_BR_OK)return r;if(!same(selected,&actual))return PLZ_BR_CHANGED;
 size_t i=index_for(a,e->path);for(size_t j=0;j<a->n;j++)if(j!=i&&!strcmp(a->links[j].shortcut.path,actual.path))return PLZ_BR_CONFLICT;
 if(i==SIZE_MAX){if(a->n==PLZ_BR_ASSOC_MAX)return PLZ_BR_LIMIT;if(!reserve(a,a->n+1))return PLZ_BR_NO_MEMORY;i=a->n++;}
 Link*link=&a->links[i];strcpy(link->inventory,e->path);strcpy(link->source_name,e->name);strcpy(link->source_publisher,e->publisher);strcpy(link->source_version,e->version);link->kind=e->kind;link->platform=e->platform;link->shortcut=actual;return PLZ_BR_OK;
}
bool plz_brerun_association_remove(PlzBreRunAssociations*a,const char*inventory){size_t i=index_for(a,inventory);if(i==SIZE_MAX)return false;a->links[i]=a->links[--a->n];return true;}
const PlzBreRunShortcut*plz_brerun_association_lookup(const PlzBreRunAssociations*a,const char*inventory){size_t i=index_for(a,inventory);return i==SIZE_MAX?NULL:&a->links[i].shortcut;}
PlzBreRunResult plz_brerun_association_check(const PlzBreRunAssociations*a,PlzSession*s,const char*inventory,PlzBreRunShortcut*out){
 if(out)memset(out,0,sizeof*out);
 size_t i=index_for(a,inventory);if(i==SIZE_MAX)return PLZ_BR_UNLINKED;const Link*link=&a->links[i];const PlzBreRunShortcut*bound=&link->shortcut;
 const PlzEntry*e=NULL;PlzBreRunResult r=source(s,inventory,&e);if(r!=PLZ_BR_OK)return r;
 if(e->kind!=link->kind||e->platform!=link->platform||strcmp(e->name,link->source_name)||strcmp(e->publisher,link->source_publisher)||strcmp(e->version,link->source_version))return PLZ_BR_CHANGED;
 PlzBreRunShortcut current;r=plz_brerun_shortcut_inspect(s,bound->path,&current);if(r!=PLZ_BR_OK)return r;if(!same(bound,&current))return PLZ_BR_CHANGED;if(out)*out=current;return PLZ_BR_OK;
}
PlzBreRunResult plz_brerun_association_launch(const PlzBreRunAssociations*a,PlzSession*s,const char*inventory,const PlzLoader*loader,PlzLaunchResult*out){
 if(!out)return PLZ_BR_INVALID_SOURCE;
 *out=PLZ_LAUNCH_NOT_HOME_BREW;PlzBreRunShortcut current;PlzBreRunResult r=plz_brerun_association_check(a,s,inventory,&current);if(r!=PLZ_BR_OK)return r;
 /* Existing loader does its own immediate path/header revalidation and
    receives ONLY the ordinary generated NRO's quoted executable path. */
 *out=plz_launch_homebrew(s,current.path,loader);return *out==PLZ_LAUNCH_NOT_HOME_BREW?PLZ_BR_NOT_FRESH:PLZ_BR_OK;
}
/* Versioned independent Plaza-owned metadata file. Never opens a game or save. */
typedef struct{FILE*f;uint32_t crc,table[256];bool ok;} Codec;
static void bytes(Codec*c,void*p,size_t n,bool write){if(!c->ok)return;if((write?fwrite(p,1,n,c->f):fread(p,1,n,c->f))!=n){c->ok=false;return;}c->crc=crc_update(c->crc,c->table,p,n);}
static void put32(Codec*c,uint32_t v){unsigned char b[4];for(unsigned i=0;i<4;i++)b[i]=(unsigned char)(v>>(i*8));bytes(c,b,4,true);}
static uint32_t get32(Codec*c){unsigned char b[4]={0};bytes(c,b,4,false);return le32(b);}
static void putstr(Codec*c,const char*s){size_t n=strlen(s);put32(c,(uint32_t)n);bytes(c,(void*)s,n,true);}
static bool getstr(Codec*c,char*out,size_t cap,bool optional){uint32_t n=get32(c);if(!c->ok||n>=cap||(!n&&!optional))return false;bytes(c,out,n,false);if(!c->ok||memchr(out,0,n))return false;out[n]=0;return clean((const unsigned char*)out,n+1,optional);}
static bool encode(FILE*f,const PlzBreRunAssociations*a){Codec c={.f=f,.crc=UINT32_MAX,.ok=true};crc_table(c.table);char magic[]="PLZBRL01";bytes(&c,magic,8,true);put32(&c,1);put32(&c,(uint32_t)a->n);
 for(size_t i=0;i<a->n;i++){const Link*l=&a->links[i];const PlzBreRunShortcut*s=&l->shortcut;putstr(&c,l->inventory);putstr(&c,l->source_name);putstr(&c,l->source_publisher);putstr(&c,l->source_version);put32(&c,l->kind);put32(&c,l->platform);putstr(&c,s->path);putstr(&c,s->id);putstr(&c,s->revision);putstr(&c,s->title_id);putstr(&c,s->title);putstr(&c,s->version);put32(&c,s->platform);bytes(&c,(void*)s->digest,sizeof s->digest,true);}
 uint32_t crc=~c.crc;unsigned char b[4];for(unsigned i=0;i<4;i++)b[i]=(unsigned char)(crc>>(i*8));return c.ok&&fwrite(b,1,4,f)==4;
}
static PlzConfigResult decode(const char*path,PlzBreRunAssociations*a){struct stat st;if(plz_config_stat(path,&st))return errno==ENOENT?PLZ_CONFIG_MISSING:PLZ_CONFIG_IO;if(!S_ISREG(st.st_mode)||st.st_size<20||st.st_size>CFG_MAX)return PLZ_CONFIG_INVALID;
 FILE*f=fopen(path,"rb");if(!f)return PLZ_CONFIG_IO;Codec c={.f=f,.crc=UINT32_MAX,.ok=true};crc_table(c.table);char magic[8];bytes(&c,magic,8,false);uint32_t version=get32(&c),n=get32(&c);PlzConfigResult r=PLZ_CONFIG_INVALID;if(!c.ok||memcmp(magic,"PLZBRL01",8)||version!=1||n>PLZ_BR_ASSOC_MAX)goto done;if(!reserve(a,n)){r=PLZ_CONFIG_NO_MEMORY;goto done;}
 for(uint32_t i=0;i<n;i++){Link l={0};PlzBreRunShortcut*s=&l.shortcut;char id[33];if(!getstr(&c,l.inventory,sizeof l.inventory,false)||!inventory_shape(l.inventory)||!getstr(&c,l.source_name,sizeof l.source_name,false)||!getstr(&c,l.source_publisher,sizeof l.source_publisher,true)||!getstr(&c,l.source_version,sizeof l.source_version,true))goto done;l.kind=(PlzEntryKind)get32(&c);l.platform=(PlzGamePlatform)get32(&c);if(!c.ok||(l.kind!=PLZ_NUP_INVENTORY&&l.kind!=PLZ_ARCHIVE_INVENTORY)||(unsigned)l.platform>PLZ_PLATFORM_SWITCH2||!getstr(&c,s->path,sizeof s->path,false)||!shortcut_path(s->path,id)||!getstr(&c,s->id,sizeof s->id,false)||strcmp(s->id,id)||!getstr(&c,s->revision,sizeof s->revision,false)||!hex(s->revision,32)||!getstr(&c,s->title_id,sizeof s->title_id,false)||!hex(s->title_id,16)||!getstr(&c,s->title,sizeof s->title,false)||!getstr(&c,s->version,sizeof s->version,true))goto done;s->platform=get32(&c);bytes(&c,s->digest,sizeof s->digest,false);if(!c.ok||s->platform<1||s->platform>3)goto done;
  for(size_t j=0;j<a->n;j++)if(!strcmp(a->links[j].inventory,l.inventory)||!strcmp(a->links[j].shortcut.path,s->path))goto done;
  a->links[a->n++]=l;}
 {unsigned char b[4];if(c.ok&&fread(b,1,4,f)==4&&le32(b)==~c.crc&&fgetc(f)==EOF&&!ferror(f))r=PLZ_CONFIG_OK;}
 done:if(fclose(f)&&r==PLZ_CONFIG_OK)r=PLZ_CONFIG_IO;return r;
}
static bool file_path(char*out,const char*d,const char*name){if(!d||!*d||strlen(d)>=CFG_PATH_CAP)return false;
#ifdef __SWITCH__
 if(strcmp(d,"sdmc:/switch/Plaza-NX2/config"))return false;
#endif
 struct stat st;if(plz_config_stat(d,&st)||!S_ISDIR(st.st_mode))return false;int n=snprintf(out,CFG_PATH_CAP,"%s/%s",d,name);return n>0&&(unsigned)n<CFG_PATH_CAP;}
static PlzReplaceState validate(const char*p){PlzBreRunAssociations*a=plz_brerun_associations_new();if(!a)return PLZ_REPLACE_IO;PlzConfigResult r=decode(p,a);plz_brerun_associations_free(a);return r==PLZ_CONFIG_OK?PLZ_REPLACE_VALID:r==PLZ_CONFIG_MISSING?PLZ_REPLACE_MISSING:r==PLZ_CONFIG_INVALID?PLZ_REPLACE_INVALID:PLZ_REPLACE_IO;}
static PlzConfigResult load_one(PlzBreRunAssociations*a,const char*p){PlzBreRunAssociations*next=plz_brerun_associations_new();if(!next)return PLZ_CONFIG_NO_MEMORY;PlzConfigResult r=decode(p,next);if(r==PLZ_CONFIG_OK){free(a->links);*a=*next;free(next);}else plz_brerun_associations_free(next);return r;}
PlzConfigResult plz_brerun_associations_load(PlzBreRunAssociations*a,const char*d){char p[CFG_PATH_CAP],b[CFG_PATH_CAP],t[CFG_PATH_CAP];if(!a||!file_path(p,d,PLZ_BR_ASSOC_FILE)||!file_path(b,d,PLZ_BR_ASSOC_FILE ".bak")||!file_path(t,d,PLZ_BR_ASSOC_FILE ".tmp"))return PLZ_CONFIG_IO;PlzConfigResult r=load_one(a,p);if(r!=PLZ_CONFIG_MISSING&&r!=PLZ_CONFIG_INVALID)return r;PlzConfigResult backup=load_one(a,b);if(backup==PLZ_CONFIG_OK)return PLZ_CONFIG_BACKUP;if(r==PLZ_CONFIG_MISSING&&backup==PLZ_CONFIG_MISSING&&load_one(a,t)==PLZ_CONFIG_OK)return PLZ_CONFIG_BACKUP;return backup==PLZ_CONFIG_MISSING?r:backup;}
PlzConfigResult plz_brerun_associations_save(const PlzBreRunAssociations*a,const char*d){char p[CFG_PATH_CAP],b[CFG_PATH_CAP],t[CFG_PATH_CAP],q[CFG_PATH_CAP];if(!a||!file_path(p,d,PLZ_BR_ASSOC_FILE)||!file_path(b,d,PLZ_BR_ASSOC_FILE ".bak")||!file_path(t,d,PLZ_BR_ASSOC_FILE ".tmp")||!file_path(q,d,PLZ_BR_ASSOC_FILE ".corrupt"))return PLZ_CONFIG_IO;PlzReplaceState prep=plz_config_prepare(d,p,b,t,q,validate);if(prep!=PLZ_REPLACE_VALID)return prep==PLZ_REPLACE_INVALID?PLZ_CONFIG_INVALID:PLZ_CONFIG_IO;FILE*f=fopen(t,"wbx");if(!f)return PLZ_CONFIG_IO;bool ok=encode(f,a);if(ok&&fflush(f))ok=false;if(ok&&fsync(fileno(f)))ok=false;if(fclose(f))ok=false;if(!ok){remove(t);return PLZ_CONFIG_IO;}return plz_config_commit(d,p,b,t,q,validate)?PLZ_CONFIG_OK:PLZ_CONFIG_IO;}
