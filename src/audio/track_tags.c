/* SPDX-License-Identifier: ISC */
#include "track_tags.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#define HEADER_CAP (64u*1024u)
#define FIELD_CAP 4096u
#define COMMENT_CAP 128u
#define FRAME_CAP 512u
#define PAGE_CAP 128u
static uint32_t le(const unsigned char*p){return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static uint32_t be(const unsigned char*p){return (uint32_t)p[0]<<24|(uint32_t)p[1]<<16|(uint32_t)p[2]<<8|p[3];}
static bool syncsafe(const unsigned char*p,uint32_t*out){if((p[0]|p[1]|p[2]|p[3])&128u)return false;*out=(uint32_t)p[0]<<21|(uint32_t)p[1]<<14|(uint32_t)p[2]<<7|p[3];return true;}
static bool at(FILE*f,long p,void*b,size_t n){return p>=0&&!fseek(f,p,SEEK_SET)&&fread(b,1,n,f)==n;}
static bool output_codepoint(char*out,size_t*n,uint32_t c){
 if(c<32||(c>=127&&c<=159)||c==0x2028||c==0x2029||c==0x202a||c==0x202b||c==0x202c||c==0x202d||c==0x202e||(c>=0x2066&&c<=0x2069))c=' ';
 unsigned k=c<0x80?1:c<0x800?2:c<0x10000?3:4;
 if(*n+k>=PLZ_TRACK_TAG_CAP)return false;
 if(k==1)out[(*n)++]=(char)c;
 else{
  out[(*n)++]=(char)((k==2?0xc0:k==3?0xe0:0xf0)|(c>>(6*(k-1))));
  for(unsigned i=k-1;i>0;i--)out[(*n)++]=(char)(0x80|((c>>(6*(i-1)))&63u));
 }
 return true;
}
static void finish(char*out,size_t n){while(n&&out[n-1]==' ')n--;size_t a=0;while(a<n&&out[a]==' ')a++;if(a){memmove(out,out+a,n-a);n-=a;}out[n]=0;}
/* Decode and sanitize bounded Unicode. Never split a UTF-8 output character.
 * Reject malformed input entirely rather than inventing a title. */
static bool text(char*out,const unsigned char*p,size_t n,unsigned encoding){
 if(n>FIELD_CAP)return false;
 if(!n)return true;
 char tmp[PLZ_TRACK_TAG_CAP]={0};size_t used=0;bool little=false;
 if(encoding==1){if(n<2)return false;if(p[0]==0xff&&p[1]==0xfe)little=true;else if(p[0]!=0xfe||p[1]!=0xff)return false;p+=2;n-=2;}
 else if(encoding>3)return false;
 if((encoding==1||encoding==2)&&(n&1u))return false;
 bool clipped=false;
 while(n){
  uint32_t c=*p;size_t take=1;
  if(encoding==1||encoding==2){
   c=little?(uint32_t)p[0]|(uint32_t)p[1]<<8:(uint32_t)p[0]<<8|p[1];take=2;
   if(c==0)break;
   if(c>=0xd800&&c<=0xdbff){if(n<4)return false;uint32_t d=little?(uint32_t)p[2]|(uint32_t)p[3]<<8:(uint32_t)p[2]<<8|p[3];if(d<0xdc00||d>0xdfff)return false;c=0x10000+((c-0xd800)<<10)+(d-0xdc00);take=4;}
   else if(c>=0xdc00&&c<=0xdfff)return false;
  }else if(encoding==3&&c>=128){
   if(c>=0xc2&&c<=0xdf){take=2;c&=31;}else if(c>=0xe0&&c<=0xef){take=3;c&=15;}else if(c>=0xf0&&c<=0xf4){take=4;c&=7;}else return false;
   if(n<take)return false;
   for(size_t j=1;j<take;j++){if((p[j]&0xc0)!=0x80)return false;c=(c<<6)|(p[j]&63);}
   if((take==2&&c<0x80)||(take==3&&c<0x800)||(take==4&&c<0x10000)||c>0x10ffff||(c>=0xd800&&c<=0xdfff))return false;
  }else if(!c)break;
  if(!clipped&&!output_codepoint(tmp,&used,c))clipped=true;
  p+=take;n-=take;
 }
 finish(tmp,used);strcpy(out,tmp);return true;
}
static char*field(PlzTrackTags*t,const unsigned char*k,size_t n){
 const char*names[]={"TITLE","ARTIST","ALBUM"};char*dest[]={t->title,t->artist,t->album};
 for(size_t i=0;i<3;i++){if(strlen(names[i])!=n)continue;size_t j=0;for(;j<n;j++){unsigned char c=k[j];if(c>='a'&&c<='z')c=(unsigned char)(c-'a'+'A');if(c!=(unsigned char)names[i][j])break;}if(j==n)return dest[i];}
 return NULL;
}
static bool comment_list(const unsigned char*p,size_t n,bool framing,PlzTrackTags*t){
 if(n<8)return false;
 uint32_t vendor=le(p);p+=4;n-=4;if(vendor>n-4)return false;p+=vendor;n-=vendor;
 uint32_t count=le(p);p+=4;n-=4;if(count>COMMENT_CAP)return false;
 for(uint32_t i=0;i<count;i++){
  if(n<4)return false;
  uint32_t len=le(p);p+=4;n-=4;if(len>n)return false;
  const unsigned char*eq=memchr(p,'=',len);
  if(eq){char*d=field(t,p,(size_t)(eq-p));if(d&&!*d){size_t value=len-(size_t)(eq-p)-1;if(value<=FIELD_CAP&&(memchr(eq+1,0,value)||!text(d,eq+1,value,3)))return false;}}
  p+=len;n-=len;
 }
 return framing?n==1&&p[0]==1:n==0;
}
static bool id3(FILE*f,long size,PlzTrackTags*t){
 unsigned char h[10],data[FIELD_CAP];uint32_t bytes;
 if(size<10||!at(f,0,h,10))return false;
 if(memcmp(h,"ID3",3))return true;
 unsigned version=h[3],flags=h[5];if(version<2||version>4||!syncsafe(h+6,&bytes)||bytes>HEADER_CAP||bytes>(uint32_t)(size-10))return false;
 /* Unsupported unsynchronisation, extended headers and compressed v2.2:
    do not attempt to reinterpret shifted or compressed bytes. */
 if(flags)return false;
 long p=10,end=10+(long)bytes;unsigned count=0,hs=version==2?6:10,ids=version==2?3:4;
 while(p<end){
  if(++count>FRAME_CAP)return false;
  if(end-p<(long)hs){unsigned char tail[10];if(!at(f,p,tail,(size_t)(end-p)))return false;for(long i=0;i<end-p;i++)if(tail[i])return false;return true;}
  if(!at(f,p,h,hs))return false;
  if(!h[0]){for(unsigned i=0;i<hs;i++)if(h[i])return false;/* Validate zero padding in chunks, not just first byte. */
   for(long q=p;q<end;){size_t n=end-q>(long)sizeof data?sizeof data:(size_t)(end-q);if(!at(f,q,data,n))return false;for(size_t i=0;i<n;i++)if(data[i])return false;q+=(long)n;}return true;}
  for(unsigned i=0;i<ids;i++)if(!((h[i]>='A'&&h[i]<='Z')||(h[i]>='0'&&h[i]<='9')))return false;
  uint32_t n=0;if(version==2)n=(uint32_t)h[3]<<16|(uint32_t)h[4]<<8|h[5];else if(version==3)n=be(h+4);else if(!syncsafe(h+4,&n))return false;
  p+=(long)hs;if(!n||n>(uint32_t)(end-p))return false;
  const char*title=version==2?"TT2":"TIT2",*artist=version==2?"TP1":"TPE1",*album=version==2?"TAL":"TALB";
  char*d=!memcmp(h,title,ids)?t->title:!memcmp(h,artist,ids)?t->artist:!memcmp(h,album,ids)?t->album:NULL;
  /* Any binary/encrypted/compressed/grouped/unsynchronised frame is skipped. */
  if(d&&!*d&&(version==2||!h[9])&&n<=sizeof data){if(!at(f,p,data,n))return false;if(n>1&&!text(d,data+1,n-1,data[0]))return false;}
  p+=(long)n;
 }
 return true;
}
static bool flac(FILE*f,long size,PlzTrackTags*t){
 unsigned char h[4];if(size<4||!at(f,0,h,4)||memcmp(h,"fLaC",4))return false;
 long p=4;bool have=false;for(unsigned i=0;i<128;i++){
  if(size-p<4||!at(f,p,h,4))return false;
  unsigned type=h[0]&127u;bool last=!!(h[0]&128u);uint32_t len=(uint32_t)h[1]<<16|(uint32_t)h[2]<<8|h[3];p+=4;
  if(len>(uint32_t)(size-p))return false;
  if(type==4){if(have||len>HEADER_CAP||!len)return false;unsigned char*data=malloc(len);if(!data)return false;bool ok=at(f,p,data,len)&&comment_list(data,len,false,t);free(data);if(!ok)return false;have=true;}
  p+=len;if(last)return true;
 }
 return false;
}
static bool ogg(FILE*f,long size,PlzTrackTags*t){
 unsigned char h[27],l[255];unsigned char*packet=malloc(HEADER_CAP);if(!packet)return false;
 long p=0;size_t used=0;unsigned number=0;uint32_t serial=0;bool ok=false,pending=false;
 for(unsigned page=0;page<PAGE_CAP&&p<size;page++){
  if(size-p<27||!at(f,p,h,27)||memcmp(h,"OggS",4)||h[4]||le(h+18)!=page||!h[26]||(h[5]&~7u))break;
  if(!page){if(h[5]!=2)break;serial=le(h+14);}
  else if(le(h+14)!=serial||(h[5]&2)||!!(h[5]&1)!=pending)break;
  unsigned n=h[26];if(size-p-27<(long)n||!at(f,p+27,l,n))break;
  p+=27+(long)n;
  for(unsigned i=0;i<n;i++){
   size_t len=l[i];if(len>(size_t)(size-p)||len>HEADER_CAP-used||!at(f,p,packet+used,len))goto done;
   used+=len;p+=(long)len;pending=len==255;
   if(!pending){
    if(number==0){if(used!=30||packet[0]!=1||memcmp(packet+1,"vorbis",6))goto done;}
    else if(number==1){if(used<8||packet[0]!=3||memcmp(packet+1,"vorbis",6))goto done;ok=comment_list(packet+7,used-7,true,t);goto done;}
    used=0;number++;
   }
  }
 }
done:free(packet);return ok;
}
bool plz_track_tags(FILE*f,long size,PlzTagFormat format,PlzTrackTags*out){
 if(!out)return false;
 memset(out,0,sizeof *out);
 if(!f||size<12||size>64L*1024L*1024L)return false;
 long saved=ftell(f);if(saved<0)return false;PlzTrackTags tags={0};
 bool ok=format==PLZ_TAG_MP3?id3(f,size,&tags):format==PLZ_TAG_FLAC?flac(f,size,&tags):format==PLZ_TAG_VORBIS?ogg(f,size,&tags):false;
 if(fseek(f,saved,SEEK_SET))ok=false;
 if(ok)*out=tags;
 return ok;
}
