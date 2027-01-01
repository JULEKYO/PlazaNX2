/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "mtp_posix_store.h"
#include <sys/stat.h>
#include <fcntl.h>
#include <dirent.h>
#include <unistd.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#define PATH_CAP 1024
typedef struct {PlzMtpObject obj;struct stat st;} Entry;
struct PlzMtpPosix {char root[PATH_CAP];struct stat share;Entry e[PLZ_MTP_MAX_OBJECTS];size_t n;bool active;};
static int dir_at(int fd,const char*leaf){return openat(fd,leaf,O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC);}
static int root_open(const char*r){
 if(!r||r[0]!='/'||!r[1]||strlen(r)>=PATH_CAP||r[strlen(r)-1]=='/')return -1;
 char buf[PATH_CAP];strcpy(buf,r+1);int fd=open("/",O_RDONLY|O_DIRECTORY|O_CLOEXEC);if(fd<0)return -1;
 for(char*p=buf;;){char*end=strchr(p,'/');if(end)*end=0;if(!*p||!strcmp(p,".")||!strcmp(p,"..")){close(fd);return -1;}int next=dir_at(fd,p);close(fd);if(next<0)return -1;fd=next;if(!end)break;p=end+1;}
 const char*leaves[]={"switch","Plaza-NX2","transfer"};for(size_t i=0;i<3;i++){int next=dir_at(fd,leaves[i]);close(fd);if(next<0)return -1;fd=next;}return fd;
}
static bool identity(const struct stat*a,const struct stat*b){return a->st_dev==b->st_dev&&a->st_ino==b->st_ino;}
static bool regular(const struct stat*s){return S_ISREG(s->st_mode)&&s->st_nlink==1&&s->st_size>=0&&(uint64_t)s->st_size<=PLZ_MTP_MAX_BYTES;}
static bool same(const struct stat*a,const struct stat*b){return regular(b)&&identity(a,b)&&a->st_size==b->st_size&&a->st_mtim.tv_sec==b->st_mtim.tv_sec&&a->st_mtim.tv_nsec==b->st_mtim.tv_nsec&&a->st_ctim.tv_sec==b->st_ctim.tv_sec&&a->st_ctim.tv_nsec==b->st_ctim.tv_nsec;}
static bool safe(const char*n){size_t z=strlen(n);if(!z||z>=PLZ_MTP_NAME_CAP||n[0]=='.'||n[z-1]=='.'||n[z-1]==' ')return false;for(size_t i=0;i<z;i++){unsigned char c=(unsigned char)n[i];if(c<32||c>126||strchr("/\\:*?\"<>|",c))return false;}return true;}
static int cmp(const void*a,const void*b){return strcmp(((const Entry*)a)->obj.name,((const Entry*)b)->obj.name);}
static void end(void*x){PlzMtpPosix*p=x;p->active=false;p->n=0;memset(p->e,0,sizeof p->e);}
static bool begin(void*x,PlzMtpObject*out,size_t cap,size_t*n){
 PlzMtpPosix*p=x;end(p);*n=0;int fd=root_open(p->root);if(fd<0)return false;struct stat now;
 if(fstat(fd,&now)||!identity(&p->share,&now)){close(fd);return false;}
 DIR*d=fdopendir(fd);if(!d){close(fd);return false;}bool ok=true;size_t visited=0;
 for(;;){errno=0;struct dirent*e=readdir(d);if(!e){if(errno)ok=false;break;}if(++visited>4096){ok=false;break;}if(!safe(e->d_name))continue;struct stat st;if(fstatat(fd,e->d_name,&st,AT_SYMLINK_NOFOLLOW)||!regular(&st))continue;
  if(p->n>=cap||p->n>=PLZ_MTP_MAX_OBJECTS){ok=false;break;}Entry*entry=&p->e[p->n++];entry->st=st;strcpy(entry->obj.name,e->d_name);entry->obj.bytes=(uint32_t)st.st_size;
 }
 if(closedir(d))ok=false;
 if(!ok){end(p);return false;}qsort(p->e,p->n,sizeof p->e[0],cmp);
 for(size_t i=0;i<p->n;i++){p->e[i].obj.handle=(uint32_t)i+1;out[i]=p->e[i].obj;}*n=p->n;p->active=true;return true;
}
static bool read_bytes(void*x,uint32_t h,uint32_t off,void*out,size_t n){
 PlzMtpPosix*p=x;if(!p->active||!h||h>p->n)return false;Entry*e=&p->e[h-1];if(off>e->obj.bytes||n>e->obj.bytes-off)return false;
 int dir=root_open(p->root);if(dir<0)return false;struct stat st;
 if(fstat(dir,&st)||!identity(&p->share,&st)){close(dir);return false;}
 int fd=openat(dir,e->obj.name,O_RDONLY|O_NOFOLLOW|O_NONBLOCK|O_CLOEXEC);if(fd<0){close(dir);return false;}
 bool ok=!fstat(fd,&st)&&same(&e->st,&st);
 unsigned char*b=out;size_t k=0;
 while(ok&&k<n){ssize_t got=pread(fd,b+k,n-k,(off_t)off+(off_t)k);if(got<0&&errno==EINTR)continue;if(got<=0){ok=false;break;}k+=(size_t)got;}
 if(fstat(fd,&st)||!same(&e->st,&st)||fstatat(dir,e->obj.name,&st,AT_SYMLINK_NOFOLLOW)||!same(&e->st,&st))ok=false;
 if(close(fd))ok=false;
 int check=root_open(p->root);if(check<0)ok=false;else{if(fstat(check,&st)||!identity(&p->share,&st))ok=false;close(check);}close(dir);
 return ok;
}
PlzMtpPosix*plz_mtp_posix_open(const char*r,bool confirmed){if(!confirmed)return NULL;int fd=root_open(r);if(fd<0)return NULL;PlzMtpPosix*p=calloc(1,sizeof*p);if(p){strcpy(p->root,r);if(fstat(fd,&p->share)){free(p);p=NULL;}}close(fd);return p;}
PlzMtpStore plz_mtp_posix_provider(PlzMtpPosix*p){return (PlzMtpStore){p,begin,read_bytes,end};}
void plz_mtp_posix_close(PlzMtpPosix*p){free(p);}
