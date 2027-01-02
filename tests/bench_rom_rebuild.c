/* SPDX-License-Identifier: ISC
 * Metadata-only host ROM view benchmark. No ROM files, BIOS or loader. */
#define _POSIX_C_SOURCE 200809L
#include "rom_view.h"
#include "raster.h"
#include "sha256.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
typedef struct {PlzRomEntry*entries;size_t count;} Fixture;
static size_t lookups,accesses;
size_t __wrap_plz_rom_catalog_count(const PlzRomCatalog*c){return ((const Fixture*)c)->count;}
const PlzRomEntry*__wrap_plz_rom_catalog_at(const PlzRomCatalog*c,size_t i){const Fixture*f=(const Fixture*)c;assert(i<f->count);accesses++;return &f->entries[i];}
PlzRomStats __wrap_plz_rom_catalog_stats(const PlzRomCatalog*c){const Fixture*f=(const Fixture*)c;PlzRomStats st={.visited=f->count,.candidates=f->count};return st;}
const PlzRomPreference*__real_plz_rom_preference(const PlzRomPreferences*,const char*);
const PlzRomPreference*__wrap_plz_rom_preference(const PlzRomPreferences*p,const char*id){lookups++;return __real_plz_rom_preference(p,id);}
static uint64_t now(void){struct timespec t;assert(clock_gettime(CLOCK_THREAD_CPUTIME_ID,&t)==0);return (uint64_t)t.tv_sec*1000000000u+t.tv_nsec;}
static uint64_t hash_bytes(uint64_t h,const void*p,size_t n){const unsigned char*b=p;while(n--)h=(h^*b++)*UINT64_C(1099511628211);return h;}
static const char*names[]={"Archive Original Synthetic","Classic Sample","日本語 collection","Color Example","Łódź fixture","Adventure demonstration","Retro catalogue preview","Library showcase"};
static void generate(Fixture*f,PlzRomPreferences*p,size_t n){
 f->entries=calloc(n,sizeof*f->entries);assert(f->entries);f->count=n;
 for(size_t i=0;i<n;i++){PlzRomEntry*e=&f->entries[i];snprintf(e->title,sizeof e->title,"%s %04zu",names[i%8],n-i);snprintf(e->path,sizeof e->path,"sdmc:/roms/fixture_%04zu.synthetic",i);PlzSha256 h;unsigned char d[32];plz_sha256_init(&h);plz_sha256_update(&h,e->path,strlen(e->path));plz_sha256_final(&h,d);for(size_t z=0;z<32;z++)snprintf(e->id+2*z,3,"%02x",(unsigned)d[z]);
 e->status=i%21==0?PLZ_ROM_MALFORMED:i%17==0?PLZ_ROM_AMBIGUOUS:PLZ_ROM_RECOGNIZED;
 e->system=e->status!=PLZ_ROM_RECOGNIZED?PLZ_ROM_UNKNOWN:i%2?PLZ_ROM_NES:(PlzRomSystem)(1+i%(PLZ_ROM_SYSTEM_COUNT-1));
 e->bytes=1000+i;e->mtime=100+(int64_t)i;
 if(i%3==0)assert(plz_rom_preference_favourite(p,e->id,true)==PLZ_ROM_PREF_OK);
 if(i%5==0)assert(plz_rom_preference_pin(p,e->id,true)==PLZ_ROM_PREF_OK);
 }
 assert(plz_rom_preference_remember_console(p,PLZ_ROM_NES)==PLZ_ROM_PREF_OK);
}
static uint64_t hash_state(uint64_t h,PlzRomView*v){
 size_t count=plz_rom_view_count(v),idx=plz_rom_view_index(v);bool grid=plz_rom_view_grid(v);
 h=hash_bytes(h,&count,sizeof count);h=hash_bytes(h,&idx,sizeof idx);h=hash_bytes(h,&grid,sizeof grid);
 const PlzRomEntry*e=plz_rom_view_selected(v);if(e)h=hash_bytes(h,e->id,strlen(e->id));return h;
}
static uint64_t hash_rows(uint64_t h,PlzRomView*v){
 size_t count=plz_rom_view_count(v),idx=plz_rom_view_index(v);if(!plz_rom_view_selected(v))return hash_state(h,v);
 bool grid=plz_rom_view_grid(v);if(grid)assert(plz_rom_view_command(v,PLZ_ROM_VIEW_LAYOUT)==PLZ_ROM_VIEW_CHANGED);
 for(size_t i=0;i<idx;i++)assert(plz_rom_view_command(v,PLZ_ROM_VIEW_UP)==PLZ_ROM_VIEW_CHANGED);
 for(size_t i=0;i<count;i++){const PlzRomEntry*e=plz_rom_view_selected(v);assert(e);h=hash_bytes(h,e->id,strlen(e->id));if(i+1<count)assert(plz_rom_view_command(v,PLZ_ROM_VIEW_DOWN)==PLZ_ROM_VIEW_CHANGED);}
 for(size_t i=idx+1;i<count;i++)assert(plz_rom_view_command(v,PLZ_ROM_VIEW_UP)==PLZ_ROM_VIEW_CHANGED);
 if(grid)assert(plz_rom_view_command(v,PLZ_ROM_VIEW_LAYOUT)==PLZ_ROM_VIEW_CHANGED);
 assert(idx==plz_rom_view_index(v)&&grid==plz_rom_view_grid(v));return hash_state(h,v);
}
int main(void){
 static const char*const queries[]={"","synthetic","classic","日本語","no such result","000","catalogue","adventure"};
 size_t bytes=1920u*1080u*4u;unsigned char*pix=malloc(bytes);assert(pix);PlzRaster raster;assert(plz_raster_init(&raster,pix,1920u*4u,1920,1080));PlzPaint paint=plz_raster_paint(&raster);
 for(unsigned mode=0;mode<2;mode++){
 Fixture f={0};PlzRomPreferences*p=plz_rom_preferences_new();assert(p);generate(&f,p,mode?4096u:500u);PlzRomCatalog*c=(PlzRomCatalog*)&f;PlzRomView*v=plz_rom_view_new(c,p);assert(v&&plz_rom_view_console_focus(v)==PLZ_ROM_NES);
 uint64_t cpu=0,rows=UINT64_C(1469598103934665603),pixels=rows;size_t calls=0,look=0,visits=0;
 for(unsigned rep=0;rep<3;rep++)for(unsigned style=0;style<PLZ_STYLE_COUNT;style++)for(unsigned cat=0;cat<4;cat++){
  plz_rom_view_show_apps(v);assert(plz_rom_view_console_focus(v)==PLZ_ROM_NES);
  /* Select All, Favorite, Pinned or remembered NES, then enter. */
  for(unsigned i=cat;i<3;i++)assert(plz_rom_view_command(v,PLZ_ROM_VIEW_UP)==PLZ_ROM_VIEW_CHANGED);
  assert(plz_rom_view_command(v,PLZ_ROM_VIEW_OPEN)==PLZ_ROM_VIEW_CHANGED);
  if(plz_rom_view_grid(v)!=(style%2!=0))assert(plz_rom_view_command(v,PLZ_ROM_VIEW_LAYOUT)==PLZ_ROM_VIEW_CHANGED);
  for(unsigned q=0;q<sizeof queries/sizeof *queries;q++){
   lookups=accesses=0;uint64_t start=now();assert(plz_rom_view_query(v,queries[q]));cpu+=now()-start;calls++;look+=lookups;visits+=accesses;
   if(plz_rom_view_count(v))assert(plz_rom_view_command(v,PLZ_ROM_VIEW_PAGE_NEXT)==PLZ_ROM_VIEW_CHANGED);
   rows=hash_rows(rows,v);
   if(!rep&&(q==style||q==7)){plz_raster_clear(&raster,0x141d2a);plz_rom_view_paint(v,&paint,(PlzStyle)style,NULL);pixels=hash_bytes(pixels,pix,bytes);}
   /* Simulate a committed rebind with untouched metadata; selection must
      survive by stable ID (no file scanning, backend or load invoked). */
   lookups=accesses=0;start=now();assert(plz_rom_view_rebind(v,c,p,PLZ_ROMSCAN_DONE));cpu+=now()-start;calls++;look+=lookups;visits+=accesses;
   rows=hash_state(rows,v);
  }
  assert(plz_rom_view_command(v,PLZ_ROM_VIEW_CANCEL)==PLZ_ROM_VIEW_CHANGED);
  if(!rep){plz_raster_clear(&raster,0x141d2a);plz_rom_view_paint(v,&paint,(PlzStyle)style,NULL);pixels=hash_bytes(pixels,pix,bytes);}
 }
 printf("entries=%zu calls=%zu cpu=%.3f ms/event lookups=%zu access=%zu rows=%016llx raster=%016llx\n",f.count,calls,(double)cpu/(calls*1e6),look,visits,(unsigned long long)rows,(unsigned long long)pixels);
 plz_rom_view_free(v);plz_rom_preferences_free(p);free(f.entries);
 }
 free(pix);return 0;
}
