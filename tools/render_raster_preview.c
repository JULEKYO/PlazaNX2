/* SPDX-License-Identifier: ISC
 * Reproducible sample library render for public documentation. No game assets. */
#include "raster.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int argc,char**argv){
 if(argc!=2)return 2;
 const int w=1280,h=720;
 unsigned char*p=malloc((size_t)w*h*4);if(!p)return 1;
 PlzVisualEntry sample[]={
  {"File Manager","Homebrew",0x497baf,"FM",true},{"Audio Studio","Homebrew",0x745aaa,"AU",false},
  {"Retro Library","Virtual folder",0x9a6b45,"RL",true},{"Photo Viewer","Homebrew",0x4f9388,"PH",false},
  {"System Tools","Virtual folder",0x52667c,"ST",false},{"Puzzle Lab","Homebrew",0xc27765,"PL",false},
  {"Game Collection","Virtual folder",0x7d8f56,"GC",true},{"Clock","Homebrew",0x5a83b1,"CL",false},
  {"Media Library","Virtual folder",0x8b6a9c,"ML",false},{"Notes","Homebrew",0x9c8958,"N",false},
  {"Network Tools","Homebrew",0x427e86,"NT",false},{"Calculator","Homebrew",0x8a6c58,"C",false},
  {"Pixel Editor","Homebrew",0x9f6575,"PX",false},{"Local Games","Virtual folder",0x65865b,"LG",false},
  {"Utilities","Virtual folder",0x687d96,"U",false},{"Archive Browser","Homebrew",0x8c7798,"AB",false},
  {"Demo Gallery","Homebrew",0x478a8a,"DG",false},{"Workshop","Homebrew",0xb0834d,"W",false}
 };
 for(unsigned s=0;s<PLZ_STYLE_COUNT;s++){
  PlzRaster r;PlzMenuLayout l;
  if(!plz_raster_init(&r,p,(size_t)w*4,w,h)||!plz_menu_layout((PlzStyle)s,sizeof sample/sizeof sample[0],1,&l)){free(p);return 1;}
  plz_raster_clear(&r,0x141d2a);PlzPaint paint=plz_raster_paint(&r);
  plz_menu_paint(&l,NULL,sample,sizeof sample/sizeof sample[0],&paint);
  char path[512];int n=snprintf(path,sizeof path,"%s/style-%u.ppm",argv[1],s);
  if(n<=0||n>=(int)sizeof path){free(p);return 1;}
  FILE*f=fopen(path,"wb");if(!f){free(p);return 1;}
  fprintf(f,"P6\n%d %d\n255\n",w,h);
  for(size_t i=0;i<(size_t)w*h;i++)if(fwrite(p+i*4,1,3,f)!=3){fclose(f);free(p);return 1;}
  if(fclose(f)){free(p);return 1;}
 }
 free(p);return 0;
}
