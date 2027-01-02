/* SPDX-License-Identifier: ISC */
#include "compressed_source.h"
#include "vorbis_source.h"
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#define DR_MP3_IMPLEMENTATION
#define DR_MP3_NO_STDIO
#define DR_FLAC_IMPLEMENTATION
#define DR_FLAC_NO_STDIO
#define DR_FLAC_NO_OGG
#include "../../third_party/dr_libs/dr_mp3.h"
#include "../../third_party/dr_libs/dr_flac.h"
#define COMPRESSED_LIMIT (64L*1024L*1024L)
#define META_LIMIT (4L*1024L*1024L)
#define FRAME_LIMIT 500000u
#define ALLOC_LIMIT (4u*1024u*1024u)
#define MAX_SECONDS (2u*3600u)
typedef union {max_align_t align;size_t bytes;} Header;
struct PlzCompressed {FILE*f;long size;size_t allocated;bool failed,mp3_open;PlzCompressedKind kind;drmp3 mp3;drflac*flac;PlzVorbis*vorbis;};
static void*codec_malloc(size_t n,void*x){PlzCompressed*c=x;if(!n||n>ALLOC_LIMIT-c->allocated)return NULL;Header*h=malloc(sizeof *h+n);if(!h)return NULL;h->bytes=n;c->allocated+=n;return h+1;}
static void codec_free(void*p,void*x){if(p){PlzCompressed*c=x;Header*h=(Header*)p-1;c->allocated-=h->bytes;free(h);}}
static void*codec_realloc(void*p,size_t n,void*x){if(!p)return codec_malloc(n,x);if(!n){codec_free(p,x);return NULL;}PlzCompressed*c=x;Header*h=(Header*)p-1;size_t old=h->bytes;if(n>ALLOC_LIMIT-(c->allocated-old))return NULL;h=realloc(h,sizeof *h+n);if(!h)return NULL;h->bytes=n;c->allocated=c->allocated-old+n;return h+1;}
static size_t read_cb(void*x,void*out,size_t n){PlzCompressed*c=x;long at=ftell(c->f);if(at<0||at>c->size){c->failed=true;return 0;}size_t left=(size_t)(c->size-at);if(n>left)n=left;size_t got=fread(out,1,n,c->f);if(got!=n)c->failed=true;return got;}
static bool seek_cb(void*x,int offset,int origin){PlzCompressed*c=x;long base=origin==0?0:origin==2?c->size:ftell(c->f);int64_t to=(int64_t)base+offset;if(base<0||to<0||to>c->size)return false;if(fseek(c->f,(long)to,SEEK_SET)){c->failed=true;return false;}return true;}
static drmp3_bool32 mp3_seek(void*x,int off,drmp3_seek_origin o){return seek_cb(x,off,(int)o);}
static drflac_bool32 flac_seek(void*x,int off,drflac_seek_origin o){return seek_cb(x,off,(int)o);}
static drmp3_bool32 mp3_tell(void*x,drmp3_int64*out){PlzCompressed*c=x;long at=ftell(c->f);if(at<0){c->failed=true;return DRMP3_FALSE;}*out=at;return DRMP3_TRUE;}
static drflac_bool32 flac_tell(void*x,drflac_int64*out){PlzCompressed*c=x;long at=ftell(c->f);if(at<0){c->failed=true;return DRFLAC_FALSE;}*out=at;return DRFLAC_TRUE;}
static uint32_t be32(const unsigned char*p){return (uint32_t)p[0]<<24|(uint32_t)p[1]<<16|(uint32_t)p[2]<<8|p[3];}
static bool at(FILE*f,long p,void*b,size_t n){return !fseek(f,p,SEEK_SET)&&fread(b,1,n,f)==n;}
static bool rate_ok(unsigned rate){return rate>=8000u&&rate<=48000u;}
/* Validate every compressed MPEG layer III frame boundary and constant stream
 * geometry. Reject free-format, junk/interleaved streams, truncated tails or
 * unsupported tags before the decoder consumes them. No whole-file buffer. */
