/* SPDX-License-Identifier: ISC */
#define _GNU_SOURCE
#define _POSIX_C_SOURCE 200809L
#include "file_ops.h"
#include "../core/sha256.h"
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#if defined(__linux__) && !defined(__SWITCH__)
#include <sys/syscall.h>
#include <linux/fs.h>
#define ANCHORED 1
#endif
#define ROOT_CAP 1024u
#define LOCAL_CAP (ROOT_CAP+PLZ_FILEOPS_PATH_CAP)
#define NAME_CAP 256u
#define CHUNK 65536u
#define TRASH_ROOT "switch/Plaza-NX2/trash"
#define MANIFEST_SIZE (8u+4u+8u+32u+PLZ_FILEOPS_PATH_CAP+32u)
typedef struct {int fd;char path[LOCAL_CAP];char name[NAME_CAP];} Parent;
typedef struct {uint64_t size,dev,ino;int64_t modified,changed;long modified_ns,changed_ns;} Fingerprint;
struct PlzFileOps {
 char root[ROOT_CAP];uint64_t seq;PlzFilePlan plan;PlzFileOpProgress progress;
 Fingerprint before,stage_before;
 Parent src,dst;int input,stage_fd;char stage_name[NAME_CAP];bool stage_owned;
 uint64_t offset;PlzSha256 hash;unsigned char digest[32],expected[32],temp[CHUNK];unsigned verify_pass;
};
static unsigned char fold(unsigned char c){return c>='A'&&c<='Z'?(unsigned char)(c+32):c;}
static bool component(const char*s,size_t n,const char*t){if(n!=strlen(t))return false;for(size_t i=0;i<n;i++)if(fold((unsigned char)s[i])!=fold((unsigned char)t[i]))return false;return true;}
static bool suffix(const char*s,const char*t){size_t n=strlen(s),m=strlen(t);return n>=m&&component(s+n-m,m,t);}
static bool segment(const char*s,size_t n){if(!n||n>=NAME_CAP||s[0]=='.'||s[n-1]==' '||s[n-1]=='.')return false;for(size_t i=0;i<n;i++)if((unsigned char)s[i]<32||(unsigned char)s[i]==127||strchr("\\/:*?\"<>|",s[i]))return false;return true;}
static bool permitted(const char*s){
 if(!s||strncmp(s,"sdmc:/",6)||strlen(s)>=PLZ_FILEOPS_PATH_CAP)return false;
 const char*rel=s+6,*slash=strchr(rel,'/');if(!slash)return false;
 const char*roots[]={"Documents","Downloads","Pictures","Music","Videos","Screenshots","Files","PlazaFiles"};
 bool root=false;for(size_t i=0;i<sizeof roots/sizeof*roots;i++)if(component(rel,(size_t)(slash-rel),roots[i]))root=true;if(!root)return false;
 const char*blocked[]={"save","saves","savedata","save_data","profile","profiles","config","cache","logs","backups","contents","romfs","exefs","system","bin","lib","plugins","patches","staging","tmp","temp","Nintendo","kaihen","atmosphere","BreRun","nx2-brerun","nx2-relink","iz2s","switch","roms","Games","keys"};
 const char*p=rel;for(;;){slash=strchr(p,'/');size_t n=slash?(size_t)(slash-p):strlen(p);if(!segment(p,n))return false;
  for(size_t i=0;i<sizeof blocked/sizeof*blocked;i++)if(component(p,n,blocked[i]))return false;
  if(n>=9&&component(p+n-9,9,".nxbrerun"))return false;
  if(!slash)break;
  p=slash+1;
 }
 const char*ext[]={".txt",".md",".csv",".pdf",".png",".jpg",".jpeg",".webp",".bmp",".gif",".wav",".ogg",".flac",".mp3",".m4a",".mp4",".webm",".mov"};
 for(size_t i=0;i<sizeof ext/sizeof*ext;i++)if(suffix(p,ext[i]))return true;
 return false;
}
bool plz_fileops_user_path(const char*p){return permitted(p);}
static bool equal_fold(const char*a,const char*b){return component(a,strlen(a),b);}
static int stat_path(const char*p,struct stat*s){
#ifdef __SWITCH__
 return stat(p,s);
#else
 return lstat(p,s);
#endif
}
static bool combine(char*out,size_t cap,const char*a,const char*b){int n=snprintf(out,cap,"%s%s%s",a,a[strlen(a)-1]=='/'?"":"/",b);return n>0&&(size_t)n<cap;}
static void parent_close(Parent*p){if(p->fd>=0)close(p->fd);p->fd=-1;p->path[0]=p->name[0]=0;}
static bool parent_open(const PlzFileOps*m,const char*rel,Parent*out){
 memset(out,0,sizeof*out);out->fd=-1;
 struct stat st;if(stat_path(m->root,&st)||!S_ISDIR(st.st_mode))return false;
 if(strlen(m->root)>=sizeof out->path)return false;
 strcpy(out->path,m->root);
#ifdef ANCHORED
 out->fd=open(m->root,O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC);if(out->fd<0)return false;
#endif
 const char*p=rel;for(;;){const char*slash=strchr(p,'/');size_t n=slash?(size_t)(slash-p):strlen(p);if(!segment(p,n))goto fail;
  char name[NAME_CAP];memcpy(name,p,n);name[n]=0;
  if(!slash){strcpy(out->name,name);return true;}
  char local[LOCAL_CAP];if(!combine(local,sizeof local,out->path,name))goto fail;
#ifdef ANCHORED
  int next=openat(out->fd,name,O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC);if(next<0)goto fail;close(out->fd);out->fd=next;
#else
  if(stat_path(local,&st)||!S_ISDIR(st.st_mode))goto fail;
#endif
  strcpy(out->path,local);p=slash+1;
 }
fail:parent_close(out);return false;
}
static int child_stat(const Parent*p,const char*name,struct stat*s){
#ifdef ANCHORED
 return fstatat(p->fd,name,s,AT_SYMLINK_NOFOLLOW);
#else
 char f[LOCAL_CAP];if(!combine(f,sizeof f,p->path,name)){errno=ENAMETOOLONG;return -1;}return stat_path(f,s);
#endif
}
static int child_open(const Parent*p,const char*name,int flags){
#ifdef ANCHORED
 return openat(p->fd,name,flags|O_NOFOLLOW|O_CLOEXEC,0600);
#else
 char f[LOCAL_CAP];if(!combine(f,sizeof f,p->path,name)){errno=ENAMETOOLONG;return -1;}return open(f,flags,0600);
#endif
}
static bool child_mkdir(const Parent*p,const char*name){
#ifdef ANCHORED
 return mkdirat(p->fd,name,0700)==0;
#else
 char f[LOCAL_CAP];return combine(f,sizeof f,p->path,name)&&mkdir(f,0700)==0;
#endif
}
static bool sync_parent(const Parent*p){
#ifdef ANCHORED
 return fsync(p->fd)==0;
#else
 (void)p;return true; /* fsdev rename/flush boundary; no POSIX dir fsync. */
#endif
}
static bool child_move(const Parent*a,const char*an,const Parent*b,const char*bn){
#ifdef ANCHORED
 return syscall(SYS_renameat2,a->fd,an,b->fd,bn,RENAME_NOREPLACE)==0;
#elif defined(__SWITCH__)
 char x[LOCAL_CAP],y[LOCAL_CAP];struct stat st;
 if(!combine(x,sizeof x,a->path,an)||!combine(y,sizeof y,b->path,bn)||!stat_path(y,&st)||errno!=ENOENT)return false;
 /* Pinned libounce fsdev_rename calls FAT fsFsRenameFile, which rejects
    occupied destinations. Never use general POSIX overwriting rename here. */
 return rename(x,y)==0;
#else
 (void)a;(void)an;(void)b;(void)bn;errno=ENOTSUP;return false;
#endif
}
static bool child_unlink(const Parent*p,const char*name){
#ifdef ANCHORED
 return unlinkat(p->fd,name,0)==0;
#else
 char f[LOCAL_CAP];return combine(f,sizeof f,p->path,name)&&unlink(f)==0;
#endif
}
static bool fingerprint(struct stat*s,Fingerprint*out){
 if(!S_ISREG(s->st_mode)||s->st_size<0||s->st_nlink>1)return false;
 *out=(Fingerprint){(uint64_t)s->st_size,(uint64_t)s->st_dev,(uint64_t)s->st_ino,(int64_t)s->st_mtime,(int64_t)s->st_ctime,0,0};
#ifdef ANCHORED
 out->modified_ns=s->st_mtim.tv_nsec;out->changed_ns=s->st_ctim.tv_nsec;
#endif
 return true;
}
static bool same(Fingerprint a,Fingerprint b){return a.size==b.size&&a.dev==b.dev&&a.ino==b.ino&&a.modified==b.modified&&a.changed==b.changed&&a.modified_ns==b.modified_ns&&a.changed_ns==b.changed_ns;}
static bool parent_still_bound(PlzFileOps*m,const Parent*old,const char*relative){
 Parent current={.fd=-1};if(!parent_open(m,relative,&current))return false;
 bool ok=!strcmp(old->name,current.name);
#ifdef ANCHORED
 struct stat a,b;ok=ok&&!fstat(old->fd,&a)&&!fstat(current.fd,&b)&&a.st_dev==b.st_dev&&a.st_ino==b.st_ino;
#else
 ok=ok&&!strcmp(old->path,current.path);
#endif
 parent_close(&current);return ok;
}
static bool source_path_matches(PlzFileOps*m){struct stat st;Fingerprint f;return !child_stat(&m->src,m->src.name,&st)&&fingerprint(&st,&f)&&same(m->before,f);}
static bool source_matches(PlzFileOps*m){struct stat a,b;Fingerprint x,y;return m->input>=0&&!fstat(m->input,&a)&&fingerprint(&a,&x)&&!child_stat(&m->src,m->src.name,&b)&&fingerprint(&b,&y)&&same(m->before,x)&&same(x,y);}
static bool write_all(int fd,const void*buf,size_t n){const unsigned char*p=buf;while(n){ssize_t w=write(fd,p,n);if(w<0&&errno==EINTR)continue;if(w<=0)return false;p+=w;n-=(size_t)w;}return true;}
static bool read_all(int fd,void*buf,size_t n){unsigned char*p=buf;while(n){ssize_t r=read(fd,p,n);if(r<0&&errno==EINTR)continue;if(r<=0)return false;p+=r;n-=(size_t)r;}return true;}
static bool absent(const Parent*p){struct stat st;return child_stat(p,p->name,&st)<0&&errno==ENOENT;}
static void release_files(PlzFileOps*m){
 /* Remove only a stage we exclusively created and still own. Never touch
    unfamiliar temp files or originals. On identity uncertainty retain stage. */
 if(m->stage_owned){struct stat fdst,pathst;Fingerprint a,b;
  bool owned=m->stage_fd>=0&&!fstat(m->stage_fd,&fdst)&&fingerprint(&fdst,&a)&&!child_stat(&m->dst,m->stage_name,&pathst)&&fingerprint(&pathst,&b)&&same(a,b);
  if(!owned||!child_unlink(&m->dst,m->stage_name))m->progress.staged_retained=true;
  m->stage_owned=false;
 }
 if(m->input>=0)close(m->input);
 if(m->stage_fd>=0)close(m->stage_fd);
 m->input=m->stage_fd=-1;parent_close(&m->src);parent_close(&m->dst);
}
static void finish(PlzFileOps*m,PlzFileOpResult r){
 m->progress.result=r;m->progress.stage=r==PLZ_FILE_OK?PLZ_FILE_FINISHED:r==PLZ_FILE_CANCELLED?PLZ_FILE_CANCELED:PLZ_FILE_FAILED;
 release_files(m);
}
static bool active(const PlzFileOps*m){return m->progress.stage>=PLZ_FILE_HASHING&&m->progress.stage<=PLZ_FILE_COMMITTING;}
PlzFileOps*plz_fileops_new(const char*root){
 if(!root||!*root||strlen(root)>=ROOT_CAP)return NULL;
#ifdef __SWITCH__
 if(strcmp(root,"sdmc:/"))return NULL;
#endif
 struct stat st;if(stat_path(root,&st)||!S_ISDIR(st.st_mode))return NULL;
 PlzFileOps*m=calloc(1,sizeof*m);if(!m)return NULL;strcpy(m->root,root);m->input=m->stage_fd=m->src.fd=m->dst.fd=-1;return m;
}
void plz_fileops_free(PlzFileOps*m){if(!m)return;if(active(m))finish(m,PLZ_FILE_CANCELLED);free(m);}
static void plan_begin(PlzFileOps*m,PlzFileOpKind kind,const char*source,const char*destination,Fingerprint before,unsigned id,PlzFilePlan*out){
 if(++m->seq==0)++m->seq;
 m->plan=(PlzFilePlan){.token=m->seq,.bytes=before.size,.kind=kind,.trash_id=id};
 strcpy(m->plan.source,source);if(destination)strcpy(m->plan.destination,destination);
 m->before=before;m->progress=(PlzFileOpProgress){.stage=PLZ_FILE_PLANNED,.result=PLZ_FILE_OK,.total=before.size,.trash_id=id};
 *out=m->plan;
}
static bool stat_finger(const Parent*p,Fingerprint*out){struct stat st;return !child_stat(p,p->name,&st)&&fingerprint(&st,out);}
PlzFileOpResult plz_fileops_plan(PlzFileOps*m,PlzFileOpKind kind,const char*source,const char*destination,PlzFilePlan*out){
 if(!m||!out)return PLZ_FILE_INVALID;
 if(active(m))return PLZ_FILE_BUSY;
 m->progress=(PlzFileOpProgress){0};
 if((unsigned)kind>PLZ_FILE_TRASH)return PLZ_FILE_INVALID;
 if(!permitted(source)||(kind!=PLZ_FILE_TRASH&&!permitted(destination)))return PLZ_FILE_PROTECTED;
 if(kind!=PLZ_FILE_TRASH&&equal_fold(source,destination))return PLZ_FILE_INVALID;
 Parent src={.fd=-1},dst={.fd=-1};Fingerprint f;PlzFileOpResult r=PLZ_FILE_NOT_FOUND;
 if(!parent_open(m,source+6,&src)||!stat_finger(&src,&f))goto done;
 if(f.size>PLZ_FILEOPS_MAX_BYTES){r=PLZ_FILE_LIMIT;goto done;}
 if(kind!=PLZ_FILE_TRASH){
  if(!parent_open(m,destination+6,&dst))goto done;
  if(!absent(&dst)){r=PLZ_FILE_EXISTS;goto done;}
  if(kind==PLZ_FILE_RENAME&&strcmp(src.path,dst.path)){r=PLZ_FILE_INVALID;goto done;}
 }
 plan_begin(m,kind,source,kind==PLZ_FILE_TRASH?NULL:destination,f,0,out);r=PLZ_FILE_OK;
done:parent_close(&src);parent_close(&dst);return r;
}
static void put32(unsigned char*p,uint32_t x){for(unsigned i=0;i<4;i++)p[i]=(unsigned char)(x>>(i*8));}
static uint32_t get32(const unsigned char*p){return(uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static void put64(unsigned char*p,uint64_t x){put32(p,(uint32_t)x);put32(p+4,(uint32_t)(x>>32));}
static uint64_t get64(const unsigned char*p){return(uint64_t)get32(p)|((uint64_t)get32(p+4)<<32);}
static void hash_bytes(const void*p,size_t n,unsigned char out[32]){PlzSha256 h;plz_sha256_init(&h);plz_sha256_update(&h,p,n);plz_sha256_final(&h,out);}
static bool item_path(char*out,size_t cap,unsigned id,const char*leaf){if(!id||id>PLZ_FILEOPS_TRASH_LIMIT)return false;int n=snprintf(out,cap,TRASH_ROOT "/item-%04u/%s",id,leaf);return n>0&&(size_t)n<cap;}
static bool valid_manifest(PlzFileOps*m,unsigned id,char original[PLZ_FILEOPS_PATH_CAP],uint64_t*size,unsigned char digest[32]){
 char rel[128];Parent p={.fd=-1};if(!item_path(rel,sizeof rel,id,"manifest")||!parent_open(m,rel,&p))return false;
 Fingerprint fp;unsigned char raw[MANIFEST_SIZE],verify[32];int fd=child_open(&p,p.name,O_RDONLY);
 bool ok=fd>=0&&stat_finger(&p,&fp)&&fp.size==sizeof raw&&read_all(fd,raw,sizeof raw);
 if(fd>=0)close(fd);
 parent_close(&p);if(!ok)return false;
 hash_bytes(raw,sizeof raw-32,verify);if(memcmp(raw,"PLZTRS01",8)||get32(raw+8)!=id||memcmp(verify,raw+sizeof raw-32,32))return false;
 const char*path=(const char*)raw+52;size_t n=0;while(n<PLZ_FILEOPS_PATH_CAP&&path[n])n++;
 if(n==PLZ_FILEOPS_PATH_CAP||!permitted(path))return false;
 for(size_t i=n;i<PLZ_FILEOPS_PATH_CAP;i++)if(path[i])return false;
 *size=get64(raw+12);if(*size>PLZ_FILEOPS_MAX_BYTES)return false;
 memcpy(digest,raw+20,32);memcpy(original,path,n+1);return true;
}
bool plz_fileops_trash_info(PlzFileOps*m,unsigned id,PlzFilePlan*out){
 if(!m||!out)return false;
 char original[PLZ_FILEOPS_PATH_CAP],rel[128];uint64_t size;unsigned char sha[32];Parent p={.fd=-1};Fingerprint f;
 if(!valid_manifest(m,id,original,&size,sha)||!item_path(rel,sizeof rel,id,"payload")||!parent_open(m,rel,&p))return false;
 bool ok=stat_finger(&p,&f)&&f.size==size;parent_close(&p);
 if(!ok)return false;
 *out=(PlzFilePlan){.kind=PLZ_FILE_RESTORE,.bytes=size,.trash_id=id};snprintf(out->source,sizeof out->source,"sdmc:/%s",rel);strcpy(out->destination,original);return true;
}
PlzFileOpResult plz_fileops_plan_restore(PlzFileOps*m,unsigned id,PlzFilePlan*out){
 if(!m||!out)return PLZ_FILE_INVALID;
 if(active(m))return PLZ_FILE_BUSY;
 m->progress=(PlzFileOpProgress){0};
 PlzFilePlan info;if(!plz_fileops_trash_info(m,id,&info))return PLZ_FILE_NOT_FOUND;
 Parent src={.fd=-1},dst={.fd=-1};Fingerprint f;uint64_t size=0;char original[PLZ_FILEOPS_PATH_CAP];PlzFileOpResult r=PLZ_FILE_NOT_FOUND;
 if(!valid_manifest(m,id,original,&size,m->expected)||strcmp(original,info.destination)||!parent_open(m,info.source+6,&src)||!stat_finger(&src,&f)||f.size!=size||!parent_open(m,original+6,&dst))goto done;
 if(!absent(&dst)){r=PLZ_FILE_EXISTS;goto done;}
 plan_begin(m,PLZ_FILE_RESTORE,info.source,original,f,id,out);r=PLZ_FILE_OK;
done:parent_close(&src);parent_close(&dst);return r;
}
static bool mkdir_fixed(PlzFileOps*m,const char*rel){
 Parent p={.fd=-1};if(!parent_open(m,rel,&p))return false;struct stat st;
 bool ok=!child_stat(&p,p.name,&st)?S_ISDIR(st.st_mode):errno==ENOENT&&child_mkdir(&p,p.name)&&sync_parent(&p);
 parent_close(&p);return ok;
}
static bool trash_prepare(PlzFileOps*m){
 /* Do not create the Plaza installation root; caller must already own it. */
 if(!mkdir_fixed(m,TRASH_ROOT))return false;
 for(unsigned id=1;id<=PLZ_FILEOPS_TRASH_LIMIT;id++){
  char rel[128];int n=snprintf(rel,sizeof rel,TRASH_ROOT "/item-%04u",id);if(n<=0||(size_t)n>=sizeof rel)return false;
  Parent p={.fd=-1};if(!parent_open(m,rel,&p))return false;
  if(!child_mkdir(&p,p.name)){int error=errno;parent_close(&p);if(error==EEXIST)continue;return false;}
  bool synced=sync_parent(&p);parent_close(&p);if(!synced)return false;
  if(!item_path(rel,sizeof rel,id,"manifest")||!parent_open(m,rel,&p))return false;
  unsigned char raw[MANIFEST_SIZE]={0};memcpy(raw,"PLZTRS01",8);put32(raw+8,id);put64(raw+12,m->before.size);memcpy(raw+20,m->digest,32);memcpy(raw+52,m->plan.source,strlen(m->plan.source));hash_bytes(raw,sizeof raw-32,raw+sizeof raw-32);
  int fd=child_open(&p,p.name,O_WRONLY|O_CREAT|O_EXCL);bool ok=fd>=0&&write_all(fd,raw,sizeof raw)&&fsync(fd)==0;
  if(fd>=0&&close(fd))ok=false;
  if(ok)ok=sync_parent(&p);
  parent_close(&p);if(!ok)return false;
  if(!item_path(rel,sizeof rel,id,"payload")||!parent_open(m,rel,&m->dst))return false;
  m->plan.trash_id=m->progress.trash_id=id;return true;
 }
 return false;
}
PlzFileOpResult plz_fileops_confirm(PlzFileOps*m,uint64_t token,bool confirmed){
 if(!m||m->progress.stage!=PLZ_FILE_PLANNED||token!=m->plan.token)return PLZ_FILE_INVALID;
 if(!confirmed){plz_fileops_cancel(m);return PLZ_FILE_CANCELLED;}
 if(!parent_open(m,m->plan.source+6,&m->src)||(m->input=child_open(&m->src,m->src.name,O_RDONLY))<0||!source_matches(m)){finish(m,PLZ_FILE_CHANGED);return PLZ_FILE_CHANGED;}
 if(m->plan.kind!=PLZ_FILE_TRASH){
  if(!parent_open(m,m->plan.destination+6,&m->dst)){finish(m,PLZ_FILE_NOT_FOUND);return PLZ_FILE_NOT_FOUND;}
  if(!absent(&m->dst)){finish(m,PLZ_FILE_EXISTS);return PLZ_FILE_EXISTS;}
 }
 if(m->plan.kind==PLZ_FILE_COPY){
  for(unsigned i=0;i<128;i++){snprintf(m->stage_name,sizeof m->stage_name,".plaza-copy-%016llx-%03u.tmp",(unsigned long long)m->seq,i);m->stage_fd=child_open(&m->dst,m->stage_name,O_RDWR|O_CREAT|O_EXCL);if(m->stage_fd>=0)break;if(errno!=EEXIST)break;}
  if(m->stage_fd<0){finish(m,PLZ_FILE_IO);return PLZ_FILE_IO;}m->stage_owned=true;
 }
 m->offset=0;m->verify_pass=0;plz_sha256_init(&m->hash);m->progress.stage=m->plan.kind==PLZ_FILE_COPY?PLZ_FILE_COPYING:PLZ_FILE_HASHING;
 return PLZ_FILE_OK;
}
PlzFileOpProgress plz_fileops_progress(const PlzFileOps*m){return m?m->progress:(PlzFileOpProgress){.stage=PLZ_FILE_FAILED,.result=PLZ_FILE_INVALID};}
void plz_fileops_cancel(PlzFileOps*m){if(!m)return;if(active(m))finish(m,PLZ_FILE_CANCELLED);else if(m->progress.stage==PLZ_FILE_PLANNED){m->progress.stage=PLZ_FILE_CANCELED;m->progress.result=PLZ_FILE_CANCELLED;}}
PlzFileOpProgress plz_fileops_step(PlzFileOps*m){
 if(!m||!active(m))return plz_fileops_progress(m);
 if(m->progress.stage==PLZ_FILE_COMMITTING){
  if(!source_matches(m)||!parent_still_bound(m,&m->src,m->plan.source+6)){finish(m,PLZ_FILE_CHANGED);return m->progress;}
  if(m->plan.kind==PLZ_FILE_TRASH&&!trash_prepare(m)){finish(m,PLZ_FILE_IO);return m->progress;}
  char trash_rel[128];const char*dest_rel=m->plan.kind==PLZ_FILE_TRASH?(item_path(trash_rel,sizeof trash_rel,m->plan.trash_id,"payload")?trash_rel:NULL):m->plan.destination+6;
  if(!dest_rel||!parent_still_bound(m,&m->dst,dest_rel)){finish(m,PLZ_FILE_CHANGED);return m->progress;}
  if(!absent(&m->dst)){finish(m,PLZ_FILE_EXISTS);return m->progress;}
  bool copy=m->plan.kind==PLZ_FILE_COPY;
  if(copy){struct stat st,pathst;Fingerprint a,b;
   if(fstat(m->stage_fd,&st)||!fingerprint(&st,&a)||child_stat(&m->dst,m->stage_name,&pathst)||!fingerprint(&pathst,&b)||!same(b,m->stage_before)
#ifdef __SWITCH__
      ||a.size!=b.size /* fsdev fstat retains open-time FAT timestamps */
#else
      ||!same(a,b)
#endif
   ){finish(m,PLZ_FILE_CHANGED);return m->progress;}
#ifdef __SWITCH__
   /* FAT may reject renames of open handles. Close only after verification;
      failed rename retains the exclusive stage instead of guessing ownership. */
   if(close(m->stage_fd)){m->stage_fd=-1;finish(m,PLZ_FILE_IO);return m->progress;}m->stage_fd=-1;
   if(child_stat(&m->dst,m->stage_name,&pathst)||!fingerprint(&pathst,&b)||!same(m->stage_before,b)){finish(m,PLZ_FILE_CHANGED);return m->progress;}
#endif
   if(!child_move(&m->dst,m->stage_name,&m->dst,m->dst.name)){finish(m,errno==EEXIST?PLZ_FILE_EXISTS:PLZ_FILE_IO);return m->progress;}
   m->stage_owned=false;
  }else{
#ifdef __SWITCH__
   if(close(m->input)){m->input=-1;finish(m,PLZ_FILE_IO);return m->progress;}m->input=-1;
#endif
   if(!source_path_matches(m)){finish(m,PLZ_FILE_CHANGED);return m->progress;}
   if(!child_move(&m->src,m->src.name,&m->dst,m->dst.name)){finish(m,errno==EEXIST?PLZ_FILE_EXISTS:PLZ_FILE_IO);return m->progress;}
  }
  bool synced=sync_parent(&m->dst)&&(copy||sync_parent(&m->src));
  /* A failed directory sync after rename is an uncertain commit; do not
     destructively retry or move back over unknown files. Data survives at
     the destination and user must inspect it. */
  finish(m,synced?PLZ_FILE_OK:PLZ_FILE_IO);return m->progress;
 }
 bool verify=m->progress.stage==PLZ_FILE_VERIFYING;
 int readfd=verify&&m->verify_pass==1?m->stage_fd:m->input;
 size_t want=m->before.size-m->offset>CHUNK?CHUNK:(size_t)(m->before.size-m->offset);
 if(want){
  if(!read_all(readfd,m->temp,want)){finish(m,PLZ_FILE_IO);return m->progress;}
  plz_sha256_update(&m->hash,m->temp,want);
  if(m->progress.stage==PLZ_FILE_COPYING&&!write_all(m->stage_fd,m->temp,want)){finish(m,PLZ_FILE_IO);return m->progress;}
  m->offset+=want;m->progress.processed=m->offset;return m->progress;
 }
 unsigned char sha[32];plz_sha256_final(&m->hash,sha);
 if(!verify){
  memcpy(m->digest,sha,32);
  if(!source_matches(m)){finish(m,PLZ_FILE_CHANGED);return m->progress;}
  if(m->plan.kind==PLZ_FILE_RESTORE&&memcmp(sha,m->expected,32)){finish(m,PLZ_FILE_CHANGED);return m->progress;}
  if(m->plan.kind==PLZ_FILE_COPY){
   struct stat st;if(fsync(m->stage_fd)||child_stat(&m->dst,m->stage_name,&st)||!fingerprint(&st,&m->stage_before)||m->stage_before.size!=m->before.size||lseek(m->stage_fd,0,SEEK_SET)<0){finish(m,PLZ_FILE_IO);return m->progress;}
   m->verify_pass=1;m->offset=0;plz_sha256_init(&m->hash);m->progress.stage=PLZ_FILE_VERIFYING;m->progress.processed=0;return m->progress;
  }
  /* Re-read source before any destructive relocation; check actual SHA, not only timestamps. */
  if(lseek(m->input,0,SEEK_SET)<0){finish(m,PLZ_FILE_IO);return m->progress;}
  m->verify_pass=2;m->offset=0;plz_sha256_init(&m->hash);m->progress.stage=PLZ_FILE_VERIFYING;m->progress.processed=0;return m->progress;
 }
 if(memcmp(sha,m->digest,32)){finish(m,PLZ_FILE_CHANGED);return m->progress;}
 if(m->verify_pass==1){
  if(lseek(m->input,0,SEEK_SET)<0){finish(m,PLZ_FILE_IO);return m->progress;}
  m->verify_pass=2;m->offset=0;plz_sha256_init(&m->hash);m->progress.processed=0;return m->progress;
 }
 m->progress.stage=PLZ_FILE_COMMITTING;return m->progress;
}
