/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "nup_metadata.h"
#include "sha256.h"
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#define TOC_MAX (8u*1024u*1024u)
#define META_MAX (1024u*1024u)
#define PACKAGE_MAX 256
static uint16_t le16(const unsigned char*p){return (uint16_t)p[0]|(uint16_t)((uint16_t)p[1]<<8);}
static uint32_t le32(const unsigned char*p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static uint64_t le64(const unsigned char*p){return (uint64_t)le32(p)|((uint64_t)le32(p+4)<<32);}
static bool read_at(FILE*f,uint64_t pos,void*b,size_t n){if(pos>(uint64_t)INT64_MAX)return false;off_t off=(off_t)pos;if(off<0||(uint64_t)off!=pos)return false;return !fseeko(f,off,SEEK_SET)&&fread(b,1,n,f)==n;}
static bool zero(const unsigned char*p,size_t n){for(size_t i=0;i<n;i++)if(p[i])return false;return true;}
/* NUP v1 hashes the TOC, not meta TLV payloads. Treat ApparentPlatform as
    verified only if exact complete NACP bytes match a declared control.nacp
    content hash in the already-verified TOC. No file extent/payload reads. */
#define NACP_SIZE 0x4000u
static bool nacp_hash_in_toc(FILE*f,uint64_t files_off,uint64_t files,uint64_t pool_off,uint64_t pool_size,const unsigned char digest[32]){
 unsigned char records[80*32];for(uint64_t i=0;i<files;){size_t n=files-i<32?(size_t)(files-i):32;if(!read_at(f,files_off+i*80,records,n*80))return false;
  for(size_t j=0;j<n;j++){const unsigned char*r=records+j*80;if(le64(r+8)!=NACP_SIZE||memcmp(r+32,digest,32))continue;
   uint32_t off=le32(r),len=le32(r+4);char name[12];if(len==sizeof name&&off<=pool_size&&len<=pool_size-off&&read_at(f,pool_off+off,name,sizeof name)&&!memcmp(name,"control.nacp",sizeof name))return true;
  }i+=n;
 }return false;
}
static PlzGamePlatform nacp_platform(FILE*f,uint64_t pos,uint64_t files_off,uint64_t files,uint64_t pool_off,uint64_t pool_size){
 unsigned char blob[4096],digest[32],fields[4]={0};PlzSha256 h;plz_sha256_init(&h);
 for(unsigned off=0;off<NACP_SIZE;off+=sizeof blob){if(!read_at(f,pos+off,blob,sizeof blob))return PLZ_PLATFORM_UNKNOWN;plz_sha256_update(&h,blob,sizeof blob);if(off<=0x3214u&&off+sizeof blob>0x3217u)memcpy(fields,blob+0x3214u-off,sizeof fields);}
 plz_sha256_final(&h,digest);
 /* Pinned libounce NacpStruct and Switchbrew NACP layout: prefix at
    0x3214, apparent platform at 0x3217. Old NACP reserved zeros are NOT
    positive Switch 1 classification. Require the modern prefix too. */
 PlzGamePlatform platform=PLZ_PLATFORM_UNKNOWN;
 if(fields[0]==2&&fields[3]==0)platform=PLZ_PLATFORM_SWITCH1;
 else if((fields[0]==2||fields[0]==3)&&fields[3]==1)platform=PLZ_PLATFORM_SWITCH2;
 if(platform==PLZ_PLATFORM_UNKNOWN||!nacp_hash_in_toc(f,files_off,files,pool_off,pool_size,digest))return PLZ_PLATFORM_UNKNOWN;
 return platform;
}
bool plz_nup_metadata_read(const char*local,PlzNroMetadata*out,unsigned char*icon,size_t cap,size_t*icon_size,bool*base_present){
 if(!local||!out)return false;
 memset(out,0,sizeof*out);if(icon_size)*icon_size=0;if(base_present)*base_present=false;
 int flags=O_RDONLY;
#ifdef O_NOFOLLOW
 flags|=O_NOFOLLOW;
#endif
 int fd=open(local,flags);if(fd<0)return false;struct stat st;if(fstat(fd,&st)||!S_ISREG(st.st_mode)||st.st_size<128){close(fd);return false;}
 FILE*f=fdopen(fd,"rb");if(!f){close(fd);return false;}bool ok=false;
 uint64_t size=(uint64_t)st.st_size;unsigned char super[128],toc[48],pack[64],selected[64]={0};
 if(!read_at(f,0,super,sizeof super)||memcmp(super,"NUP\x01",4)||le16(super+4)!=128||le16(super+6)!=1||le32(super+76)||!zero(super+96,32))goto end;
 uint64_t off=le64(super+8),len=le64(super+16),blob=le64(super+56),extent=le64(super+64);uint32_t count=le32(super+72);
 if(off!=128||len<48||len>TOC_MAX||len>size-off||blob<off+len||blob%16||blob>extent||extent<size||!count||count>PACKAGE_MAX||(uint64_t)count*64>len-48)goto end;
 PlzSha256 h;plz_sha256_init(&h);unsigned char chunk[8192],digest[32];
 if(fseeko(f,(off_t)off,SEEK_SET))goto end;
 for(uint64_t left=len;left;){size_t take=left<sizeof chunk?(size_t)left:sizeof chunk;if(fread(chunk,1,take,f)!=take)goto end;plz_sha256_update(&h,chunk,take);left-=take;}
 plz_sha256_final(&h,digest);if(memcmp(digest,super+24,32))goto end;
 if(!read_at(f,off,toc,sizeof toc)||memcmp(toc,"TOC\x01",4)||le32(toc+4)!=count||!zero(toc+40,8))goto end;
 uint64_t dirs=le64(toc+8),files=le64(toc+16),pool=le64(toc+24),pool_size=le64(toc+32),used=48+(uint64_t)count*64;
 if(dirs>(len-used)/24)goto end;
 used+=dirs*24;uint64_t files_off=off+used;
 if(files>(len-used)/80)goto end;
 used+=files*80;
 if(pool<used||pool>len||pool_size>len-pool)goto end;
 unsigned bases=0;bool base=false;uint64_t meta_off[PACKAGE_MAX]={0},meta_len[PACKAGE_MAX]={0};
 for(uint32_t i=0;i<count;i++){
  if(!read_at(f,off+48+(uint64_t)i*64,pack,sizeof pack)||pack[24]>=5||(pack[25]&~1u)||!zero(pack+26,6)||!zero(pack+44,20))goto end;
  uint32_t root=le32(pack+8),exe=le32(pack+12),rom=le32(pack+16);
  if(root>=dirs||(exe!=UINT32_MAX&&exe>=dirs)||(rom!=UINT32_MAX&&rom>=dirs))goto end;
  uint64_t mo=le64(pack+32),ml=le32(pack+40);
  if(ml&&(mo<blob||mo%16||mo>extent||ml>extent-mo||ml>META_MAX))goto end;
  if((!ml&&mo)||(!mo&&ml))goto end;
  for(uint32_t j=0;j<i;j++)if(ml&&meta_len[j]&&mo<meta_off[j]+meta_len[j]&&meta_off[j]<mo+ml)goto end;
  meta_off[i]=mo;meta_len[i]=ml;
  if(i==0)memcpy(selected,pack,64);
  if(pack[24]==0){if(++bases>1)goto end;memcpy(selected,pack,64);base=true;}
 }
 uint64_t pos=le64(selected+32),left=le32(selected+40);if(left&&(pos>size||left>size-pos))goto end;unsigned seen=0;if(base_present)*base_present=base;
 while(left){
  unsigned char tlv[8];if(left<8||!read_at(f,pos,tlv,sizeof tlv)||le16(tlv+2))goto end;
  unsigned type=le16(tlv);uint32_t n=le32(tlv+4);pos+=8;left-=8;if(n>left)goto end;
  if(type>=2&&type<=6){unsigned bit=1u<<type;if(seen&bit)goto end;seen|=bit;}
  if(type==2&&base&&n==NACP_SIZE)out->platform=nacp_platform(f,pos,files_off,files,off+pool,pool_size);
  else if(type==3&&n>=3&&n<=PLZ_ICON_BYTES_MAX){unsigned char sig[8]={0};size_t sn=n<8?n:8;if(!read_at(f,pos,sig,sn))goto end;
   if((sig[0]==255&&sig[1]==216&&sig[2]==255)||(sn==8&&!memcmp(sig,"\x89PNG\r\n\x1a\n",8))){out->icon_available=true;if(icon&&icon_size&&n<=cap){if(!read_at(f,pos,icon,n))goto end;*icon_size=n;}}
  }else if(type>=4&&type<=6&&n&&n<=4096){char buf[4096];if(!read_at(f,pos,buf,n))goto end;if(type==4)plz_display_text(out->version,sizeof out->version,buf,n);if(type==5)plz_display_text(out->name,sizeof out->name,buf,n);if(type==6)plz_display_text(out->publisher,sizeof out->publisher,buf,n);}
  pos+=n;left-=n;
 }
 ok=true;
 end:fclose(f);if(!ok){memset(out,0,sizeof*out);if(icon_size)*icon_size=0;if(base_present)*base_present=false;}return ok;
}
