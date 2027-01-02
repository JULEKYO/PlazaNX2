/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "icon_override.h"
#include "sha256.h"
#include <stdio.h>
#include <errno.h>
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
bool plz_icon_override_read_report(const char*root,const PlzEntry*e,unsigned char*out,size_t cap,size_t*n,PlzArtworkReport*r){
 if(n)*n=0;
 if(r)*r=(PlzArtworkReport){.state=PLZ_ARTWORK_UNKNOWN};
 if(!root||!e||!out||!n||!cap)return false;
 char key[PLZ_ICON_KEY_CAP];if(!plz_icon_key(e->path,key))return false;
 char directory[2048];int dlen=snprintf(directory,sizeof directory,"%s/icons",root);if(dlen<0||(size_t)dlen>=sizeof directory)return false;
 struct stat ds;if(lstat(root,&ds)||!S_ISDIR(ds.st_mode)||S_ISLNK(ds.st_mode)){if(r)r->state=PLZ_ARTWORK_REJECTED;return false;}
 if(lstat(directory,&ds)){if(r)r->state=errno==ENOENT?PLZ_ARTWORK_MISSING:PLZ_ARTWORK_REJECTED;return false;}
 if(!S_ISDIR(ds.st_mode)||S_ISLNK(ds.st_mode)){if(r)r->state=PLZ_ARTWORK_REJECTED;return false;}
 if(r)r->state=PLZ_ARTWORK_MISSING;
 static const char*ext[]={"png","jpg","jpeg"};
 const char*keys[]={key,plz_entry_catalog_icon_key(e)};
 for(unsigned k=0;k<2;k++){if(!keys[k])continue;
 for(unsigned i=0;i<3;i++){
  char leaf[PLZ_ICON_FILENAME_CAP];int size=snprintf(leaf,sizeof leaf,"%s.%s",keys[k],ext[i]);if(size<0||(size_t)size>=sizeof leaf)return false;
  char path[2048];int len=snprintf(path,sizeof path,"%s/%s",directory,leaf);if(len<0||(size_t)len>=sizeof path)return false;
  int flags=O_RDONLY|O_NONBLOCK;
#ifdef O_NOFOLLOW
  flags|=O_NOFOLLOW;
#endif
  struct stat before;bool rejected=false;
  if(lstat(path,&before)){if(errno==ENOENT)continue;rejected=true;}
  else if(!S_ISREG(before.st_mode)||S_ISLNK(before.st_mode))rejected=true;
  int fd=rejected?-1:open(path,flags);if(fd<0)rejected=true;
  if(!rejected){struct stat st;
   if(fstat(fd,&st)||!S_ISREG(st.st_mode)||st.st_size<=0||st.st_size>256*1024||(uint64_t)st.st_size>cap||st.st_dev!=before.st_dev||st.st_ino!=before.st_ino){close(fd);rejected=true;}
   else {FILE*f=fdopen(fd,"rb");if(!f){close(fd);rejected=true;}
    else{size_t count=(size_t)st.st_size;bool ok=fread(out,1,count,f)==count&&!ferror(f);if(fclose(f))ok=false;
     if(ok){*n=count;if(r){r->state=PLZ_ARTWORK_BYTES;r->catalog=k!=0;r->bytes=count;strcpy(r->filename,leaf);}return true;}
     rejected=true;
    }
   }
  }
  if(rejected&&r){r->state=PLZ_ARTWORK_REJECTED;if(!r->rejected[0])strcpy(r->rejected,leaf);}
 }}
 return false;
}
bool plz_icon_override_read(const char*root,const PlzEntry*e,unsigned char*out,size_t cap,size_t*n){return plz_icon_override_read_report(root,e,out,cap,n,NULL);}
