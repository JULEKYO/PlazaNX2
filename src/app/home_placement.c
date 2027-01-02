/* SPDX-License-Identifier: ISC
 * Virtual placement metadata only: never opens, moves or deletes app paths. */
#define _POSIX_C_SOURCE 200809L
#include "home_placement.h"
#include "../core/config_replace.h"
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#define HASH_CAP 16384u
#define PATH_MAX_FILE 2048u
#define FILE_MAX (64u*1024u*1024u)
typedef enum {REC_EMPTY,REC_APP,REC_FOLDER,REC_VIRTUAL} RecKind;
typedef struct {size_t slot;RecKind kind;uint32_t folder;char*path;} Record;
typedef struct {PlzHomeMode mode;Record*records;size_t n,cap;} StyleMap;
struct PlzHomePlacement {StyleMap maps[PLZ_STYLE_COUNT],undo[PLZ_STYLE_COUNT];bool undo_valid[PLZ_STYLE_COUNT];};
typedef struct {RecKind kind;uint32_t folder;const char*path;} Identity;
static bool style_ok(PlzStyle s){return(unsigned)s<PLZ_STYLE_COUNT;}
static bool home_ok(const PlzLibraryView*v,const PlzLibrary*l){return v&&l&&v->kind==PLZ_VIEW_HOME&&v->count<=PLZ_VIEW_MAX&&v->count<=PLZ_HOME_SLOT_MAX;}
static Identity identity(const PlzLibraryView*v,const PlzLibrary*l,size_t row){const PlzFolder*f=plz_library_view_folder(v,l,row);const PlzEntry*e=plz_library_view_entry(v,l,row);const PlzVirtualApp*app=plz_library_view_virtual(v,row);return app?(Identity){REC_VIRTUAL,app->id,NULL}:f?(Identity){REC_FOLDER,f->id,NULL}:e?(Identity){REC_APP,0,e->path}:(Identity){0};}
static Identity record_id(const Record*r){return(Identity){r->kind,r->folder,r->path};}
static bool id_equal(Identity a,Identity b){return a.kind==b.kind&&(a.kind==REC_EMPTY||((a.kind==REC_FOLDER||a.kind==REC_VIRTUAL)?a.folder==b.folder:a.path&&b.path&&!strcmp(a.path,b.path)));}
static uint64_t id_hash(Identity a){uint64_t h=UINT64_C(1469598103934665603);h=(h^(unsigned)a.kind)*UINT64_C(1099511628211);if(a.kind==REC_FOLDER||a.kind==REC_VIRTUAL){for(unsigned i=0;i<4;i++)h=(h^(a.folder>>(8*i)&255u))*UINT64_C(1099511628211);}else if(a.kind==REC_APP&&a.path){for(const unsigned char*p=(const unsigned char*)a.path;*p;p++)h=(h^*p)*UINT64_C(1099511628211);}return h;}
static void record_free(Record*r){free(r->path);memset(r,0,sizeof*r);}
static void map_free(StyleMap*m){for(size_t i=0;i<m->n;i++)record_free(&m->records[i]);free(m->records);memset(m,0,sizeof*m);}
static bool reserve(StyleMap*m,size_t n){if(n<=m->cap)return true;if(n>PLZ_HOME_SLOT_MAX)return false;size_t cap=m->cap?m->cap*2:16;if(cap<n)cap=n;if(cap>PLZ_HOME_SLOT_MAX)cap=PLZ_HOME_SLOT_MAX;Record*r=realloc(m->records,cap*sizeof*r);if(!r)return false;m->records=r;m->cap=cap;return true;}
static bool make_record(Record*r,size_t slot,Identity id){*r=(Record){slot,id.kind,id.folder,NULL};if(id.kind==REC_APP){if(!id.path||!*id.path||strlen(id.path)>=PLZ_PATH_CAP)return false;r->path=strdup(id.path);if(!r->path)return false;}return true;}
static bool append(StyleMap*m,size_t slot,Identity id){if(m->n>=PLZ_HOME_SLOT_MAX||!reserve(m,m->n+1))return false;Record r;if(!make_record(&r,slot,id))return false;m->records[m->n++]=r;return true;}
static bool clone(StyleMap*out,const StyleMap*src){memset(out,0,sizeof*out);out->mode=src->mode;if(!reserve(out,src->n))return false;for(size_t i=0;i<src->n;i++)if(!append(out,src->records[i].slot,record_id(&src->records[i]))){map_free(out);return false;}return true;}
static bool commit(PlzHomePlacement*p,PlzStyle s,StyleMap*next){map_free(&p->undo[s]);p->undo[s]=p->maps[s];p->undo_valid[s]=true;p->maps[s]=*next;memset(next,0,sizeof*next);return true;}
PlzHomePlacement*plz_home_placement_new(void){return calloc(1,sizeof(PlzHomePlacement));}
void plz_home_placement_free(PlzHomePlacement*p){if(!p)return;for(unsigned i=0;i<PLZ_STYLE_COUNT;i++){map_free(&p->maps[i]);map_free(&p->undo[i]);}free(p);}
PlzHomeMode plz_home_placement_mode(const PlzHomePlacement*p,PlzStyle s){return p&&style_ok(s)?p->maps[s].mode:PLZ_HOME_AUTOMATIC;}
static bool folder_alive(const PlzLibrary*l,uint32_t id){if(plz_library_view_is_auto_folder(id))return true;for(size_t i=0;i<plz_folder_count(l);i++)if(plz_folder_at(l,i)->id==id)return true;return false;}
static size_t hash_find(const size_t*table,const PlzLibraryView*v,const PlzLibrary*l,Identity id){if(id.kind==REC_EMPTY)return SIZE_MAX;size_t at=(size_t)id_hash(id)&(HASH_CAP-1u);for(size_t n=0;n<HASH_CAP;n++,at=(at+1)&(HASH_CAP-1u)){size_t row=table[at];if(row==SIZE_MAX)return SIZE_MAX;if(id_equal(id,identity(v,l,row)))return row;}return SIZE_MAX;}
static bool build_map(StyleMap*m,const PlzLibraryView*v,const PlzLibrary*l,size_t*rows,size_t*count,bool*changed,bool reconcile){
 if(changed)*changed=false;
 for(size_t i=0;i<PLZ_HOME_SLOT_MAX;i++)rows[i]=SIZE_MAX;
 if(m->mode==PLZ_HOME_AUTOMATIC){for(size_t i=0;i<v->count;i++)rows[i]=i;*count=v->count;return true;}
 size_t*table=malloc(HASH_CAP*sizeof*table);if(!table)return false;
 for(size_t i=0;i<HASH_CAP;i++)table[i]=SIZE_MAX;
 for(size_t row=0;row<v->count;row++){Identity id=identity(v,l,row);if(id.kind==REC_EMPTY){free(table);return false;}size_t at=(size_t)id_hash(id)&(HASH_CAP-1u);while(table[at]!=SIZE_MAX)at=(at+1)&(HASH_CAP-1u);table[at]=row;}
 bool reserved[PLZ_HOME_SLOT_MAX]={0},used[PLZ_VIEW_MAX]={0};size_t extent=0;
 for(size_t i=0;i<m->n;i++){Record*r=&m->records[i];reserved[r->slot]=true;if(r->slot+1>extent)extent=r->slot+1;
  if(r->kind==REC_FOLDER&&!folder_alive(l,r->folder)&&reconcile){r->kind=REC_EMPTY;r->folder=0;if(changed)*changed=true;}
  size_t row=hash_find(table,v,l,record_id(r));if(row!=SIZE_MAX&&!used[row]){rows[r->slot]=row;used[row]=true;}
 }
 size_t next=m->mode==PLZ_HOME_MANUAL?extent:0,first=0;
 for(size_t row=0;row<v->count;row++)if(!used[row]){
  while(next<PLZ_HOME_SLOT_MAX&&(reserved[next]||rows[next]!=SIZE_MAX))next++;
  size_t slot=next;
  if(slot==PLZ_HOME_SLOT_MAX){while(first<PLZ_HOME_SLOT_MAX&&(reserved[first]||rows[first]!=SIZE_MAX))first++;slot=first;}
  if(slot==PLZ_HOME_SLOT_MAX){/* Extreme occupancy: use reserved dormant/holes only as display overflow. */
   first=0;while(first<PLZ_HOME_SLOT_MAX&&rows[first]!=SIZE_MAX)first++;slot=first;if(slot==PLZ_HOME_SLOT_MAX){free(table);return false;}
  }
  rows[slot]=row;used[row]=true;if(slot+1>extent)extent=slot+1;
  if(m->mode==PLZ_HOME_MANUAL&&reconcile&&!reserved[slot]){if(!append(m,slot,identity(v,l,row))){free(table);return false;}reserved[slot]=true;if(changed)*changed=true;}
  if(slot==next)next++;
 }
 free(table);*count=extent;return true;
}
bool plz_home_placement_build(PlzHomePlacement*p,PlzStyle s,const PlzLibraryView*v,const PlzLibrary*l,size_t rows[PLZ_HOME_SLOT_MAX],size_t*count,bool*changed){if(!p||!style_ok(s)||!home_ok(v,l)||!rows||!count)return false;return build_map(&p->maps[s],v,l,rows,count,changed,true);}
PlzResult plz_home_placement_set_mode(PlzHomePlacement*p,PlzStyle s,PlzHomeMode mode,const PlzLibraryView*v,const PlzLibrary*l){
 if(!p||!style_ok(s)||!home_ok(v,l)||(unsigned)mode>=PLZ_HOME_MODE_COUNT)return PLZ_INVALID;
 StyleMap*current=&p->maps[s];if(current->mode==mode)return PLZ_OK;
 StyleMap next;if(!clone(&next,current))return PLZ_NO_MEMORY;
 if(mode==PLZ_HOME_MANUAL){
  size_t*rows=malloc(PLZ_HOME_SLOT_MAX*sizeof*rows);size_t count=0;if(!rows){map_free(&next);return PLZ_NO_MEMORY;}
  if(current->mode==PLZ_HOME_HYBRID){
   /* Freeze the currently displayed automatic fill when entering Manual. */
   if(!build_map(&next,v,l,rows,&count,NULL,false)){free(rows);map_free(&next);return PLZ_NO_MEMORY;}
   bool occupied[PLZ_HOME_SLOT_MAX]={0};for(size_t i=0;i<next.n;i++)occupied[next.records[i].slot]=true;
   for(size_t i=0;i<count;i++)if(rows[i]!=SIZE_MAX&&!occupied[i]&&!append(&next,i,identity(v,l,rows[i]))){free(rows);map_free(&next);return PLZ_NO_MEMORY;}
  }
  next.mode=mode;if(!build_map(&next,v,l,rows,&count,NULL,true)){free(rows);map_free(&next);return PLZ_NO_MEMORY;}free(rows);
 }else next.mode=mode;
 commit(p,s,&next);return PLZ_OK;
}
static void erase(StyleMap*m,size_t n){record_free(&m->records[n]);m->records[n]=m->records[--m->n];}
static void remove_matching(StyleMap*m,size_t a,size_t b,Identity x,Identity y){for(size_t i=0;i<m->n;){Record*r=&m->records[i];if(r->slot==a||r->slot==b||(x.kind!=REC_EMPTY&&id_equal(record_id(r),x))||(y.kind!=REC_EMPTY&&id_equal(record_id(r),y)))erase(m,i);else i++;}}
static PlzResult move_impl(PlzHomePlacement*p,PlzStyle s,const PlzLibraryView*v,const PlzLibrary*l,size_t from,size_t to,bool direct){
 if(!p||!style_ok(s)||!home_ok(v,l)||from>=PLZ_HOME_SLOT_MAX||to>=PLZ_HOME_SLOT_MAX||(!direct&&p->maps[s].mode==PLZ_HOME_AUTOMATIC))return PLZ_INVALID;
 size_t*rows=malloc(PLZ_HOME_SLOT_MAX*sizeof*rows);if(!rows)return PLZ_NO_MEMORY;size_t count=0;StyleMap next={0};
 if(p->maps[s].mode==PLZ_HOME_AUTOMATIC){
  /* Direct home drag starts from the actual automatic order, not dormant
     historical manual positions. One commit preserves the original mode/map
     in Undo. No mode or placement change before confirmed drop. */
  next.mode=PLZ_HOME_MANUAL;
  for(size_t i=0;i<v->count;i++)if(!append(&next,i,identity(v,l,i))){free(rows);map_free(&next);return PLZ_NO_MEMORY;}
 }else if(!clone(&next,&p->maps[s])){free(rows);return PLZ_NO_MEMORY;}
 if(!build_map(&next,v,l,rows,&count,NULL,true)){free(rows);map_free(&next);return PLZ_NO_MEMORY;}
 if(from>=count||rows[from]==SIZE_MAX){free(rows);map_free(&next);return PLZ_NOT_FOUND;}
 if(from==to){free(rows);map_free(&next);return PLZ_OK;}
 Identity a=identity(v,l,rows[from]),b=rows[to]==SIZE_MAX?(Identity){0}:identity(v,l,rows[to]);
 /* At a completely reserved maximum, an automatic overflow row can be
    displayed over a dormant slot. Never erase that unseen identity when
    editing; require the user to free a slot or reset first. */
 for(size_t i=0;i<next.n;i++){const Record*r=&next.records[i];if(r->kind==REC_EMPTY)continue;
  if((r->slot==from&&!id_equal(record_id(r),a))||(r->slot==to&&b.kind!=REC_EMPTY&&!id_equal(record_id(r),b))){free(rows);map_free(&next);return PLZ_LIMIT;}}
 /* A dormant identity at an apparently empty destination is relocated to the
    vacated source, preserving its future position instead of deleting it. */
 if(b.kind==REC_EMPTY)for(size_t i=0;i<next.n;i++)if(next.records[i].slot==to&&next.records[i].kind!=REC_EMPTY){b=record_id(&next.records[i]);break;}
 Record ra,rb;if(!make_record(&ra,to,a)){free(rows);map_free(&next);return PLZ_NO_MEMORY;}if(!make_record(&rb,from,b)){record_free(&ra);free(rows);map_free(&next);return PLZ_NO_MEMORY;}
 remove_matching(&next,from,to,record_id(&ra),record_id(&rb));
 if(!reserve(&next,next.n+2)){record_free(&ra);record_free(&rb);free(rows);map_free(&next);return PLZ_LIMIT;}
 next.records[next.n++]=ra;next.records[next.n++]=rb;free(rows);commit(p,s,&next);return PLZ_OK;
}
PlzResult plz_home_placement_move(PlzHomePlacement*p,PlzStyle s,const PlzLibraryView*v,const PlzLibrary*l,size_t from,size_t to){return move_impl(p,s,v,l,from,to,false);}
PlzResult plz_home_placement_move_direct(PlzHomePlacement*p,PlzStyle s,const PlzLibraryView*v,const PlzLibrary*l,size_t from,size_t to){return move_impl(p,s,v,l,from,to,true);}
bool plz_home_placement_can_undo(const PlzHomePlacement*p,PlzStyle s){return p&&style_ok(s)&&p->undo_valid[s];}
bool plz_home_placement_undo(PlzHomePlacement*p,PlzStyle s){if(!plz_home_placement_can_undo(p,s))return false;map_free(&p->maps[s]);p->maps[s]=p->undo[s];memset(&p->undo[s],0,sizeof p->undo[s]);p->undo_valid[s]=false;return true;}
PlzResult plz_home_placement_reset(PlzHomePlacement*p,PlzStyle s){if(!p||!style_ok(s))return PLZ_INVALID;StyleMap next={0};commit(p,s,&next);return PLZ_OK;}
/* Versioned, CRC-protected explicit integer/bytes codec. No serialized pointers. */
typedef struct {FILE*f;uint32_t crc;bool ok;} Codec;
static uint32_t crc_byte(uint32_t c,unsigned char b){c^=b;for(unsigned i=0;i<8;i++)c=(c>>1)^((0u-(c&1u))&0xedb88320u);return c;}
static void transfer(Codec*c,void*p,size_t n,bool write){if(!c->ok)return;if((write?fwrite(p,1,n,c->f):fread(p,1,n,c->f))!=n){c->ok=false;return;}for(size_t i=0;i<n;i++)c->crc=crc_byte(c->crc,((unsigned char*)p)[i]);}
static void put32(Codec*c,uint32_t v){unsigned char b[4];for(unsigned i=0;i<4;i++)b[i]=(unsigned char)(v>>(i*8));transfer(c,b,4,true);}
static uint32_t get32(Codec*c){unsigned char b[4]={0};transfer(c,b,4,false);return(uint32_t)b[0]|((uint32_t)b[1]<<8)|((uint32_t)b[2]<<16)|((uint32_t)b[3]<<24);}
static bool valid_path_id(const char*s,size_t n){if(!n||n>=PLZ_PATH_CAP||memchr(s,0,n))return false;for(size_t i=0;i<n;i++)if((unsigned char)s[i]<32||(unsigned char)s[i]==127)return false;return true;}
static bool write_codec(FILE*f,const PlzHomePlacement*p){Codec c={f,UINT32_MAX,true};uint32_t version=1;for(unsigned x=0;x<PLZ_STYLE_COUNT;x++)for(size_t j=0;j<p->maps[x].n;j++)if(p->maps[x].records[j].kind==REC_VIRTUAL)version=2;char magic[]="PLZHOM01";if(version==2)magic[7]='2';transfer(&c,magic,8,true);put32(&c,version);put32(&c,PLZ_STYLE_COUNT);for(unsigned s=0;s<PLZ_STYLE_COUNT;s++){const StyleMap*m=&p->maps[s];put32(&c,m->mode);put32(&c,(uint32_t)m->n);for(size_t i=0;i<m->n;i++){const Record*r=&m->records[i];put32(&c,(uint32_t)r->slot);put32(&c,r->kind);put32(&c,r->folder);uint32_t n=r->path?(uint32_t)strlen(r->path):0;put32(&c,n);if(n)transfer(&c,r->path,n,true);}}uint32_t crc=~c.crc;unsigned char b[4];for(unsigned i=0;i<4;i++)b[i]=(unsigned char)(crc>>(i*8));return c.ok&&fwrite(b,1,4,f)==4;}
static PlzConfigResult decode_file(const char*path,PlzHomePlacement*out){
 struct stat st;if(plz_config_stat(path,&st))return errno==ENOENT?PLZ_CONFIG_MISSING:PLZ_CONFIG_IO;if(!S_ISREG(st.st_mode)||st.st_size<16||st.st_size>FILE_MAX)return PLZ_CONFIG_INVALID;
 FILE*f=fopen(path,"rb");if(!f)return PLZ_CONFIG_IO;Codec c={f,UINT32_MAX,true};char magic[8];transfer(&c,magic,8,false);PlzConfigResult result=PLZ_CONFIG_INVALID;
 uint32_t version=get32(&c);if(!c.ok||(version!=1&&version!=2)||memcmp(magic,version==1?"PLZHOM01":"PLZHOM02",8)||get32(&c)!=PLZ_STYLE_COUNT)goto done;
 for(unsigned s=0;s<PLZ_STYLE_COUNT;s++){
  StyleMap*m=&out->maps[s];uint32_t mode=get32(&c),n=get32(&c);if(!c.ok||mode>=PLZ_HOME_MODE_COUNT||n>PLZ_HOME_SLOT_MAX)goto done;m->mode=(PlzHomeMode)mode;
  if(!reserve(m,n)){result=PLZ_CONFIG_NO_MEMORY;goto done;}
  bool slots[PLZ_HOME_SLOT_MAX]={0};size_t*table=malloc(HASH_CAP*sizeof*table);if(!table){result=PLZ_CONFIG_NO_MEMORY;goto done;}for(size_t j=0;j<HASH_CAP;j++)table[j]=SIZE_MAX;
  bool valid=true;for(uint32_t i=0;i<n;i++){uint32_t slot=get32(&c),kind=get32(&c),folder=get32(&c),len=get32(&c);char text[PLZ_PATH_CAP];
   if(!c.ok||slot>=PLZ_HOME_SLOT_MAX||slots[slot]||kind>(version==1?REC_FOLDER:REC_VIRTUAL)||len>=PLZ_PATH_CAP||(kind==REC_APP?(!len||folder!=0):(len!=0||(kind==REC_FOLDER?!folder:kind==REC_VIRTUAL?!plz_virtual_app_find(folder):folder!=0)))){valid=false;break;}
   transfer(&c,text,len,false);if(!c.ok||(len&&!valid_path_id(text,len))){valid=false;break;}text[len]=0;
   Identity id={(RecKind)kind,folder,len?text:NULL};if(kind!=REC_EMPTY){size_t at=(size_t)id_hash(id)&(HASH_CAP-1u);while(table[at]!=SIZE_MAX&&!id_equal(id,record_id(&m->records[table[at]])))at=(at+1)&(HASH_CAP-1u);if(table[at]!=SIZE_MAX){valid=false;break;}table[at]=m->n;}
   if(!append(m,slot,id)){result=PLZ_CONFIG_NO_MEMORY;valid=false;break;}slots[slot]=true;
  }
  free(table);if(!valid)goto done;
 }
 {uint32_t expected=~c.crc;unsigned char b[4];if(c.ok&&fread(b,1,4,f)==4&&fgetc(f)==EOF&&!ferror(f)){uint32_t actual=(uint32_t)b[0]|((uint32_t)b[1]<<8)|((uint32_t)b[2]<<16)|((uint32_t)b[3]<<24);if(expected==actual)result=PLZ_CONFIG_OK;}}
 done:if(fclose(f)&&result==PLZ_CONFIG_OK)result=PLZ_CONFIG_IO;return result;
}
static bool config_path(char*out,const char*d,const char*name){if(!d||!*d||strlen(d)>=PATH_MAX_FILE)return false;
#ifdef __SWITCH__
 if(strcmp(d,"sdmc:/switch/Plaza-NX2/config"))return false;
#endif
 struct stat st;if(plz_config_stat(d,&st)||!S_ISDIR(st.st_mode))return false;int n=snprintf(out,PATH_MAX_FILE,"%s/%s",d,name);return n>0&&(unsigned)n<PATH_MAX_FILE;}
