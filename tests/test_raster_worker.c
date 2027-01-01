/* SPDX-License-Identifier: ISC */
#include "raster_worker.h"
#include <assert.h>
#include <stdio.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <stdint.h>
typedef struct {atomic_uint seen[1024];uint32_t pattern[1024];unsigned generation;} Fixture;
static void band(const void*p,int first,int end){
 const Fixture*f=p;Fixture*mut=(Fixture*)f;
 for(int y=first;y<end;y++){
  assert(atomic_fetch_add_explicit(&mut->seen[y],1,memory_order_relaxed)==0);
  mut->pattern[y]=(uint32_t)y^f->generation;
 }
}
int main(void){
 assert(!plz_raster_worker_run(NULL,band,NULL,0,1,2));
 PlzRasterWorker*w=plz_raster_worker_open();assert(w);
 for(unsigned run=1;run<=300;run++){
  Fixture f={.generation=run};
  for(unsigned i=0;i<1024;i++)atomic_init(&f.seen[i],0);
  int split=1+(int)(run*31%1022);
  assert(plz_raster_worker_run(w,band,&f,0,split,1024));
  for(unsigned i=0;i<1024;i++)assert(atomic_load(&f.seen[i])==1&&f.pattern[i]==(i^run));
 }
 PlzRasterWorkerStats s=plz_raster_worker_stats(w);
 assert(s.available&&s.submitted==300&&s.completed==300);
 assert(!plz_raster_worker_run(w,band,&s,1,1,2));
 plz_raster_worker_close(w);
 puts("PASS persistent worker 300 synchronous disjoint row-band generations, exact once, zero retained context");
}
