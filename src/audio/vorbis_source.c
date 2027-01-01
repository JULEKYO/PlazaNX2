/* SPDX-License-Identifier: ISC */
#include "vorbis_source.h"
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#define STB_VORBIS_NO_PUSHDATA_API
#define STB_VORBIS_MAX_CHANNELS 2
#define STB_VORBIS_NO_COMMENTS
#include "../../third_party/stb/stb_vorbis.c"
#define VORBIS_FILE_LIMIT (64L*1024L*1024L)
#define VORBIS_ARENA (4u*1024u*1024u)
#define VORBIS_PAGE_MAX 160000u
#define VORBIS_PACKET_MAX (1024u*1024u)
#define VORBIS_SECONDS (2u*3600u)
struct PlzVorbis {stb_vorbis*decoder;char*arena;FILE*file;unsigned channels;bool failed;};
static uint32_t le(const unsigned char*p){return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static bool at(FILE*f,long p,void*out,size_t n){return p>=0&&!fseek(f,p,SEEK_SET)&&fread(out,1,n,f)==n;}
PlzOggKind plz_ogg_identify(FILE*f,long size){
 unsigned char h[27],l[255],id[8];PlzOggKind result=PLZ_OGG_UNKNOWN;
 if(!f||size<35)return result;
 if(!at(f,0,h,sizeof h)||memcmp(h,"OggS",4)||h[4]||h[5]!=2||le(h+18)||!h[26]||!at(f,27,l,h[26])||l[0]<8||size<27L+h[26]+l[0]||!at(f,27L+h[26],id,8))goto done;
 if(!memcmp(id,"OpusHead",8)&&l[0]>=19)result=PLZ_OGG_OPUS;
 else if(id[0]==1&&!memcmp(id+1,"vorbis",6)&&l[0]==30)result=PLZ_OGG_VORBIS;
done:(void)fseek(f,0,SEEK_SET);return result;
}
static bool vorbis_geometry(FILE*f,long size,unsigned*rate,unsigned*channels,uint64_t*total){
 unsigned char h[27],l[255],id[30],data[4096];long p=0;uint32_t serial=0,sequence=0;uint64_t granule=0;bool pending=false,eos=false;unsigned packets=0;size_t packet_bytes=0;
 if(size<58||size>VORBIS_FILE_LIMIT||plz_ogg_identify(f,size)!=PLZ_OGG_VORBIS)return false;
 while(p<size){
  if(eos||sequence>=VORBIS_PAGE_MAX||size-p<27||!at(f,p,h,27)||memcmp(h,"OggS",4)||h[4]||(h[5]&~7u)||le(h+18)!=sequence||!h[26])return false;
  unsigned flags=h[5],segments=h[26];
  if(sequence==0){if(flags!=2||segments!=1)return false;serial=le(h+14);}
  else if((flags&2)||le(h+14)!=serial||!!(flags&1)!=pending)return false;
  if(size-p-27<(long)segments||!at(f,p+27,l,segments))return false;
  size_t payload=0;
  for(unsigned i=0;i<segments;i++){
   payload+=l[i];packet_bytes+=l[i];
   if(packet_bytes>VORBIS_PACKET_MAX)return false;
   if(l[i]<255){packets++;packet_bytes=0;}
  }
  long offset=p+27+(long)segments;
  if(payload>(size_t)(size-offset))return false;
  if(sequence==0){
   if(payload!=30||!at(f,offset,id,30)||id[0]!=1||memcmp(id+1,"vorbis",6)||le(id+7)||id[11]<1||id[11]>2||!(id[29]&1))return false;
   unsigned small=id[28]&15u,big=id[28]>>4;
   if(small<6||big<small||big>13)return false;
   *channels=id[11];*rate=le(id+12);if(*rate<8000||*rate>48000)return false;
  }
  uint64_t g=((uint64_t)le(h+10)<<32)|le(h+6);
  if(g!=UINT64_MAX){if(g<granule||g>(uint64_t)*rate*VORBIS_SECONDS)return false;granule=g;}
  /* Independently validate every Ogg page CRC over original bytes with the
     checksum field zero. The decoder's constant table is thread-safe. */
  uint32_t expected=le(h+22),crc=0;memset(h+22,0,4);
  for(unsigned i=0;i<27;i++)crc=crc32_update(crc,h[i]);
  for(unsigned i=0;i<segments;i++)crc=crc32_update(crc,l[i]);
  if(fseek(f,offset,SEEK_SET))return false;
  for(size_t left=payload;left;){size_t n=left>sizeof data?sizeof data:left;if(fread(data,1,n,f)!=n)return false;for(size_t i=0;i<n;i++)crc=crc32_update(crc,data[i]);left-=n;}
  if(crc!=expected)return false;
  pending=l[segments-1]==255;eos=!!(flags&4);
  if(eos&&(pending||g==UINT64_MAX||!g||packets<4))return false;
  p=offset+(long)payload;sequence++;
 }
 *total=granule;return eos&&!pending&&*total>0&&p==size;
}
PlzVorbis*plz_vorbis_open(FILE*f,long size,unsigned*rate,unsigned*channels,uint64_t*total){
 if(!f||!rate||!channels||!total)return NULL;
 unsigned hz=0,ch=0;uint64_t frames=0;if(!vorbis_geometry(f,size,&hz,&ch,&frames)||fseek(f,0,SEEK_SET))return NULL;
 PlzVorbis*v=calloc(1,sizeof *v);if(!v)return NULL;
 v->arena=malloc(VORBIS_ARENA);if(!v->arena){free(v);return NULL;}
 stb_vorbis_alloc a={v->arena,(int)VORBIS_ARENA};int error=0;
 v->decoder=stb_vorbis_open_file_section(f,0,&error,&a,(unsigned int)size);
 if(!v->decoder){free(v->arena);free(v);return NULL;}
 stb_vorbis_info info=stb_vorbis_get_info(v->decoder);
 uint64_t peak=(uint64_t)info.setup_memory_required+(info.setup_temp_memory_required>info.temp_memory_required?info.setup_temp_memory_required:info.temp_memory_required);
 if(peak>VORBIS_ARENA||info.sample_rate!=hz||info.channels!=(int)ch||stb_vorbis_stream_length_in_samples64(v->decoder)!=(stb_vorbis_int64)frames||stb_vorbis_get_error(v->decoder)!=VORBIS__no_error){stb_vorbis_close(v->decoder);free(v->arena);free(v);return NULL;}
 v->channels=ch;v->file=f;*rate=hz;*channels=ch;*total=frames;return v;
}
void plz_vorbis_close(PlzVorbis*v){if(v){stb_vorbis_close(v->decoder);free(v->arena);free(v);}}
size_t plz_vorbis_read(PlzVorbis*v,int16_t*out,size_t n){
 if(!v||!out||n>1024||v->failed)return 0;
 int got=stb_vorbis_get_samples_short_interleaved(v->decoder,(int)v->channels,out,(int)(n*v->channels));
 if(got<0||(size_t)got>n||stb_vorbis_get_error(v->decoder)!=VORBIS__no_error||ferror(v->file)){v->failed=true;return 0;}
 return (size_t)got;
}
bool plz_vorbis_seek(PlzVorbis*v,uint64_t n){if(!v||v->failed||n>UINT32_MAX)return false;if(!stb_vorbis_seek64(v->decoder,(stb_vorbis_int64)n)||stb_vorbis_get_error(v->decoder)!=VORBIS__no_error||ferror(v->file)){v->failed=true;return false;}return true;}