static PlzReplaceState validate(const char*path){PlzHomePlacement*p=plz_home_placement_new();if(!p)return PLZ_REPLACE_IO;PlzConfigResult r=decode_file(path,p);plz_home_placement_free(p);return r==PLZ_CONFIG_OK?PLZ_REPLACE_VALID:r==PLZ_CONFIG_MISSING?PLZ_REPLACE_MISSING:r==PLZ_CONFIG_INVALID?PLZ_REPLACE_INVALID:PLZ_REPLACE_IO;}
static PlzConfigResult try_load(PlzHomePlacement*p,const char*path){PlzHomePlacement*next=plz_home_placement_new();if(!next)return PLZ_CONFIG_NO_MEMORY;PlzConfigResult r=decode_file(path,next);if(r==PLZ_CONFIG_OK){for(unsigned i=0;i<PLZ_STYLE_COUNT;i++){map_free(&p->maps[i]);map_free(&p->undo[i]);}*p=*next;free(next);}else plz_home_placement_free(next);return r;}
PlzConfigResult plz_home_placement_load(PlzHomePlacement*p,const char*d){char primary[PATH_MAX_FILE],backup[PATH_MAX_FILE],temp[PATH_MAX_FILE];if(!p||!config_path(primary,d,PLZ_HOME_PLACEMENT_FILE)||!config_path(backup,d,PLZ_HOME_PLACEMENT_FILE ".bak")||!config_path(temp,d,PLZ_HOME_PLACEMENT_FILE ".tmp"))return PLZ_CONFIG_IO;
 PlzConfigResult r=try_load(p,primary);if(r!=PLZ_CONFIG_MISSING&&r!=PLZ_CONFIG_INVALID)return r;PlzConfigResult b=try_load(p,backup);if(b==PLZ_CONFIG_OK)return PLZ_CONFIG_BACKUP;if(r==PLZ_CONFIG_MISSING&&b==PLZ_CONFIG_MISSING&&try_load(p,temp)==PLZ_CONFIG_OK)return PLZ_CONFIG_BACKUP;return b==PLZ_CONFIG_MISSING?r:b;}
