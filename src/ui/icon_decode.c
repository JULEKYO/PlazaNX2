/* SPDX-License-Identifier: ISC */
#include "icon_decode.h"
#include <limits.h>
#include <string.h>
#define STBI_ONLY_JPEG
#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#define STBI_NO_HDR
#define STBI_NO_LINEAR
#define STBI_NO_SIMD
#define STBI_MAX_DIMENSIONS 2048
#define STB_IMAGE_IMPLEMENTATION
#include "../../third_party/stb/stb_image.h"
bool plz_icon_dimensions(const unsigned char*data,size_t size,unsigned*outw,unsigned*outh){
 if(!data||!outw||!outh||size<8||size>256u*1024u||size>INT_MAX)return false;
 int w,h,n;if(!stbi_info_from_memory(data,(int)size,&w,&h,&n)||w<=0||h<=0||w>1024||h>1024)return false;
 *outw=(unsigned)w;*outh=(unsigned)h;return true;
}
bool plz_icon_encoded_valid(const unsigned char*data,size_t size,bool full){
 if(!data||size<8||size>256u*1024u||size>INT_MAX)return false;
 int w,h,n;if(!stbi_info_from_memory(data,(int)size,&w,&h,&n)||w<=0||h<=0||w>1024||h>1024)return false;
 if(!full)return true;
 unsigned char*src=stbi_load_from_memory(data,(int)size,&w,&h,&n,4);if(!src)return false;
 stbi_image_free(src);return true;
}
bool plz_nacp_inflate_titles(const unsigned char*data,size_t size,unsigned char*out,size_t cap){
 if(!data||!out||size==0||size>0x2ffeu||cap!=0x6000u)return false;
 memset(out,0,cap);
 int n=stbi_zlib_decode_noheader_buffer((char*)out,(int)cap,(const char*)data,(int)size);
 if(n!=(int)cap){memset(out,0,cap);return false;}return true;
}
bool plz_icon_decode(const unsigned char*data,size_t size,PlzIcon*out){
 if(!out)return false;
 out->w=out->h=0;
 if(!data||size<8||size>256u*1024u||size>INT_MAX)return false;
 int w,h,n;if(!stbi_info_from_memory(data,(int)size,&w,&h,&n)||w<=0||h<=0||w>1024||h>1024)return false;
 unsigned char*src=stbi_load_from_memory(data,(int)size,&w,&h,&n,4);if(!src)return false;
 if(w<=0||h<=0||w>1024||h>1024){stbi_image_free(src);return false;}
 unsigned ow=(unsigned)w,oh=(unsigned)h;
 if(ow>PLZ_ICON_EDGE||oh>PLZ_ICON_EDGE){if(w>=h){ow=PLZ_ICON_EDGE;oh=(unsigned)h*PLZ_ICON_EDGE/(unsigned)w;}else{oh=PLZ_ICON_EDGE;ow=(unsigned)w*PLZ_ICON_EDGE/(unsigned)h;}}
 if(!ow)ow=1;
 if(!oh)oh=1;
 for(unsigned y=0;y<oh;y++)for(unsigned x=0;x<ow;x++){
  size_t from=((size_t)y*(unsigned)h/oh*(unsigned)w+(size_t)x*(unsigned)w/ow)*4;
  memcpy(out->rgba+((size_t)y*ow+x)*4,src+from,4);
 }
 out->w=ow;out->h=oh;stbi_image_free(src);return true;
}
