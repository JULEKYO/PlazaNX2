/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "artwork_cache.h"
#include "icon_override.h"
#include "sha256.h"
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#define DIR_CAP 2048u
#define HEAD 152u
#define META (PLZ_NAME_CAP*2u+24u+4u)
#define FILE_BYTES_MAX (HEAD+META+PLZ_ICON_EDGE*PLZ_ICON_EDGE*4u)
#define ENUM_LIMIT 1024u
#define MAGIC "PLZART02"
struct PlzArtworkCache{char root[DIR_CAP],middle[DIR_CAP],dir[DIR_CAP],sd[DIR_CAP];size_t limit;bool read_only;};
static size_t length(const char*s,size_t cap){size_t n=0;if(!s)return cap;while(n<cap&&s[n])n++;return n;}
static bool directory(const char*p){struct stat s;return !lstat(p,&s)&&S_ISDIR(s.st_mode)&&!S_ISLNK(s.st_mode);}
static bool safe_dir(const PlzArtworkCache*c){return c&&directory(c->root)&&directory(c->middle)&&directory(c->dir);}
static bool make_dir(const char*p){if(directory(p))return true;if(mkdir(p,0700))return false;return directory(p);}
static bool join(char*out,size_t cap,const char*a,const char*b){int n=snprintf(out,cap,"%s%s%s",a,a[strlen(a)-1]=='/'?"":"/",b);return n>0&&(size_t)n<cap;}
static int read_open(const char*p){int flags=O_RDONLY|O_NONBLOCK;
#ifdef O_NOFOLLOW
 flags|=O_NOFOLLOW;
#endif
 int fd=open(p,flags);if(fd<0)return -1;struct stat st;if(fstat(fd,&st)||!S_ISREG(st.st_mode)){close(fd);return -1;}return fd;}
