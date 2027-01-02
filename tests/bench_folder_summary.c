/* SPDX-License-Identifier: ISC — in-memory metadata-only host benchmark. */
#define _POSIX_C_SOURCE 200809L
#include "library.h"
#include "menu_view.h"
#include "raster.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#define N 15u
static char names[N][64];static uint32_t ids[N];
static uint64_t now(void){struct timespec t;assert(clock_gettime(CLOCK_THREAD_CPUTIME_ID,&t)==0);return (uint64_t)t.tv_sec*1000000000u+t.tv_nsec;}
static uint64_t hash_bytes(uint64_t h,const void*p,size_t n){const unsigned char*b=p;while(n--)h=(h^*b++)*UINT64_C(1099511628211);return h;}
static PlzLibrary* make_fixture(size_t n){
 PlzLibrary*l=plz_library_new(n);assert(l);
 for(unsigned i=0;i<N-3;i++){snprintf(names[i],sizeof names[i],"Collection %02u",i);assert(plz_folder_create(l,names[i],0x526fa6,&ids[i])==PLZ_OK);}
 ids[N-3]=PLZ_FOLDER_AUTO_SWITCH1;ids[N-2]=PLZ_FOLDER_AUTO_SWITCH2;ids[N-1]=PLZ_FOLDER_AUTO_UNKNOWN;strcpy(names[N-3],"Switch games");strcpy(names[N-2],"Switch 2 games");strcpy(names[N-1],"Unknown games");
 for(size_t i=0;i<n;i++){char path[PLZ_PATH_CAP],title[PLZ_NAME_CAP];snprintf(title,sizeof title,"Fixture %zu",i);
 if(i%11==0){snprintf(path,sizeof path,"title:%016llx",(unsigned long long)(i+1));assert(plz_entry_discover_installed(l,i+1,title,i%2?PLZ_PLATFORM_SWITCH1:PLZ_PLATFORM_SWITCH2)==PLZ_OK);}
 else if(i%5==0){snprintf(path,sizeof path,i%37==0?"sdmc:/kaihen/bin/fixture_%zu.nsp":"sdmc:/roms/fixture_%zu/game.nup",i);assert(plz_entry_discover(l,path,title,i%37==0?PLZ_ARCHIVE_INVENTORY:PLZ_NUP_INVENTORY)==PLZ_OK);}
 else{snprintf(path,sizeof path,i%37==0?"sdmc:/switch/retroarch/cores/fixture_%zu_libretro.nro":"sdmc:/switch/fixture_%zu/nested/app.nro",i);assert(plz_entry_discover(l,path,title,PLZ_HOME_BREW)==PLZ_OK);}
 if(i%4!=0)assert(plz_entry_folder(l,path,ids[i%(N-3)])==PLZ_OK);
 if(i%17==0)assert(plz_entry_hidden(l,path,true)==PLZ_OK);
 if(i%13==0)assert(plz_entry_favourite(l,path,true)==PLZ_OK);
 }
 return l;
}
int main(void){
 const size_t bytes=1920u*1080u*4u;unsigned char*pix=malloc(bytes);assert(pix);PlzRaster raster;assert(plz_raster_init(&raster,pix,1920u*4u,1920,1080));PlzPaint paint=plz_raster_paint(&raster);
 for(unsigned k=0;k<2;k++){PlzLibrary*l=make_fixture(k?4096:500);uint64_t cpu=0,rows=UINT64_C(1469598103934665603),pixels=rows;size_t calls=0;
 PlzVisualEntry v[N];for(unsigned i=0;i<N;i++)v[i]=(PlzVisualEntry){names[i],"Virtual folder",0x526fa6,"F",false,NULL,0,0,1};
 /* Actual native menu layout: each newly projected page lazily resolves
    each visible folder summary once, then its count and preview geometry. */
 for(unsigned rep=0;rep<12;rep++)for(unsigned style=0;style<PLZ_STYLE_COUNT;style++)for(unsigned page=0;page<N;){PlzMenuLayout m;assert(plz_menu_layout((PlzStyle)style,N,page,&m));
  PlzFolderSummary sums[N];uint64_t start=now();for(unsigned j=0;j<m.visible;j++)assert(plz_folder_summary(l,ids[m.start+j],&sums[j]));cpu+=now()-start;calls+=m.visible;
  for(unsigned j=0;j<m.visible;j++){const PlzFolderSummary*s=&sums[j];rows=hash_bytes(rows,s,sizeof *s);for(size_t z=0;z<s->preview_count;z++){const PlzEntry*e=plz_entry_at(l,s->preview[z]);rows=hash_bytes(rows,e->path,strlen(e->path));}}
  if(!rep){plz_raster_clear(&raster,0x141d2a);plz_menu_paint(&m,NULL,v,N,&paint);
   for(unsigned j=0;j<m.visible;j++){PlzFolderDecorations d;const PlzFolderSummary*s=&sums[j];if(!plz_menu_folder_decorations(&m,j,s->visible_count,&d))continue;char count[30];snprintf(count,sizeof count,"%zu",s->visible_count);paint.rect(paint.ctx,d.badge,7,0x293345);paint.text(paint.ctx,d.badge,12,0xffffff,PLZ_TEXT_CENTER,count);
   for(size_t z=0;z<s->preview_count;z++)if(d.preview[z].w&&d.preview[z].h){const PlzEntry*e=plz_entry_at(l,s->preview[z]);uint32_t color=(uint32_t)hash_bytes(0,e->path,strlen(e->path))&0xffffff;paint.rect(paint.ctx,d.preview[z],2,color);}}
   pixels=hash_bytes(pixels,pix,bytes);}
  if(m.start+m.visible>=N)break;
  page=m.start+m.visible;
 }
 printf("entries=%zu calls=%zu cpu=%.3f ms/summary rows=%016llx pixels=%016llx\n",plz_entry_count(l),calls,(double)cpu/(calls*1e6),(unsigned long long)rows,(unsigned long long)pixels);plz_library_free(l);
 }
 free(pix);return 0;
}
