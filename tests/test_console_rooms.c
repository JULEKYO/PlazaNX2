/* SPDX-License-Identifier: ISC
   Host-only synthetic labels, no ROM images or emulator code. */
#include "../src/ui/rom_view.c"
#include "raster.h"
#include <assert.h>
static unsigned char pixels[720][1280][4];
static void write_frame(const char*dir,int system,int grid){
 char path[1024];int n=snprintf(path,sizeof path,"%s/%02d-%d.rgba",dir,system,grid);
 assert(n>0&&n<(int)sizeof path);
 FILE*f=fopen(path,"wb");assert(f);
 assert(fwrite(pixels,1,sizeof pixels,f)==sizeof pixels&&!fclose(f));
}
int main(int argc,char**argv){
 PlzRaster r;assert(plz_raster_init(&r,pixels,1280*4,1280,720));PlzPaint paint=plz_raster_paint(&r);
 const char*titles[]={"Night Drive","Orbit Rally","Snowline","Parcel Route","Last Exit","Sky Harbor","Neon Circuit"};
 PlzRomEntry games[7]={0};Row rows[7]={0};
 PlzRomPreferences*prefs=plz_rom_preferences_new();assert(prefs);
 for(int k=1;k<PLZ_ROM_SYSTEM_COUNT;k++){
  for(int i=0;i<7;i++){
   games[i].system=(PlzRomSystem)k;games[i].status=PLZ_ROM_RECOGNIZED;
   snprintf(games[i].id,sizeof games[i].id,"%064d",i+1);
   snprintf(games[i].title,sizeof games[i].title,"%s",titles[i]);games[i].bytes=1048576u;
   rows[i]=(Row){&games[i],i==2};
  }
  for(int grid=0;grid<2;grid++){
   PlzRomView v={.prefs=prefs,.category=k,.rows=rows,.count=7,.grid=grid};
   for(size_t i=0;i<page_size(&v);i++){
    PlzRect box=item_rect(&v,i);
    assert(box.x>=0&&box.y>=0&&box.x+box.w<=1280&&box.y+box.h<539);
    v.selected=(i+1)%page_size(&v);
    assert(plz_rom_view_touch(&v,box.x+box.w/2,box.y+box.h/2)==PLZ_ROM_VIEW_CHANGED);
    assert(v.selected==i);
   }
   v.selected=1;plz_rom_view_paint(&v,&paint,PLZ_SWITCH_2,NULL);
   if(argc>1)write_frame(argv[1],k,grid);
   v.selected=v.count=0;plz_rom_view_paint(&v,&paint,PLZ_SWITCH_2,NULL);
  }
 }
 plz_rom_preferences_free(prefs);
 puts("PASS console rooms, list/grid touch targets and empty states");
}
