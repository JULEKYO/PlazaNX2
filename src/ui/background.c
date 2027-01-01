/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "background.h"
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdint.h>
#include <limits.h>
#define STBI_NO_STDIO
#include "../../third_party/stb/stb_image.h"
#define BACKGROUND_INPUT_MAX (8u*1024u*1024u)
#define BACKGROUND_DIM_MAX 2048u
void plz_background_free(PlzBackground*b){if(b){free(b->rgba);b->rgba=NULL;b->w=b->h=0;}}
static unsigned sample(const uint8_t*p,unsigned w,unsigned h,unsigned x,unsigned y,unsigned dw,unsigned dh,unsigned ch){
 int64_t sx=(int64_t)(2*x+1)*w*128/dw-128,sy=(int64_t)(2*y+1)*h*128/dh-128;
 if(sx<0)sx=0;
 if(sy<0)sy=0;
 if(sx>(int64_t)(w-1)*256)sx=(int64_t)(w-1)*256;
 if(sy>(int64_t)(h-1)*256)sy=(int64_t)(h-1)*256;
 unsigned ix=(unsigned)(sx/256),iy=(unsigned)(sy/256),nx=ix+1<w?ix+1:ix,ny=iy+1<h?iy+1:iy,fx=(unsigned)(sx%256),fy=(unsigned)(sy%256);
 unsigned a=(unsigned)p[((size_t)iy*w+ix)*4+ch]*(256-fx)+(unsigned)p[((size_t)iy*w+nx)*4+ch]*fx;
 unsigned b=(unsigned)p[((size_t)ny*w+ix)*4+ch]*(256-fx)+(unsigned)p[((size_t)ny*w+nx)*4+ch]*fx;
 return (a*(256-fy)+b*fy+32768)/65536;
}
bool plz_background_load(PlzBackground*b,const char*path,unsigned tw,unsigned th){
 if(!b||!path||!tw||!th||tw>BACKGROUND_DIM_MAX||th>BACKGROUND_DIM_MAX)return false;
 int flags=O_RDONLY;
#ifdef O_NOFOLLOW
 flags|=O_NOFOLLOW;
#endif
 int fd=open(path,flags);if(fd<0)return false;struct stat st;if(fstat(fd,&st)||!S_ISREG(st.st_mode)||st.st_size<=0||st.st_size>BACKGROUND_INPUT_MAX){close(fd);return false;}
 FILE*f=fdopen(fd,"rb");if(!f){close(fd);return false;}size_t n=(size_t)st.st_size;
 unsigned char*input=malloc(n);if(!input){fclose(f);return false;}
 bool ok=fread(input,1,n,f)==n&&!ferror(f);if(fclose(f))ok=false;
 if(!ok){free(input);return false;}
 int w,h,nc;
 if(!stbi_info_from_memory(input,(int)n,&w,&h,&nc)||w<=0||h<=0||w>(int)BACKGROUND_DIM_MAX||h>(int)BACKGROUND_DIM_MAX){free(input);return false;}
 uint8_t*src=stbi_load_from_memory(input,(int)n,&w,&h,&nc,4);free(input);if(!src)return false;
 if(w<=0||h<=0||w>(int)BACKGROUND_DIM_MAX||h>(int)BACKGROUND_DIM_MAX){stbi_image_free(src);return false;}
 unsigned dw=tw,dh=th;if((uint64_t)tw*(unsigned)h>(uint64_t)th*(unsigned)w)dw=th*(unsigned)w/(unsigned)h;else dh=tw*(unsigned)h/(unsigned)w;
 if(!dw||!dh){stbi_image_free(src);return false;}
 uint8_t*fit=malloc((size_t)dw*dh*4);if(!fit){stbi_image_free(src);return false;}
 for(unsigned y=0;y<dh;y++)for(unsigned x=0;x<dw;x++)for(unsigned ch=0;ch<4;ch++)fit[((size_t)y*dw+x)*4+ch]=(uint8_t)sample(src,(unsigned)w,(unsigned)h,x,y,dw,dh,ch);
 stbi_image_free(src);plz_background_free(b);*b=(PlzBackground){fit,dw,dh};return true;
}
