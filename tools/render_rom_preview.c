/* SPDX-License-Identifier: ISC */
/* Host-only screenshot of a local/synthetic catalog. No emulator launched. */
#include "rom_view.h"
#include "raster.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int argc,char**argv){
    if(argc!=3)return 2;
    PlzRomCatalog*c=plz_rom_catalog_new(argv[1],NULL,0,500);if(!c)return 1;
    PlzRomScanState s;while((s=plz_rom_catalog_step(c,64))==PLZ_ROMSCAN_ACTIVE){}
    PlzRomPreferences*p=plz_rom_preferences_new();PlzRomView*v=plz_rom_view_new(c,p);
    if(!v||!plz_rom_view_sync(v,s))return 1;
    const int w=1920,h=1080;unsigned char*rgba=malloc((size_t)w*h*4);PlzRaster r;
    if(!rgba||!plz_raster_init(&r,rgba,(size_t)w*4,w,h))return 1;
    PlzPaint paint=plz_raster_paint(&r);
    for(int screen=0;screen<2;screen++){
        if(screen)plz_rom_view_command(v,PLZ_ROM_VIEW_OPEN);
        plz_rom_view_paint(v,&paint,PLZ_SWITCH_2,NULL);
        char out[1024];int n=snprintf(out,sizeof out,"%s/rom-%s.ppm",argv[2],screen?"entries":"folders");
        if(n<0||(size_t)n>=sizeof out)return 1;
        FILE*f=fopen(out,"wb");if(!f)return 1;
        fprintf(f,"P6\n%d %d\n255\n",w,h);
        for(size_t i=0;i<(size_t)w*h;i++)if(fwrite(rgba+i*4,1,3,f)!=3)return 1;
        if(fclose(f))return 1;
    }
    free(rgba);plz_rom_view_free(v);plz_rom_preferences_free(p);plz_rom_catalog_free(c);return 0;
}
