/* SPDX-License-Identifier: ISC
 * Reproducible sample library render for public documentation. No game assets. */
#include "raster.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int argc,char**argv){
 if(argc!=2)return 2;
 const int w=1920,h=1080;
 unsigned char*p=malloc((size_t)w*h*4);if(!p)return 1;
 PlzVisualEntry sample[]={
  {"File Manager","Homebrew",0x497baf,"FM",true,NULL,0,0,0},{"Audio Studio","Homebrew",0x745aaa,"AU",false,NULL,0,0,0},
  {"Retro Library","Virtual folder",0x9a6b45,"RL",true,NULL,0,0,1},{"Photo Viewer","Homebrew",0x4f9388,"PH",false,NULL,0,0,0},
  {"System Tools","Virtual folder",0x52667c,"ST",false,NULL,0,0,1},{"Puzzle Lab","Homebrew",0xc27765,"PL",false,NULL,0,0,0},
  {"Game Collection","Virtual folder",0x7d8f56,"GC",true,NULL,0,0,1},{"Clock","Homebrew",0x5a83b1,"CL",false,NULL,0,0,0},
  {"Media Library","Virtual folder",0x8b6a9c,"ML",false,NULL,0,0,1},{"Notes","Homebrew",0x9c8958,"N",false,NULL,0,0,0},
  {"Network Tools","Homebrew",0x427e86,"NT",false,NULL,0,0,0},{"Calculator","Homebrew",0x8a6c58,"C",false,NULL,0,0,0},
  {"Pixel Editor","Homebrew",0x9f6575,"PX",false,NULL,0,0,0},{"Local Games","Virtual folder",0x65865b,"LG",false,NULL,0,0,1},
  {"Utilities","Virtual folder",0x687d96,"U",false,NULL,0,0,1},{"Archive Browser","Homebrew",0x8c7798,"AB",false,NULL,0,0,0},
  {"Demo Gallery","Homebrew",0x478a8a,"DG",false,NULL,0,0,0},{"Workshop","Homebrew",0xb0834d,"W",false,NULL,0,0,0}
 };
 for(unsigned s=0;s<PLZ_STYLE_COUNT;s++){
  PlzRaster r;PlzMenuLayout l;
  if(!plz_raster_init(&r,p,(size_t)w*4,w,h)||!plz_menu_layout((PlzStyle)s,sizeof sample/sizeof sample[0],1,&l)){free(p);return 1;}
  plz_raster_clear(&r,0x141d2a);PlzPaint paint=plz_raster_paint(&r);
  l.category="Homebrew";l.dock_focus=true;l.dock_selected=5;plz_menu_paint_status(&l,NULL,sample,sizeof sample/sizeof sample[0],&paint,"21:05","Fri Jan 1","Battery 78%");
  char path[512];int n=snprintf(path,sizeof path,"%s/style-%u.ppm",argv[1],s);
  if(n<=0||n>=(int)sizeof path){free(p);return 1;}
  FILE*f=fopen(path,"wb");if(!f){free(p);return 1;}
  fprintf(f,"P6\n%d %d\n255\n",w,h);
  for(size_t i=0;i<(size_t)w*h;i++)if(fwrite(p+i*4,1,3,f)!=3){fclose(f);free(p);return 1;}
  if(fclose(f)){free(p);return 1;}
 }
 free(p);return 0;
}
