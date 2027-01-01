/* SPDX-License-Identifier: ISC
 * Host-only recording implementation of documented libounce calls.
 * Backed by a synthetic directory; not an emulation or device proof. */
#define _POSIX_C_SOURCE 200809L
#define _FILE_OFFSET_BITS 64
#include <switch.h>
#include "native_fs_recording.h"
#include <arpa/inet.h>
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdatomic.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#define BASE "/switch/Plaza-NX2/transfer"
static FsFileSystem fs;static char root[4096];static atomic_uint opens,closes,dirs,dircloses,reads,types,nifm_open,nifm_close,sock_open,sock_close,random_calls;static atomic_uint_fast64_t maxoffset;
void plz_test_native_fs_root(const char*p){assert(p&&strlen(p)<sizeof root);strcpy(root,p);}
static bool map(const char*p,char out[8192]){assert(p&&root[0]);/* Assert no request crosses sandbox or reaches private components. */assert(!strstr(p,"/../")&&!strstr(p,"/saves")&&!strstr(p,"/savedata")&&!strstr(p,"/kaihen")&&!strstr(p,"/config"));size_t n=sizeof BASE-1;if(strncmp(p,BASE,n)||(p[n]&&p[n]!='/'))return false;int written=snprintf(out,8192,"%s%s",root,p+n);return written>0&&written<8192;}
FsFileSystem*fsdevGetDeviceFileSystem(const char*name){assert(!strcmp(name,"sdmc"));return &fs;}
Result fsFsGetEntryType(FsFileSystem*f,const char*p,FsDirEntryType*out){assert(f==&fs);atomic_fetch_add(&types,1);if(!strcmp(p,"/switch")||!strcmp(p,"/switch/Plaza-NX2")){*out=FsDirEntryType_Dir;return 0;}char mapped[8192];struct stat st;if(!map(p,mapped)||lstat(mapped,&st)||S_ISLNK(st.st_mode))return 1;if(S_ISDIR(st.st_mode))*out=FsDirEntryType_Dir;else if(S_ISREG(st.st_mode)&&st.st_nlink==1)*out=FsDirEntryType_File;else return 1;return 0;}
Result fsFsOpenFile(FsFileSystem*f,const char*p,u32 mode,FsFile*out){assert(f==&fs&&mode==FsOpenMode_Read);char mapped[8192];if(!map(p,mapped))return 1;int fd=open(mapped,O_RDONLY|O_NOFOLLOW|O_CLOEXEC|O_NONBLOCK);if(fd<0)return 1;struct stat st;if(fstat(fd,&st)||!S_ISREG(st.st_mode)||st.st_nlink!=1){close(fd);return 1;}out->fd=fd;atomic_fetch_add(&opens,1);return 0;}
Result fsFileGetSize(FsFile*f,s64*out){struct stat st;if(fstat(f->fd,&st))return 1;*out=st.st_size;return 0;}
Result fsFileRead(FsFile*f,s64 off,void*b,u64 n,u32 opt,u64*out){assert(opt==FsReadOption_None&&off>=0&&n<=65536);atomic_fetch_add(&reads,1);uint64_t prior=atomic_load(&maxoffset);if((uint64_t)off>prior)atomic_store(&maxoffset,(uint64_t)off);ssize_t k=pread(f->fd,b,(size_t)n,(off_t)off);if(k<0)return 1;*out=(u64)k;return 0;}
Result fsFsGetFileTimeStampRaw(FsFileSystem*f,const char*p,FsTimeStampRaw*out){assert(f==&fs);char mapped[8192];struct stat st;if(!map(p,mapped)||lstat(mapped,&st))return 1;*out=(FsTimeStampRaw){.created=0,.modified=(u64)st.st_mtime,.accessed=0,.is_valid=1};return 0;}
void fsFileClose(FsFile*f){assert(f->fd>=0&&!close(f->fd));f->fd=-1;atomic_fetch_add(&closes,1);}
Result fsFsOpenDirectory(FsFileSystem*f,const char*p,u32 mode,FsDir*out){assert(f==&fs&&mode==(FsDirOpenMode_ReadDirs|FsDirOpenMode_ReadFiles));char mapped[8192];if(!map(p,mapped))return 1;int fd=open(mapped,O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC);if(fd<0)return 1;out->d=fdopendir(fd);if(!out->d){close(fd);return 1;}atomic_fetch_add(&dirs,1);return 0;}
Result fsDirRead(FsDir*d,s64*n,size_t count,FsDirectoryEntry*out){assert(count==1);errno=0;struct dirent*e=readdir(d->d);if(!e){*n=0;return errno?1:0;}memset(out,0,sizeof*out);assert(strlen(e->d_name)<sizeof out->name);strcpy(out->name,e->d_name);struct stat st;if(fstatat(dirfd(d->d),e->d_name,&st,AT_SYMLINK_NOFOLLOW))return 1;if(S_ISDIR(st.st_mode))out->type=FsDirEntryType_Dir;else if(S_ISREG(st.st_mode)&&st.st_nlink==1){out->type=FsDirEntryType_File;out->file_size=st.st_size;}else out->type=42;*n=1;return 0;}
void fsDirClose(FsDir*d){assert(d->d&&!closedir(d->d));d->d=NULL;atomic_fetch_add(&dircloses,1);}
Result nifmInitialize(NifmServiceType t){assert(t==NifmServiceType_User);atomic_fetch_add(&nifm_open,1);return 0;}
Result nifmGetCurrentIpConfigInfo(u32*a,u32*m,u32*g,u32*d1,u32*d2){*a=inet_addr("127.0.0.1");*m=inet_addr("255.0.0.0");*g=*d1=*d2=0;return 0;}
void nifmExit(void){atomic_fetch_add(&nifm_close,1);}
Result socketInitializeDefault(void){atomic_fetch_add(&sock_open,1);return 0;}
void socketExit(void){atomic_fetch_add(&sock_close,1);}
Result csrngInitialize(void){return 0;}
Result csrngGetRandomBytes(void*p,size_t n){int fd=open("/dev/urandom",O_RDONLY|O_CLOEXEC|O_NOFOLLOW);if(fd<0)return 1;ssize_t k=read(fd,p,n);close(fd);atomic_fetch_add(&random_calls,1);return k==(ssize_t)n?0:1;}
void csrngExit(void){}
void plz_test_native_fs_summary(void){assert(atomic_load(&opens)==atomic_load(&closes)&&atomic_load(&dirs)==atomic_load(&dircloses)&&atomic_load(&nifm_open)==atomic_load(&nifm_close)&&atomic_load(&sock_open)==atomic_load(&sock_close));printf("native_recording opens=%u closes=%u dirs=%u dircloses=%u reads=%u types=%u maxoffset=%llu random=%u\n",atomic_load(&opens),atomic_load(&closes),atomic_load(&dirs),atomic_load(&dircloses),atomic_load(&reads),atomic_load(&types),(unsigned long long)atomic_load(&maxoffset),atomic_load(&random_calls));}

static void* thread_entry(void*p){Thread*t=p;t->entry(t->arg);return NULL;}
Result threadCreate(Thread*t,void(*fn)(void*),void*arg,void*stack,size_t bytes,int prio,int cpu){(void)stack;(void)bytes;(void)prio;(void)cpu;t->entry=fn;t->arg=arg;return 0;}
Result threadStart(Thread*t){return (Result)pthread_create(&t->id,NULL,thread_entry,t);}
Result threadWaitForExit(Thread*t){return (Result)pthread_join(t->id,NULL);}
Result threadClose(Thread*t){(void)t;return 0;}
void mutexInit(Mutex*m){assert(!pthread_mutex_init(m,NULL));}void mutexLock(Mutex*m){assert(!pthread_mutex_lock(m));}void mutexUnlock(Mutex*m){assert(!pthread_mutex_unlock(m));}
