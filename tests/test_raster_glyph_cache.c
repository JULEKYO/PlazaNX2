/* SPDX-License-Identifier: ISC
 * Same pixels from cold/warm glyph cache and concurrent independent rasters. */
#define _POSIX_C_SOURCE 200809L
#include "raster.h"
#include <assert.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#define W 640
#define H 360
#define RUNS 80u
static const char*labels[]={"Plaza-NX2 / Accessibility", "Large readable text: 140%", "L / R Pages - Search", "Pchnąć w tę łódź jeża lub ośm skrzyń fig", "0123456789 ABCDEFGHIJKLMNOPQRSTUVWXYZ", "abcdefghijklmnopqrstuvwxyz  !?.,:;()", "Favourites / Recently added / All applications", "Long title that must not overflow this rectangle"};
static uint64_t hash(const uint8_t*p,size_t n){uint64_t h=UINT64_C(1469598103934665603);for(size_t i=0;i<n;i++)h=(h^p[i])*UINT64_C(1099511628211);return h;}
static uint64_t now(void){struct timespec t;assert(!clock_gettime(CLOCK_MONOTONIC,&t));return (uint64_t)t.tv_sec*UINT64_C(1000000000)+(uint64_t)t.tv_nsec;}
static uint64_t scene(PlzRaster*r,PlzPaint*p,unsigned variant){
 plz_raster_clear(r,0x263344);
 for(unsigned i=0;i<24;i++){int x=(int)(i%2)*620+15,y=(int)(i/2)*58+8;const char*s=labels[(i+variant)%8];p->text(p->ctx,(PlzRect){x,y,600,50},18+(int)(i%4)*4,0xeaf0ff,PLZ_TEXT_LEFT,s);}
 return hash(r->pixels,(size_t)W*H*4);
}
typedef struct{unsigned variant;uint64_t expected;} Test;
static void*run(void*arg){Test*t=arg;uint8_t*buf=malloc((size_t)W*H*4);assert(buf);PlzRaster r;assert(plz_raster_init(&r,buf,W*4,W,H));PlzPaint p=plz_raster_paint(&r);for(unsigned i=0;i<RUNS;i++)assert(scene(&r,&p,t->variant)==t->expected);free(buf);return NULL;}
int main(void){
 uint8_t*buf=malloc((size_t)W*H*4);assert(buf);PlzRaster r;assert(plz_raster_init(&r,buf,W*4,W,H));PlzPaint p=plz_raster_paint(&r);Test a={0,scene(&r,&p,0)},b={3,scene(&r,&p,3)};assert(a.expected!=b.expected);
 uint64_t start=now();for(unsigned i=0;i<RUNS;i++)assert(scene(&r,&p,0)==a.expected);double ms=(double)(now()-start)/(RUNS*1000000.0);free(buf);
 pthread_t t1,t2;assert(!pthread_create(&t1,NULL,run,&a)&&!pthread_create(&t2,NULL,run,&b));assert(!pthread_join(t1,NULL)&&!pthread_join(t2,NULL));
 printf("PASS glyph scene exact cold/warm/concurrent hashes %016llx %016llx; host text scene mean %.3f ms\n",(unsigned long long)a.expected,(unsigned long long)b.expected,ms);
}