PlzConfigResult plz_home_placement_save(const PlzHomePlacement*p,const char*d){char primary[PATH_MAX_FILE],backup[PATH_MAX_FILE],temp[PATH_MAX_FILE],bad[PATH_MAX_FILE];if(!p||!config_path(primary,d,PLZ_HOME_PLACEMENT_FILE)||!config_path(backup,d,PLZ_HOME_PLACEMENT_FILE ".bak")||!config_path(temp,d,PLZ_HOME_PLACEMENT_FILE ".tmp")||!config_path(bad,d,PLZ_HOME_PLACEMENT_FILE ".corrupt"))return PLZ_CONFIG_IO;
 PlzReplaceState prep=plz_config_prepare(d,primary,backup,temp,bad,validate);if(prep!=PLZ_REPLACE_VALID)return prep==PLZ_REPLACE_INVALID?PLZ_CONFIG_INVALID:PLZ_CONFIG_IO;
 FILE*f=fopen(temp,"wbx");if(!f)return PLZ_CONFIG_IO;bool ok=write_codec(f,p);if(ok&&fflush(f))ok=false;if(ok&&fsync(fileno(f)))ok=false;if(fclose(f))ok=false;if(!ok){remove(temp);return PLZ_CONFIG_IO;}return plz_config_commit(d,primary,backup,temp,bad,validate)?PLZ_CONFIG_OK:PLZ_CONFIG_IO;}
