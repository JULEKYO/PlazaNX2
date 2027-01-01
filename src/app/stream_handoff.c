#define _POSIX_C_SOURCE 200809L
/* SPDX-License-Identifier: ISC */
#include "stream_handoff.h"
#include "scan.h"
#include "sha256.h"
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#define STREAM_NRO_LIMIT (128u*1024u*1024u)
static const char *paths[]={"sdmc:/switch/moonlight-nx2/moonlight-nx2.nro","sdmc:/switch/moonlight-nx2.nro","sdmc:/switch/moonlight-nx2/super-moonlight-nx2.nro","sdmc:/switch/super-moonlight-nx2.nro"};
size_t plz_stream_path_count(void){return sizeof paths/sizeof paths[0];}
const char*plz_stream_path(size_t i){return i<plz_stream_path_count()?paths[i]:NULL;}
const char*plz_stream_releases_url(void){return "https://github.com/davidkalil10/super-moonlight-nx2/releases";}
static bool same_stat(const struct stat*a,const struct stat*b){
 return a->st_dev==b->st_dev&&a->st_ino==b->st_ino&&a->st_size==b->st_size&&a->st_mtime==b->st_mtime&&a->st_ctime==b->st_ctime;
}
static bool hash(const char*local,const struct stat*before,unsigned char digest[32],PlzStreamContinue keep,void*context){
 int flags=O_RDONLY;
#ifdef O_NOFOLLOW
 flags|=O_NOFOLLOW;
#endif
#ifdef O_NONBLOCK
 flags|=O_NONBLOCK;
#endif
 int fd=open(local,flags);if(fd<0)return false;
 struct stat s;
 if(fstat(fd,&s)||!S_ISREG(s.st_mode)||!same_stat(before,&s)){close(fd);return false;}
 PlzSha256 h;plz_sha256_init(&h);unsigned char buf[16384];uint64_t total=0,next_check=0;ssize_t n;
 while((n=read(fd,buf,sizeof buf))>0){if(keep&&total>=next_check){if(!keep(context)){close(fd);return false;}next_check=total+256u*1024u;}total+=(uint64_t)n;if(total>STREAM_NRO_LIMIT){close(fd);return false;}plz_sha256_update(&h,buf,(size_t)n);}
 bool ok=n==0&&total==(uint64_t)before->st_size&&!fstat(fd,&s)&&same_stat(before,&s);
 close(fd);if(ok)plz_sha256_final(&h,digest);return ok;
}
static PlzStreamStamp stamp(const struct stat*s){
 return (PlzStreamStamp){.device=(uint64_t)s->st_dev,.inode=(uint64_t)s->st_ino,.bytes=(uint64_t)s->st_size,.modified=(int64_t)s->st_mtime,.changed=(int64_t)s->st_ctime};
}
static PlzStreamState probe(const char*root,size_t index,PlzStreamCandidate*out,PlzStreamStamp*st,PlzStreamContinue keep,void*context){
 if(!out)return PLZ_STREAM_INVALID;
 memset(out,0,sizeof *out);
 if(!root||!*root||strlen(root)>=1024||index>=plz_stream_path_count())return PLZ_STREAM_INVALID;
 const char*canonical=paths[index];char local[1536];
 int n=snprintf(local,sizeof local,"%s%s%s",root,root[strlen(root)-1]=='/'?"":"/",canonical+6);
 if(n<0||(size_t)n>=sizeof local)return PLZ_STREAM_INVALID;
 struct stat before,after;
 if(lstat(local,&before))return errno==ENOENT||errno==ENOTDIR?PLZ_STREAM_MISSING:PLZ_STREAM_INVALID;
 /* Reuse centralized symlink/path/header validation; exact documented path. */
 if(!S_ISREG(before.st_mode)||before.st_size<=0||(uint64_t)before.st_size>STREAM_NRO_LIMIT||!plz_scan_revalidate_nro(root,canonical))return PLZ_STREAM_INVALID;
 PlzStreamCandidate c={0};
 if(!plz_nro_metadata_read(local,&c.metadata,NULL,0,NULL))return PLZ_STREAM_INVALID;
 /* Upstream production NACP strings from build.py and nro/Makefile.
    Similar titles and experimental builds remain ordinary homebrew entries. */
 if(strcmp(c.metadata.name,"Super Moonlight NX2")||strcmp(c.metadata.publisher,"Azkali   UnderwaterOverground   David Kalil Braga")||!*c.metadata.version)return PLZ_STREAM_UNMATCHED;
 if((keep&&!keep(context))||!hash(local,&before,c.digest,keep,context)||lstat(local,&after)||!same_stat(&before,&after)||!plz_scan_revalidate_nro(root,canonical))return PLZ_STREAM_CHANGED;
 c.bytes=(uint64_t)before.st_size;strcpy(c.path,canonical);*out=c;if(st)*st=stamp(&before);
 return PLZ_STREAM_CANDIDATE;
}
PlzStreamState plz_stream_probe_cancellable(const char*root,size_t index,PlzStreamCandidate*out,PlzStreamContinue keep,void*context){
 return probe(root,index,out,NULL,keep,context);
}
PlzStreamState plz_stream_probe(const char*root,size_t index,PlzStreamCandidate*out){
 return probe(root,index,out,NULL,NULL,NULL);
}
PlzStreamState plz_stream_prepare_cancellable(const char*root,const PlzStreamCandidate *selected,bool confirmed,PlzStreamHandoff*out,PlzStreamContinue keep,void*context){
 if(!out)return PLZ_STREAM_INVALID;
 memset(out,0,sizeof *out);
 if(!confirmed)return PLZ_STREAM_DECLINED;
 if(!selected||!memchr(selected->path,0,sizeof selected->path))return PLZ_STREAM_INVALID;
 size_t index=0;while(index<plz_stream_path_count()&&strcmp(selected->path,paths[index]))index++;
 if(index>=plz_stream_path_count())return PLZ_STREAM_INVALID;
 PlzStreamCandidate fresh;PlzStreamStamp verified;
 if(probe(root,index,&fresh,&verified,keep,context)!=PLZ_STREAM_CANDIDATE||fresh.bytes!=selected->bytes||memcmp(fresh.digest,selected->digest,sizeof fresh.digest))return PLZ_STREAM_CHANGED;
 strcpy(out->path,fresh.path);out->stamp=verified;
 int n=snprintf(out->argv,sizeof out->argv,"\"%s\"",out->path);
 if(n<0||(size_t)n>=sizeof out->argv){memset(out,0,sizeof *out);return PLZ_STREAM_INVALID;}
 return PLZ_STREAM_READY;
}

PlzStreamState plz_stream_prepare(const char*root,const PlzStreamCandidate*selected,bool confirmed,PlzStreamHandoff*out){
 return plz_stream_prepare_cancellable(root,selected,confirmed,out,NULL,NULL);
}
bool plz_stream_handoff_fresh(const char*root,const PlzStreamHandoff*h){
 if(!root||!*root||strlen(root)>=1024||!h||!memchr(h->path,0,sizeof h->path))return false;
 size_t i=0;while(i<plz_stream_path_count()&&strcmp(h->path,paths[i]))i++;
 if(i==plz_stream_path_count()||!plz_scan_revalidate_nro(root,h->path))return false;
 char local[1536];int n=snprintf(local,sizeof local,"%s%s%s",root,root[strlen(root)-1]=='/'?"":"/",h->path+6);
 struct stat st;if(n<0||(size_t)n>=sizeof local||lstat(local,&st)||!S_ISREG(st.st_mode))return false;
 PlzStreamStamp t=stamp(&st);
 return t.device==h->stamp.device&&t.inode==h->stamp.inode&&t.bytes==h->stamp.bytes&&t.modified==h->stamp.modified&&t.changed==h->stamp.changed;
}