static bool mp3_geometry(FILE*f,long end,unsigned*rate,unsigned*channels,uint64_t*nominal){
 unsigned char h[10];long p=0;uint64_t frames=0;unsigned count=0;
 if(end<10||!at(f,0,h,10))return false;
 if(!memcmp(h,"ID3",3)){if(h[3]<2||h[3]>4||h[4]==0xff||((h[6]|h[7]|h[8]|h[9])&0x80))return false;
  p=10+((long)h[6]<<21)+((long)h[7]<<14)+((long)h[8]<<7)+h[9];if(h[3]==4&&(h[5]&0x10))p+=10;
  if(p>META_LIMIT||p>end)return false;}
 if(end-p>=128&&at(f,end-128,h,3)&&!memcmp(h,"TAG",3))end-=128;
 static const unsigned rates[]={44100,48000,32000};
 static const unsigned br1[]={0,32,40,48,56,64,80,96,112,128,160,192,224,256,320,0};
 static const unsigned br2[]={0,8,16,24,32,40,48,56,64,80,96,112,128,144,160,0};
 while(p<end){
  if(++count>FRAME_LIMIT||end-p<4||!at(f,p,h,4))return false;
  uint32_t x=be32(h);unsigned v=(x>>19)&3u,layer=(x>>17)&3u,b=(x>>12)&15u,s=(x>>10)&3u;
  if((x&0xffe00000u)!=0xffe00000u||v==1||layer!=1||!b||b==15||s==3)return false;
  unsigned hz=rates[s]>>(v==3?0:v==2?1:2),ch=((x>>6)&3u)==3?1:2;
  unsigned bytes=((v==3?144000u:72000u)*(v==3?br1[b]:br2[b]))/hz+((x>>9)&1u);
  if(!rate_ok(hz)||bytes<4||bytes>(unsigned long)(end-p))return false;
  if(count==1){*rate=hz;*channels=ch;}else if(*rate!=hz||*channels!=ch)return false;
  frames+=v==3?1152:576;p+=bytes;
 }
 *nominal=frames;return count>0&&frames<=(uint64_t)*rate*MAX_SECONDS+10000u;
}
/* FLAC STREAMINFO is mandatory first block. Verify native geometry and bound
 * total metadata even when the codec would skip art/comments without reading. */
