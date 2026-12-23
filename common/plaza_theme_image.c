/* SPDX-License-Identifier: ISC */
#include "plaza_theme_image.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <png.h>
#include <turbojpeg.h>
static bool valid(int w,int h,unsigned maxside,unsigned maxpixels){return w>0&&h>0&&(unsigned)w<=maxside&&(unsigned)h<=maxside&&(uint64_t)w*h<=maxpixels;}
bool plazaThemeImageLoad(const char*path,PlazaThemeImage*out,unsigned maxside,unsigned maxpixels){
    if(!path||!out)return false;
    *out=(PlazaThemeImage){0};
    FILE*f=fopen(path,"rb");if(!f)return false;long n=fseek(f,0,SEEK_END)==0?ftell(f):-1;
    if(n<8||n>16*1024*1024||fseek(f,0,SEEK_SET)){fclose(f);return false;}
    unsigned char*raw=malloc((size_t)n);if(!raw||fread(raw,1,(size_t)n,f)!=(size_t)n){free(raw);fclose(f);return false;}fclose(f);
    uint8_t*p=NULL;int w=0,h=0;bool ok=false;
    if(!png_sig_cmp(raw,0,8)){png_image image={0};image.version=PNG_IMAGE_VERSION;
        if(png_image_begin_read_from_memory(&image,raw,(size_t)n)&&image.width<=INT32_MAX&&image.height<=INT32_MAX&&valid((int)image.width,(int)image.height,maxside,maxpixels)){
            w=(int)image.width;h=(int)image.height;image.format=PNG_FORMAT_RGBA;
            p=malloc((size_t)w*h*4);if(p)ok=png_image_finish_read(&image,NULL,p,0,NULL)!=0;
        }png_image_free(&image);
    }else{tjhandle jpeg=tjInitDecompress();if(jpeg){int sub=0;
        if(!tjDecompressHeader2(jpeg,raw,(unsigned long)n,&w,&h,&sub)&&valid(w,h,maxside,maxpixels)){
            p=malloc((size_t)w*h*4);if(p)ok=!tjDecompress2(jpeg,raw,(unsigned long)n,p,w,0,h,TJPF_RGBA,TJFLAG_ACCURATEDCT);
        }tjDestroy(jpeg);}}
    free(raw);if(!ok){free(p);return false;}*out=(PlazaThemeImage){p,w,h};return true;
}
