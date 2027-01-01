/* SPDX-License-Identifier: ISC */
#include "time_capsule_view.h"
#include "raster.h"
#include <stdio.h>
#include <stdlib.h>
int main(int argc,char**argv){
    if(argc!=2)return 2;
    const int w=1920,h=1080;unsigned char*rgba=malloc((size_t)w*h*4);PlzRaster raster;PlzHistoryView v;
    if(!rgba||!plz_raster_init(&raster,rgba,(size_t)w*4,w,h)||!plz_history_view_open(&v)){free(rgba);return 1;}
    PlzPaint paint=plz_raster_paint(&raster);
    for(unsigned screen=0;screen<2;screen++){v.source_details=screen!=0;plz_history_view_paint(&v,&paint,PLZ_SWITCH_2,NULL);char path[512];
        int n=snprintf(path,sizeof path,"%s/time-capsule-%s.ppm",argv[1],screen?"source":"summary");if(n<0||(size_t)n>=sizeof path){free(rgba);return 1;}
        FILE*f=fopen(path,"wb");if(!f){free(rgba);return 1;}fprintf(f,"P6\n%d %d\n255\n",w,h);
        for(size_t i=0;i<(size_t)w*h;i++)if(fwrite(rgba+i*4,1,3,f)!=3){fclose(f);free(rgba);return 1;}
        if(fclose(f)){free(rgba);return 1;}
    }
    free(rgba);return 0;
}
