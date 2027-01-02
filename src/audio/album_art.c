/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "album_art.h"
#include "icon_decode.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#define FILE_LIMIT (64L*1024L*1024L)
#define META_LIMIT (4L*1024L*1024L)
#define ART_LIMIT (128u*1024u)
#define ART_DIM 512u
#define APIC_LIMIT (ART_LIMIT+4096u)
static uint32_t be(const unsigned char*p){return (uint32_t)p[0]<<24|(uint32_t)p[1]<<16|(uint32_t)p[2]<<8|p[3];}
static bool syncsafe(const unsigned char*p,uint32_t*out){if((p[0]|p[1]|p[2]|p[3])&128u)return false;*out=(uint32_t)p[0]<<21|(uint32_t)p[1]<<14|(uint32_t)p[2]<<7|p[3];return true;}
static bool at(FILE*f,long p,void*b,size_t n){return p>=0&&!fseek(f,p,SEEK_SET)&&fread(b,1,n,f)==n;}
bool plz_album_relative_allowed(const char*p){
 if(!p||strlen(p)>=PLZ_ALBUM_PATH||(strncmp(p,"Music/",6)&&strncmp(p,"switch/Plaza-NX2/music/",sizeof("switch/Plaza-NX2/music/")-1)))return false;
 const char*start=p;for(const char*s=p;;s++){
  unsigned char c=(unsigned char)*s;if(!c||c=='/'){size_t n=(size_t)(s-start);if(!n||*start=='.'||start[n-1]=='.'||start[n-1]==' ')return false;if(!c)break;start=s+1;}
  else if(c<32||c==127||strchr("\\:*?\"<>|",c))return false;
 }
 return true;
}
static bool same(const struct stat*a,const struct stat*b){
 if(a->st_dev!=b->st_dev||a->st_ino!=b->st_ino||a->st_size!=b->st_size||a->st_mtime!=b->st_mtime||a->st_ctime!=b->st_ctime)return false;
#if !defined(__SWITCH__) || defined(PLZ_HOST_RECORDING)
 if(a->st_mtim.tv_nsec!=b->st_mtim.tv_nsec||a->st_ctim.tv_nsec!=b->st_ctim.tv_nsec)return false;
#endif
 return true;
}
static FILE*open_track(const char*root,const char*rel,struct stat*out){
 if(!root||!*root||!plz_album_relative_allowed(rel))return NULL;
#if (defined(__SWITCH__) || defined(__SWITCH2__)) && !defined(PLZ_HOST_RECORDING)
 /* Native FAT has no symlink support. Still check each ordinary path part. */
 char path[1024];int n=snprintf(path,sizeof path,"%s%s%s",root,root[strlen(root)-1]=='/'?"":"/",rel);if(n<0||(size_t)n>=sizeof path)return NULL;
 struct stat st;if(stat(root,&st)||!S_ISDIR(st.st_mode))return NULL;
 for(char*s=path+strlen(root)+(root[strlen(root)-1]=='/'?0:1);*s;s++)if(*s=='/'){*s=0;bool ok=!stat(path,&st)&&S_ISDIR(st.st_mode);*s='/';if(!ok)return NULL;}
 if(stat(path,&st)||!S_ISREG(st.st_mode))return NULL;
 FILE*f=fopen(path,"rb");if(!f)return NULL;
#else
 char copy[PLZ_ALBUM_PATH];strcpy(copy,rel);
 int fd=open(root,O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC);if(fd<0)return NULL;
 for(char*s=copy;;){char*end=strchr(s,'/');if(end)*end=0;
  int next=openat(fd,s,O_RDONLY|O_NOFOLLOW|O_CLOEXEC|(end?O_DIRECTORY:O_NONBLOCK));close(fd);
  if(next<0)return NULL;
  fd=next;if(!end)break;s=end+1;
 }
 FILE*f=fdopen(fd,"rb");if(!f){close(fd);return NULL;}
#endif
 if(fstat(fileno(f),out)||!S_ISREG(out->st_mode)||out->st_nlink>1||out->st_size<12||out->st_size>FILE_LIMIT){fclose(f);return NULL;}return f;
}
static bool mime(const unsigned char*p,size_t n,bool*jpeg){if(n==10&&!memcmp(p,"image/jpeg",10)){*jpeg=true;return true;}if(n==9&&!memcmp(p,"image/png",9)){*jpeg=false;return true;}return false;}
static PlzAlbumState image_data(const unsigned char*p,size_t n,bool jpeg,PlzAlbumThumb*out){
 static const unsigned char png[]={137,80,78,71,13,10,26,10};
 if(n<8||n>ART_LIMIT||(jpeg?!(p[0]==0xff&&p[1]==0xd8&&p[2]==0xff):memcmp(p,png,8)!=0))return PLZ_ART_UNSUPPORTED;
 unsigned w=0,h=0;if(!plz_icon_dimensions(p,n,&w,&h)||!w||!h||w>ART_DIM||h>ART_DIM)return PLZ_ART_UNSUPPORTED;
 PlzIcon*ic=malloc(sizeof *ic);if(!ic)return PLZ_ART_UNSUPPORTED;
 if(!plz_icon_decode(p,n,ic)||!ic->w||!ic->h){free(ic);return PLZ_ART_UNSUPPORTED;}
 w=ic->w;h=ic->h;if(w>PLZ_ALBUM_EDGE||h>PLZ_ALBUM_EDGE){if(w>=h){h=h*PLZ_ALBUM_EDGE/w;w=PLZ_ALBUM_EDGE;}else{w=w*PLZ_ALBUM_EDGE/h;h=PLZ_ALBUM_EDGE;}if(!w)w=1;if(!h)h=1;}
 for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){size_t a=((size_t)y*ic->h/h*ic->w+(size_t)x*ic->w/w)*4;memcpy(out->rgba+((size_t)y*w+x)*4,ic->rgba+a,4);}
 out->w=w;out->h=h;free(ic);return PLZ_ART_READY;
}
static PlzAlbumState apic(const unsigned char*p,size_t n,PlzAlbumThumb*out){
 if(n<5||p[0]>3)return PLZ_ART_UNSUPPORTED;
 unsigned encoding=*p++;n--;const unsigned char*end=memchr(p,0,n);if(!end)return PLZ_ART_UNSUPPORTED;
 size_t len=(size_t)(end-p);bool jpeg;if(!mime(p,len,&jpeg)||n<len+2)return PLZ_ART_UNSUPPORTED;p=end+1;n-=len+1;
 if(*p++!=3)return PLZ_ART_NONE;
 n--; /* Front-cover picture only. */
 if(encoding==0||encoding==3){end=memchr(p,0,n);if(!end)return PLZ_ART_UNSUPPORTED;len=(size_t)(end-p)+1;}
 else{len=0;while(len+1<n&&(p[len]||p[len+1]))len+=2;if(len+1>=n)return PLZ_ART_UNSUPPORTED;len+=2;}
 if(len>4096u||len>=n)return PLZ_ART_UNSUPPORTED;
 return image_data(p+len,n-len,jpeg,out);
}
static PlzAlbumState mp3(FILE*f,long size,PlzAlbumThumb*out){
 unsigned char h[10];uint32_t bytes;if(size<10||!at(f,0,h,10)||memcmp(h,"ID3",3))return PLZ_ART_NONE;
 unsigned version=h[3];if((version!=3&&version!=4)||h[5]||!syncsafe(h+6,&bytes)||bytes>META_LIMIT||bytes>(uint32_t)(size-10))return PLZ_ART_UNSUPPORTED;
 long p=10,end=10+(long)bytes;
 for(unsigned count=0;p<end&&count<512;count++){
  if(end-p<10||!at(f,p,h,10))return PLZ_ART_NONE;
  if(!h[0])return PLZ_ART_NONE;
  uint32_t n=0;if(version==3)n=be(h+4);else if(!syncsafe(h+4,&n))return PLZ_ART_UNSUPPORTED;p+=10;
  if(!n||n>(uint32_t)(end-p))return PLZ_ART_UNSUPPORTED;
  if(!memcmp(h,"APIC",4)&&!h[9]){
   if(n>APIC_LIMIT)return PLZ_ART_UNSUPPORTED;
   unsigned char*data=malloc(n);if(!data)return PLZ_ART_UNSUPPORTED;
   PlzAlbumState state=at(f,p,data,n)?apic(data,n,out):PLZ_ART_UNSUPPORTED;free(data);if(state!=PLZ_ART_NONE)return state;
  }
  p+=(long)n;
 }
 return PLZ_ART_NONE;
}
static bool u32(FILE*f,long*pos,long end,uint32_t*out){unsigned char b[4];if(end-*pos<4||!at(f,*pos,b,4))return false;*pos+=4;*out=be(b);return true;}
static PlzAlbumState picture(FILE*f,long p,long end,PlzAlbumThumb*out){
 uint32_t type,m,desc,w,h,depth,colors,n;unsigned char mim[32];bool jpeg;
 if(!u32(f,&p,end,&type))return PLZ_ART_UNSUPPORTED;
 if(type!=3)return PLZ_ART_NONE;
 if(!u32(f,&p,end,&m)||m>sizeof mim||m>(uint32_t)(end-p)||!at(f,p,mim,m)||!mime(mim,m,&jpeg))return PLZ_ART_UNSUPPORTED;
 p+=(long)m;if(!u32(f,&p,end,&desc)||desc>4096u||desc>(uint32_t)(end-p))return PLZ_ART_UNSUPPORTED;p+=(long)desc;
 if(!u32(f,&p,end,&w)||!u32(f,&p,end,&h)||!u32(f,&p,end,&depth)||!u32(f,&p,end,&colors)||!u32(f,&p,end,&n)||!w||!h||w>ART_DIM||h>ART_DIM||n>ART_LIMIT||n!=(uint32_t)(end-p)||n<8)return PLZ_ART_UNSUPPORTED;
 (void)depth;(void)colors;unsigned char*data=malloc(n);if(!data)return PLZ_ART_UNSUPPORTED;unsigned iw=0,ih=0;
 PlzAlbumState state=at(f,p,data,n)&&plz_icon_dimensions(data,n,&iw,&ih)&&iw==w&&ih==h?image_data(data,n,jpeg,out):PLZ_ART_UNSUPPORTED;free(data);return state;
}
static PlzAlbumState flac(FILE*f,long size,PlzAlbumThumb*out){
 long p=4;unsigned char h[4];for(unsigned i=0;i<128;i++){
  if(size-p<4||p>META_LIMIT||!at(f,p,h,4))return PLZ_ART_UNSUPPORTED;
  unsigned type=h[0]&127u;bool last=!!(h[0]&128u);uint32_t n=(uint32_t)h[1]<<16|(uint32_t)h[2]<<8|h[3];p+=4;
  if(n>(uint32_t)(size-p)||p+(long)n>META_LIMIT)return PLZ_ART_UNSUPPORTED;
  if(type==6){PlzAlbumState state=picture(f,p,p+(long)n,out);if(state!=PLZ_ART_NONE)return state;}
  p+=(long)n;if(last)return PLZ_ART_NONE;
 }
 return PLZ_ART_UNSUPPORTED;
}
PlzAlbumState plz_album_read(const char*root,const char*rel,PlzAlbumThumb*out){
 if(!out)return PLZ_ART_UNSUPPORTED;
 out->w=out->h=0;struct stat before,after;FILE*f=open_track(root,rel,&before);if(!f)return PLZ_ART_NONE;
 unsigned char h[4];PlzAlbumState state=PLZ_ART_NONE;
 if(at(f,0,h,4)){if(!memcmp(h,"ID3",3))state=mp3(f,(long)before.st_size,out);else if(!memcmp(h,"fLaC",4))state=flac(f,(long)before.st_size,out);}
 if(fstat(fileno(f),&after)||!same(&before,&after))state=PLZ_ART_UNSUPPORTED;
 if(fclose(f))state=PLZ_ART_UNSUPPORTED;
 /* Reopen same approved path and confirm identity after decode. Host uses
    descriptor-relative no-follow path traversal, native FAT regular path. */
 if(state==PLZ_ART_READY){f=open_track(root,rel,&after);if(!f||!same(&before,&after))state=PLZ_ART_UNSUPPORTED;if(f)fclose(f);}
 if(state!=PLZ_ART_READY)out->w=out->h=0;
 return state;
}