static bool read_exact(int fd,void*out,size_t n){unsigned char*p=out;while(n){ssize_t got=read(fd,p,n);if(got<=0)return false;p+=got;n-=(size_t)got;}return true;}
static bool write_exact(int fd,const void*in,size_t n){const unsigned char*p=in;while(n){ssize_t got=write(fd,p,n);if(got<=0)return false;p+=got;n-=(size_t)got;}return true;}
static void put32(unsigned char*p,uint32_t x){for(unsigned i=0;i<4;i++)p[i]=(unsigned char)(x>>(8*i));}
static uint32_t get32(const unsigned char*p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static void hash64(PlzSha256*h,uint64_t x){unsigned char b[8];for(unsigned i=0;i<8;i++)b[i]=(unsigned char)(x>>(8*i));plz_sha256_update(h,b,sizeof b);}
static bool hex_key(const char*s){if(length(s,65)!=64)return false;for(unsigned i=0;i<64;i++)if(!((s[i]>='0'&&s[i]<='9')||(s[i]>='a'&&s[i]<='f')))return false;return true;}
static void key_bytes(const char*k,unsigned char*out){for(unsigned i=0;i<32;i++){unsigned a=k[2*i]<='9'?k[2*i]-'0':k[2*i]-'a'+10,b=k[2*i+1]<='9'?k[2*i+1]-'0':k[2*i+1]-'a'+10;out[i]=(unsigned char)(a*16+b);}}
static bool cache_path(const PlzArtworkCache*c,const char*k,char*out,size_t cap){if(!c||!hex_key(k)||!safe_dir(c))return false;char name[80];snprintf(name,sizeof name,"icon-%s.bin",k);return join(out,cap,c->dir,name);}
static bool owned_header(int fd,const char*k,unsigned char h[HEAD]){unsigned char key[32];key_bytes(k,key);return read_exact(fd,h,HEAD)&&!memcmp(h,MAGIC,8)&&!memcmp(h+8,key,32);}
static bool named_key(const char*n,char key[65]){size_t len=strlen(n);if((len!=73&&len!=77)||strncmp(n,"icon-",5)||(strcmp(n+69,".bin")&&strcmp(n+69,".bin.tmp")))return false;memcpy(key,n+5,64);key[64]=0;return hex_key(key);}
static bool owned_file(const char*p,const char*k){int fd=read_open(p);if(fd<0)return false;unsigned char h[40],key[32];key_bytes(k,key);bool ok=read_exact(fd,h,sizeof h)&&!memcmp(h,MAGIC,8)&&!memcmp(h+8,key,32);close(fd);return ok;}
static bool path_stamp(const PlzArtworkCache*c,const PlzEntry*e,PlzSha256*h){
 if(strncmp(e->path,"sdmc:/",6)||length(e->path,PLZ_PATH_CAP)>=PLZ_PATH_CAP)return false;
 const char*rel=e->path+6;if(!*rel||strchr(rel,'\\')||strchr(rel,':')||strchr(rel,'"')||!directory(c->sd))return false;
 if(e->kind==PLZ_NUP_INVENTORY){if(!plz_nup_candidate_path(e->path)||!plz_inventory_path_allowed(e->path))return false;}
 else if(e->kind==PLZ_HOME_BREW){size_t n=strlen(rel);if(n<4)return false;char ext[5];for(unsigned j=0;j<4;j++){unsigned char x=(unsigned char)rel[n-4+j];ext[j]=(char)(x>='A'&&x<='Z'?x+32:x);}ext[4]=0;if(strcmp(ext,".nro"))return false;if(strncmp(rel,"switch/",7)&&strcmp(rel,"iz2s/modules/nx2-brerun/nx2-brerun.nro"))return false;if(plz_inventory_reserved_relative(rel)||plz_inventory_private_relative(rel))return false;}
 else return false;
 char cur[DIR_CAP];if(!join(cur,sizeof cur,c->sd,"_"))return false;size_t used=strlen(cur)-1;cur[used]=0;
 const char*p=rel;struct stat st;while(*p){const char*slash=strchr(p,'/');size_t n=slash?(size_t)(slash-p):strlen(p);
  if(!n||(n==1&&p[0]=='.')||(n==2&&p[0]=='.'&&p[1]=='.')||used+n+2>sizeof cur)return false;
  memcpy(cur+used,p,n);used+=n;cur[used]=0;if(lstat(cur,&st)||S_ISLNK(st.st_mode))return false;
  if(!slash){if(!S_ISREG(st.st_mode)||st.st_size<=0)return false;break;}
  if(!S_ISDIR(st.st_mode)||!slash[1])return false;
  cur[used++]='/';cur[used]=0;p=slash+1;
 }
 /* Missing filesystem timestamp cannot establish freshness. No persistent
    cache for that source, rather than pretending size alone is sufficient. */
 if(st.st_mtime<=0)return false;
 hash64(h,(uint64_t)st.st_size);hash64(h,(uint64_t)st.st_mtime);
#ifdef __linux__
 hash64(h,(uint64_t)st.st_mtim.tv_nsec);
#else
 hash64(h,0);
#endif
 return true;
}
static bool installed_stamp(const PlzEntry*e,PlzSha256*h){
 if(length(e->path,PLZ_PATH_CAP)!=22||memcmp(e->path,"title:",6))return false;
 bool nonzero=false;for(size_t i=6;i<22;i++){char x=e->path[i];if(!((x>='0'&&x<='9')||(x>='a'&&x<='f')))return false;if(x!='0')nonzero=true;}
 size_t n=length(e->name,sizeof e->name),v=length(e->version,sizeof e->version),p=length(e->publisher,sizeof e->publisher);
 if(!nonzero||!n||n>=sizeof e->name||!v||v>=sizeof e->version||p>=sizeof e->publisher||!strcmp(e->name,"Unknown title"))return false;
 plz_sha256_update(h,e->name,n+1);plz_sha256_update(h,e->version,v+1);plz_sha256_update(h,e->publisher,p+1);hash64(h,e->platform);return true;
}
static PlzArtworkCache*open_cache(const char*root,const char*sd,size_t limit,bool readonly){
 if(!root||!sd||!limit||limit>PLZ_ARTWORK_CACHE_LIMIT||length(root,DIR_CAP)>=DIR_CAP||length(sd,DIR_CAP)>=DIR_CAP||!directory(root)||!directory(sd))return NULL;
#if defined(__SWITCH__) || (defined(__SWITCH2__) && !defined(PLZ_HOST_RECORDING))
 if(strcmp(root,"sdmc:/switch/Plaza-NX2")||strcmp(sd,"sdmc:/"))return NULL;
#endif
 PlzArtworkCache*c=calloc(1,sizeof*c);if(!c)return NULL;strcpy(c->root,root);strcpy(c->sd,sd);c->limit=limit;c->read_only=readonly;
 if(!join(c->middle,sizeof c->middle,root,"cache")||!(readonly?directory(c->middle):make_dir(c->middle))||!join(c->dir,sizeof c->dir,c->middle,"artwork-v2")||!(readonly?directory(c->dir):make_dir(c->dir))){free(c);return NULL;}return c;
}
PlzArtworkCache*plz_artwork_cache_open(const char*root,const char*sd,size_t limit){return open_cache(root,sd,limit,false);}
PlzArtworkCache*plz_artwork_cache_open_readonly(const char*root,const char*sd){return open_cache(root,sd,PLZ_ARTWORK_CACHE_LIMIT,true);}
PlzArtworkCacheStats plz_artwork_cache_stats(PlzArtworkCache*c){
 PlzArtworkCacheStats s={0};if(!safe_dir(c))return s;DIR*d=opendir(c->dir);if(!d)return s;s.known=s.complete=true;size_t visited=0;struct dirent*entry;
 for(;;){errno=0;entry=readdir(d);if(!entry){if(errno)s.complete=false;break;}if(++visited>ENUM_LIMIT){s.complete=false;break;}
  char key[65],p[DIR_CAP];if(!named_key(entry->d_name,key))continue;struct stat st;
  if(!join(p,sizeof p,c->dir,entry->d_name)||lstat(p,&st)){s.complete=false;continue;}
  if(!S_ISREG(st.st_mode)||S_ISLNK(st.st_mode))continue;
  if(st.st_size<40){s.complete=false;continue;}
  int fd=read_open(p);if(fd<0){s.complete=false;continue;}unsigned char h[40],expected[32];key_bytes(key,expected);bool read=read_exact(fd,h,sizeof h);close(fd);if(!read){s.complete=false;continue;}
  if(memcmp(h,MAGIC,8)||memcmp(h+8,expected,32))continue;
  if(st.st_size<0||(uint64_t)st.st_size>UINT64_MAX-s.bytes){s.complete=false;continue;}s.records++;s.bytes+=(uint64_t)st.st_size;
 }
 closedir(d);return s;
}
void plz_artwork_cache_close(PlzArtworkCache*c){free(c);}
bool plz_artwork_cache_source(PlzArtworkCache*c,const PlzEntry*e,PlzArtworkToken*out){
 if(!c||!e||!out||!plz_icon_key(e->path,out->key))return false;
 PlzSha256 h;plz_sha256_init(&h);plz_sha256_update(&h,MAGIC,8);plz_sha256_update(&h,out->key,64);hash64(&h,e->kind);
 if(!(e->kind==PLZ_INSTALLED_TITLE?installed_stamp(e,&h):path_stamp(c,e,&h)))return false;
 plz_sha256_final(&h,out->source);return true;
}
static bool record_meta(const PlzEntry*e,unsigned char m[META]){
 size_t n=length(e->name,sizeof e->name),p=length(e->publisher,sizeof e->publisher),v=length(e->version,sizeof e->version);
 if(!n||n>=sizeof e->name||p>=sizeof e->publisher||v>=sizeof e->version||(unsigned)e->platform>PLZ_PLATFORM_SWITCH2)return false;
 memset(m,0,META);memcpy(m,e->name,n);memcpy(m+PLZ_NAME_CAP,e->publisher,p);memcpy(m+PLZ_NAME_CAP*2,e->version,v);
 m[META-4]=(unsigned char)e->platform;m[META-3]=(unsigned char)(v||p);m[META-2]=(unsigned char)((e->icon_available?1:0)|(e->content_only?2:0));return true;
}
static bool valid_meta(const unsigned char m[META],PlzCachedMetadata*out){
 if(!memchr(m,0,PLZ_NAME_CAP)||!memchr(m+PLZ_NAME_CAP,0,PLZ_NAME_CAP)||!memchr(m+PLZ_NAME_CAP*2,0,24)||!m[0]||m[META-4]>PLZ_PLATFORM_SWITCH2||m[META-3]>1||(m[META-2]&~3u)||m[META-1])return false;
 if(out){memset(out,0,sizeof*out);plz_display_text(out->name,sizeof out->name,(const char*)m,PLZ_NAME_CAP);plz_display_text(out->publisher,sizeof out->publisher,(const char*)m+PLZ_NAME_CAP,PLZ_NAME_CAP);plz_display_text(out->version,sizeof out->version,(const char*)m+PLZ_NAME_CAP*2,24);out->platform=(PlzGamePlatform)m[META-4];out->source_metadata_known=m[META-3]!=0;out->icon_available=(m[META-2]&1)!=0;out->content_only=(m[META-2]&2)!=0;}
 return true;
}
static void payload_hash(const unsigned char m[META],const PlzIcon*icon,size_t n,unsigned char out[32]){PlzSha256 h;plz_sha256_init(&h);plz_sha256_update(&h,m,META);if(n)plz_sha256_update(&h,icon->rgba,n);plz_sha256_final(&h,out);}
static void metadata_hash(const unsigned char m[META],unsigned char out[32]){PlzSha256 h;plz_sha256_init(&h);plz_sha256_update(&h,m,META);plz_sha256_final(&h,out);}
/* Header/metadata has its own digest; scanner needn't read/decode pixel bytes. */
static bool read_prefix(int fd,const PlzArtworkToken*t,unsigned char h[HEAD],unsigned char m[META],uint32_t*w,uint32_t*height,uint32_t*bytes){
 struct stat st;unsigned char digest[32];if(fstat(fd,&st)||st.st_size<0||(uint64_t)st.st_size>FILE_BYTES_MAX||!owned_header(fd,t->key,h)||memcmp(h+40,t->source,32))return false;
 *w=get32(h+72);*height=get32(h+76);*bytes=get32(h+80);
 if((*w==0)!=(*height==0)||*w>PLZ_ICON_EDGE||*height>PLZ_ICON_EDGE||*bytes!=(*w)*(*height)*4u||get32(h+84)!=META||(uint64_t)st.st_size!=HEAD+META+*bytes)return false;
 if(!read_exact(fd,m,META)||!valid_meta(m,NULL)||(!*bytes&&!m[META-3]))return false;
 metadata_hash(m,digest);return !memcmp(digest,h+120,32);
}
static bool read_record(PlzArtworkCache*c,const PlzEntry*e,PlzIcon*out,PlzCachedMetadata*meta){
 if(!out)return false;
 out->w=out->h=0;if(meta)memset(meta,0,sizeof*meta);PlzArtworkToken t;char p[DIR_CAP];
 if(!plz_artwork_cache_source(c,e,&t)||!cache_path(c,t.key,p,sizeof p))return false;
 int fd=read_open(p);if(fd<0)return false;
 unsigned char h[HEAD],m[META],digest[32];bool ok=false;uint32_t w,height,bytes;
 if(!read_prefix(fd,&t,h,m,&w,&height,&bytes)||!read_exact(fd,out->rgba,bytes))goto done;
 payload_hash(m,out,bytes,digest);if(memcmp(digest,h+88,32))goto done;
 if(!valid_meta(m,meta))goto done;
 out->w=w;out->h=height;ok=true;
 done:close(fd);return ok;
}
bool plz_artwork_cache_read(PlzArtworkCache*c,const PlzEntry*e,PlzIcon*out,PlzCachedMetadata*meta){return read_record(c,e,out,meta)&&out->w&&out->h;}
bool plz_artwork_cache_read_metadata(PlzArtworkCache*c,const PlzEntry*e,PlzCachedMetadata*meta){
 if(!meta)return false;
 memset(meta,0,sizeof*meta);PlzArtworkToken t;char p[DIR_CAP];if(!plz_artwork_cache_source(c,e,&t)||!cache_path(c,t.key,p,sizeof p))return false;
 int fd=read_open(p);if(fd<0)return false;unsigned char h[HEAD],m[META];uint32_t w,height,bytes;
 bool ok=read_prefix(fd,&t,h,m,&w,&height,&bytes)&&valid_meta(m,meta)&&meta->source_metadata_known;close(fd);return ok;
}
/* Count every matching regular/unsafe name toward limit. Unknown files are
   never opened as source content or deleted; evict only our format+key. */
static bool make_space(PlzArtworkCache*c,const char*keep){
 if(!safe_dir(c))return false;
 DIR*d=opendir(c->dir);if(!d)return false;size_t count=0,visited=0;char oldest[DIR_CAP]={0};time_t prior=0;struct dirent*entry;bool complete=true;
 while((entry=readdir(d))){if(++visited>ENUM_LIMIT){complete=false;break;}char key[65];if(!named_key(entry->d_name,key))continue;count++;if(!strcmp(key,keep))continue;
  char p[DIR_CAP];struct stat st;if(!join(p,sizeof p,c->dir,entry->d_name)||lstat(p,&st)||!S_ISREG(st.st_mode)||S_ISLNK(st.st_mode) )continue;
  if((!oldest[0]||st.st_mtime<prior)&&owned_file(p,key)){strcpy(oldest,p);prior=st.st_mtime;}
 }
 closedir(d);if(!complete)return false;if(count<c->limit)return true;if(count>c->limit||!oldest[0])return false;return unlink(oldest)==0;
}
static bool store_record(PlzArtworkCache*c,const PlzEntry*e,const PlzArtworkToken*before,const PlzIcon*icon){
 if(!c||c->read_only||!e||!before||(icon&&(!icon->w||!icon->h||icon->w>PLZ_ICON_EDGE||icon->h>PLZ_ICON_EDGE)))return false;
 PlzArtworkToken now;if(!plz_artwork_cache_source(c,e,&now)||strcmp(now.key,before->key)||memcmp(now.source,before->source,32))return false;
 char p[DIR_CAP],tmp[DIR_CAP];if(!cache_path(c,now.key,p,sizeof p))return false;int n=snprintf(tmp,sizeof tmp,"%s.tmp",p);if(n<0||(size_t)n>=sizeof tmp)return false;
 struct stat st;
 if(!lstat(tmp,&st)){if(!S_ISREG(st.st_mode)||S_ISLNK(st.st_mode)||!owned_file(tmp,now.key)||unlink(tmp))return false;}else if(errno!=ENOENT)return false;
 bool exists=!lstat(p,&st);if(exists&&(!S_ISREG(st.st_mode)||S_ISLNK(st.st_mode)||!owned_file(p,now.key)))return false;if(!exists&&errno!=ENOENT)return false;
 unsigned char h[HEAD]={0},m[META];if(!record_meta(e,m)||(!icon&&!m[META-3]))return false;
 if(!icon&&exists){PlzIcon*old=malloc(sizeof*old);if(!old)return false;bool valid=read_record(c,e,old,NULL);free(old);if(valid)return true;}
 if(!exists&&!make_space(c,now.key))return false;
 size_t bytes=icon?(size_t)icon->w*icon->h*4u:0;
 memcpy(h,MAGIC,8);key_bytes(now.key,h+8);memcpy(h+40,now.source,32);put32(h+72,icon?icon->w:0);put32(h+76,icon?icon->h:0);put32(h+80,(uint32_t)bytes);put32(h+84,META);payload_hash(m,icon,bytes,h+88);metadata_hash(m,h+120);
 int flags=O_WRONLY|O_CREAT|O_EXCL;
#ifdef O_NOFOLLOW
 flags|=O_NOFOLLOW;
#endif
 int fd=open(tmp,flags,0600);if(fd<0)return false;bool ok=write_exact(fd,h,HEAD)&&write_exact(fd,m,META)&&(!bytes||write_exact(fd,icon->rgba,bytes))&&!fsync(fd);if(close(fd))ok=false;
 if(ok){
  bool current=!lstat(p,&st);if(!safe_dir(c)||(current&&(!S_ISREG(st.st_mode)||S_ISLNK(st.st_mode)||!owned_file(p,now.key))))ok=false;
  else if(rename(tmp,p)){/* Some SD filesystems refuse overwrite-on-rename. Cache only. */
   if(!current||unlink(p)||rename(tmp,p))ok=false;
  }
 }
 if(!ok)unlink(tmp);
 return ok;
}
bool plz_artwork_cache_store(PlzArtworkCache*c,const PlzEntry*e,const PlzArtworkToken*before,const PlzIcon*icon){return icon&&store_record(c,e,before,icon);}
bool plz_artwork_cache_store_metadata(PlzArtworkCache*c,const PlzEntry*e,const PlzArtworkToken*before){return store_record(c,e,before,NULL);}
bool plz_artwork_cache_clear(PlzArtworkCache*c){
 if(!safe_dir(c)||c->read_only)return false;
 DIR*d=opendir(c->dir);if(!d)return false;bool ok=true;size_t visited=0;struct dirent*entry;
 while((entry=readdir(d))){if(++visited>ENUM_LIMIT){ok=false;break;}char key[65],p[DIR_CAP];struct stat st;if(!named_key(entry->d_name,key)||!join(p,sizeof p,c->dir,entry->d_name)||lstat(p,&st)||!S_ISREG(st.st_mode)||S_ISLNK(st.st_mode)||!owned_file(p,key))continue;if(unlink(p))ok=false;}
 closedir(d);return ok;
}
