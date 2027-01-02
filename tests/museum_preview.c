/* SPDX-License-Identifier: ISC */
#include "time_capsule_view.h"
#include "raster.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
static void snapshot(PlzHistoryView *v,PlzRaster*r,PlzPaint*p,int style,const char*ext){
    plz_history_view_paint(v,p,(PlzStyle)style,NULL);
    char path[128];snprintf(path,sizeof path,"/tmp/museum-%d-%s.ppm",style,ext);
    FILE*f=fopen(path,"wb");assert(f);fprintf(f,"P6\n1280 720\n255\n");
    for(int y=0;y<720;y++)for(int x=0;x<1280;x++){uint8_t*q=r->pixels+y*r->stride+x*4;assert(q[3]==255);assert(fwrite(q,1,3,f)==3);}
    assert(!fclose(f));
}
int main(void){uint8_t*px=calloc(1280*720,4);assert(px);PlzRaster r;assert(plz_raster_init(&r,px,1280*4,1280,720));PlzPaint p=plz_raster_paint(&r);
    PlzHistoryView v;assert(plz_history_view_open(&v));
    for(int st=0;st<PLZ_STYLE_COUNT;st++){
        assert(plz_history_view_open(&v));snapshot(&v,&r,&p,st,"entrance");
        assert(plz_history_view_command(&v,PLZ_HVIEW_ACCEPT)==PLZ_HVIEW_STAY);
        snapshot(&v,&r,&p,st,"exhibit");
        assert(plz_history_view_command(&v,PLZ_HVIEW_SOURCE_DETAILS)==PLZ_HVIEW_STAY);
        snapshot(&v,&r,&p,st,"citation");
        assert(plz_history_view_command(&v,PLZ_HVIEW_BACK)==PLZ_HVIEW_STAY);
        assert(plz_history_view_command(&v,PLZ_HVIEW_BACK)==PLZ_HVIEW_STAY&&v.entrance);
        for(unsigned room=0;room<PLZ_HISTORY_ROOMS;room++){
            assert(plz_history_view_touch(&v,200+(int)room*294,400)==PLZ_HVIEW_STAY&&v.room==room);
            char name[16];snprintf(name,sizeof name,"room%u",room);
            snapshot(&v,&r,&p,st,name);assert(plz_history_view_command(&v,PLZ_HVIEW_BACK)==PLZ_HVIEW_STAY&&v.entrance);
        }
    }
    free(px);return 0;
}