static bool flac_geometry(FILE*f,long size,unsigned*rate,unsigned*channels,uint64_t*total){
 unsigned char h[38];if(size<42||!at(f,0,h,4)||memcmp(h,"fLaC",4)||!at(f,4,h,38)||(h[0]&127u)!=0||h[1]||h[2]||h[3]!=34)return false;
 unsigned min=((unsigned)h[4]<<8)|h[5],max=((unsigned)h[6]<<8)|h[7];
 uint64_t g=((uint64_t)be32(h+14)<<32)|be32(h+18);
 *rate=(unsigned)(g>>44);*channels=(unsigned)((g>>41)&7u)+1;unsigned bits=(unsigned)((g>>36)&31u)+1;*total=g&UINT64_C(0xfffffffff);
 if(min<16||max<min||!rate_ok(*rate)||*channels>2||bits<8||bits>24||!*total||*total>(uint64_t)*rate*MAX_SECONDS)return false;
 long p=42;unsigned count=1;bool last=!!(h[0]&128u);
 while(!last){if(++count>128||p>size-4||!at(f,p,h,4))return false;last=!!(h[0]&128u);long n=((long)h[1]<<16)|((long)h[2]<<8)|h[3];if((h[0]&127u)==0||(h[0]&127u)==127||n>size-p-4)return false;p+=4+n;if(p>META_LIMIT)return false;}
 return p<size;
}
static void release(PlzCompressed*c,bool close_file){if(!c)return;if(c->mp3_open)drmp3_uninit(&c->mp3);if(c->flac)drflac_close(c->flac);plz_vorbis_close(c->vorbis);if(close_file)fclose(c->f);free(c);}
PlzCompressed*plz_compressed_open(FILE*f,long size,PlzCompressedKind kind,unsigned*rate,unsigned*channels,uint64_t*total){
 if(!f||size<12||size>COMPRESSED_LIMIT||!rate||!channels||!total)return NULL;
 unsigned hz=0,ch=0;uint64_t frames=0;
 if(kind==PLZ_COMPRESSED_MP3){if(!mp3_geometry(f,size,&hz,&ch,&frames))return NULL;}
 else if(kind==PLZ_COMPRESSED_FLAC){if(!flac_geometry(f,size,&hz,&ch,&frames))return NULL;}
 else if(kind!=PLZ_COMPRESSED_VORBIS)return NULL;
 if(fseek(f,0,SEEK_SET))return NULL;
 PlzCompressed*c=calloc(1,sizeof *c);if(!c)return NULL;c->f=f;c->size=size;c->kind=kind;
 if(kind==PLZ_COMPRESSED_MP3){drmp3_allocation_callbacks a={c,codec_malloc,codec_realloc,codec_free};
  c->mp3_open=!!drmp3_init(&c->mp3,read_cb,mp3_seek,mp3_tell,NULL,c,&a);
  if(!c->mp3_open||c->mp3.sampleRate!=hz||c->mp3.channels!=ch){release(c,false);return NULL;}
  uint64_t actual=drmp3_get_pcm_frame_count(&c->mp3);
  if(!actual||actual>frames||frames-actual>10000u||actual>(uint64_t)hz*MAX_SECONDS||c->failed){release(c,false);return NULL;}
  frames=actual;
 }else if(kind==PLZ_COMPRESSED_FLAC){drflac_allocation_callbacks a={c,codec_malloc,codec_realloc,codec_free};
  c->flac=drflac_open(read_cb,flac_seek,flac_tell,c,&a);
  if(!c->flac||c->flac->sampleRate!=hz||c->flac->channels!=ch||c->flac->totalPCMFrameCount!=frames||c->failed){release(c,false);return NULL;}
 }else{c->vorbis=plz_vorbis_open(f,size,&hz,&ch,&frames);if(!c->vorbis){release(c,false);return NULL;}}
 *rate=hz;*channels=ch;*total=frames;return c;
}
void plz_compressed_close(PlzCompressed*c){release(c,true);}
bool plz_compressed_seek(PlzCompressed*c,uint64_t frame){return c&&!c->failed&&(c->kind==PLZ_COMPRESSED_MP3?!!drmp3_seek_to_pcm_frame(&c->mp3,frame):c->kind==PLZ_COMPRESSED_FLAC?!!drflac_seek_to_pcm_frame(c->flac,frame):plz_vorbis_seek(c->vorbis,frame))&&!c->failed;}
size_t plz_compressed_read(PlzCompressed*c,int16_t*out,size_t n){if(!c||!out||n>1024||c->failed)return 0;uint64_t k=c->kind==PLZ_COMPRESSED_MP3?drmp3_read_pcm_frames_s16(&c->mp3,n,out):c->kind==PLZ_COMPRESSED_FLAC?drflac_read_pcm_frames_s16(c->flac,n,out):plz_vorbis_read(c->vorbis,out,n);return c->failed||k>n?0:(size_t)k;}
bool plz_compressed_failed(const PlzCompressed*c){return !c||c->failed;}

bool plz_compressed_tags(PlzCompressed*c,PlzTrackTags*out){
 if(!c||!out)return false;
 return plz_track_tags(c->f,c->size,c->kind==PLZ_COMPRESSED_MP3?PLZ_TAG_MP3:c->kind==PLZ_COMPRESSED_FLAC?PLZ_TAG_FLAC:PLZ_TAG_VORBIS,out);
}
