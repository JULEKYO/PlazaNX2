/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "nro_metadata.h"
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <limits.h>
#define NACP_SIZE 0x4000
#define ASET_SIZE 56
static uint32_t le32(const unsigned char*p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static uint64_t le64(const unsigned char*p){return (uint64_t)le32(p)|((uint64_t)le32(p+4)<<32);}
static bool read_at(FILE*f,uint64_t pos,void*b,size_t n){if(pos>(uint64_t)INT64_MAX)return false;off_t off=(off_t)pos;if(off<0||(uint64_t)off!=pos)return false;return !fseeko(f,off,SEEK_SET)&&fread(b,1,n,f)==n;}
static bool section(uint64_t off,uint64_t len,uint64_t remaining){return len?off>=ASET_SIZE&&off<=remaining&&len<=remaining-off:off==0||off<=remaining;}
bool plz_nro_metadata_read(const char*local,PlzNroMetadata*out,unsigned char*icon,size_t cap,size_t*icon_size){
 if(!local||!out)return false;
 memset(out,0,sizeof*out);if(icon_size)*icon_size=0;
 int flags=O_RDONLY;
#ifdef O_NOFOLLOW
 flags|=O_NOFOLLOW;
#endif
 int fd=open(local,flags);if(fd<0)return false;struct stat st;
 if(fstat(fd,&st)||!S_ISREG(st.st_mode)||st.st_size<0){close(fd);return false;}
 FILE*f=fdopen(fd,"rb");if(!f){close(fd);return false;}
 bool ok=false;unsigned char hdr[32],asset[ASET_SIZE];uint64_t size=(uint64_t)st.st_size;
 if(size<128||!read_at(f,0,hdr,sizeof hdr)||memcmp(hdr+16,"NRO0",4))goto end;
 uint64_t end=le32(hdr+24);if(end<128||end>size||size-end<ASET_SIZE||!read_at(f,end,asset,sizeof asset)||memcmp(asset,"ASET",4)||le32(asset+4)!=0)goto end;
 uint64_t remain=size-end,io=le64(asset+8),il=le64(asset+16),no=le64(asset+24),nl=le64(asset+32),ro=le64(asset+40),rl=le64(asset+48);
 if(!section(io,il,remain)||!section(no,nl,remain)||!section(ro,rl,remain))goto end;
 if((il&&nl&&io<no+nl&&no<io+il)||(il&&rl&&io<ro+rl&&ro<io+il)||(nl&&rl&&no<ro+rl&&ro<no+nl))goto end;
 if(nl>=NACP_SIZE){
  unsigned char nacp[NACP_SIZE];
  if(read_at(f,end+no,nacp,sizeof nacp)){
   if(nacp[0x3215]==0){for(unsigned i=0;i<16;i++){const char*entry=(const char*)nacp+i*0x300u;plz_display_text(out->name,sizeof out->name,entry,0x200);if(*out->name){plz_display_text(out->publisher,sizeof out->publisher,entry+0x200,0x100);break;}}}
   plz_display_text(out->version,sizeof out->version,(const char*)nacp+0x3060,16);
  }
 }
 if(il>=3&&il<=PLZ_ICON_BYTES_MAX){unsigned char sig[3];if(read_at(f,end+io,sig,3)&&sig[0]==0xff&&sig[1]==0xd8&&sig[2]==0xff){out->icon_available=true;if(icon&&icon_size&&il<=cap&&read_at(f,end+io,icon,(size_t)il))*icon_size=(size_t)il;}}
 ok=true;
 end:fclose(f);return ok;
}
