/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "icon_override.h"
#include "sha256.h"
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
bool plz_icon_key(const char*identity,char out[PLZ_ICON_KEY_CAP]){
 if(!identity||!out)return false;
 size_t len=strnlen(identity,PLZ_PATH_CAP);
 if(!len||len>=PLZ_PATH_CAP)return false;
 PlzSha256 h;plz_sha256_init(&h);
 for(size_t i=0;i<len;i++){unsigned char c=(unsigned char)identity[i];if(c>='A'&&c<='Z')c+=32;plz_sha256_update(&h,&c,1);}
 unsigned char digest[32];plz_sha256_final(&h,digest);static const char hex[]="0123456789abcdef";
 for(unsigned i=0;i<32;i++){out[i*2]=hex[digest[i]>>4];out[i*2+1]=hex[digest[i]&15];}out[64]=0;return true;
}
bool plz_icon_override_read(const char*root,const PlzEntry*e,unsigned char*out,size_t cap,size_t*n){
 if(n)*n=0;
 if(!root||!e||!out||!n||!cap)return false;
 char key[PLZ_ICON_KEY_CAP];if(!plz_icon_key(e->path,key))return false;
 char directory[2048];int dlen=snprintf(directory,sizeof directory,"%s/icons",root);if(dlen<0||(size_t)dlen>=sizeof directory)return false;
 struct stat ds;
#ifdef __SWITCH__
 if(stat(directory,&ds)||!S_ISDIR(ds.st_mode))return false;
#else
 if(lstat(directory,&ds)||!S_ISDIR(ds.st_mode))return false;
#endif
 static const char*ext[]={"png","jpg","jpeg"};
 const char*keys[]={key,plz_entry_catalog_icon_key(e)};
 for(unsigned k=0;k<2;k++){if(!keys[k])continue;
 for(unsigned i=0;i<3;i++){
  char path[2048];int len=snprintf(path,sizeof path,"%s/icons/%s.%s",root,keys[k],ext[i]);if(len<0||(size_t)len>=sizeof path)return false;
  int flags=O_RDONLY|O_NONBLOCK;
#ifdef O_NOFOLLOW
  flags|=O_NOFOLLOW;
#endif
  int fd=open(path,flags);if(fd<0)continue;struct stat st;
  if(fstat(fd,&st)||!S_ISREG(st.st_mode)||st.st_size<=0||st.st_size>256*1024||(uint64_t)st.st_size>cap){close(fd);continue;}
  FILE*f=fdopen(fd,"rb");if(!f){close(fd);continue;}size_t size=(size_t)st.st_size;
  bool ok=fread(out,1,size,f)==size&&!ferror(f);if(fclose(f))ok=false;
  if(ok){*n=size;return true;}
 }}
 return false;
}
