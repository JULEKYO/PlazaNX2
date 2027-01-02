/* SPDX-License-Identifier: ISC — optional host-rendered original museum preview. */
#include "time_capsule_view.h"
#include "raster.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
static void save(const PlzHistoryView*v,PlzRaster*r,const PlzPaint*p,const char*path){plz_history_view_paint(v,p,PLZ_SWITCH_2,NULL);FILE*f=fopen(path,"wb");assert(f);fprintf(f,"P6\n1280 720\n255\n");for(int y=0;y<720;y++)for(int x=0;x<1280;x++){uint8_t*q=r->pixels+y*r->stride+x*4;assert(q[3]==255&&fwrite(q,1,3,f)==3);}assert(!fclose(f));}
int main(void){uint8_t*px=calloc(1280*720,4);assert(px);PlzRaster r;assert(plz_raster_init(&r,px,1280*4,1280,720));PlzPaint p=plz_raster_paint(&r);PlzHistoryView v;assert(plz_history_view_open(&v));assert(plz_history_view_command(&v,PLZ_HVIEW_TIMELINE)==PLZ_HVIEW_STAY&&v.timeline);save(&v,&r,&p,"/tmp/plz-r65-timeline-first.ppm");for(unsigned i=0;i<5;i++)assert(plz_history_view_command(&v,PLZ_HVIEW_RIGHT)==PLZ_HVIEW_STAY);save(&v,&r,&p,"/tmp/plz-r65-timeline-selected.ppm");assert(plz_history_view_command(&v,PLZ_HVIEW_PLATFORM_NEXT)==PLZ_HVIEW_STAY);save(&v,&r,&p,"/tmp/plz-r65-timeline-source.ppm");plz_history_view_dispose(&v);free(px);}
