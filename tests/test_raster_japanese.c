/* SPDX-License-Identifier: ISC
 * Focused full generated-glyph audit using actual raster implementation. */
#include "../src/ui/raster.c"
#include "../src/core/library.h"
#include "../src/discovery/nro_metadata.h"
#include <unistd.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static void draw(PlzRaster*r,const char*text){
 plz_raster_clear(r,0xffffff);
 PlzPaint p=plz_raster_paint(r);
 p.text(p.ctx,(PlzRect){20,24,1240,82},48,0x18202c,PLZ_TEXT_LEFT,text);
}
static void le(unsigned char*p,uint64_t value,unsigned n){for(unsigned i=0;i<n;i++)p[i]=(unsigned char)(value>>(8*i));}
static void metadata_nro(void){
 const char*title="ゼルダの伝説 時のオカリナ";
 const char*publisher="日本語のメーカー";
 unsigned char file[128+56+0x4000]={0};memcpy(file+16,"NRO0",4);le(file+24,128,4);
 unsigned char*a=file+128;memcpy(a,"ASET",4);le(a+24,56,8);le(a+32,0x4000,8);
 memcpy(a+56,title,strlen(title));memcpy(a+56+0x200,publisher,strlen(publisher));
 char path[]="/tmp/plz-japanese-nacp-XXXXXX";int fd=mkstemp(path);assert(fd>=0);
 FILE*f=fdopen(fd,"wb");assert(f&&fwrite(file,1,sizeof file,f)==sizeof file&&!fclose(f));
 PlzNroMetadata m;
 assert(plz_nro_metadata_read(path,&m,NULL,0,NULL)&&!strcmp(m.name,title)&&!strcmp(m.publisher,publisher));
 assert(unlink(path)==0);
}
static uint64_t ink(const unsigned char*p,size_t n){uint64_t count=0;for(size_t i=0;i<n;i+=4)if(p[i]<250)count++;return count;}
int main(int argc,char**argv){
 metadata_nro();
 assert(PLZ_JP_COUNT>=7000);
 size_t drawn=0,kanji=0;
 uint8_t alpha[GLYPH_MAX*GLYPH_MAX];
 for(size_t i=0;i<PLZ_JP_COUNT;i++){
  const PlzGlyph*g=&plz_jp_rows[i].glyph;
  assert(g->em==24&&g->offset==i);
  if(i)assert(plz_jp_rows[i-1].glyph.cp<g->cp);
  /* Latin overlap still uses the original face; Japanese lookup matches. */
  if(g->cp>=0x3000)assert(glyph(g->cp)==g);
  assert(unpack(g,alpha));
  if(g->cp>=0x4e00&&g->cp<=0x9fff)kanji++;
  if(g->w&&g->h){
   bool nonzero=false;
   for(size_t j=0;j<(size_t)g->w*g->h;j++){assert(alpha[j]%85==0);if(alpha[j])nonzero=true;}
   if(nonzero)drawn++;
  }
 }
 assert(kanji>=6355&&drawn>=7000);
 const char original[]="ゼルダの伝説 時のオカリナ / 日本語・漢字 あいうえお カタカナ 髙﨑𠮷";
 char metadata[256];
 plz_display_text(metadata,sizeof metadata,original,sizeof original);
 assert(strstr(metadata,"ゼルダの伝説 時のオカリナ")&&strstr(metadata,"日本語・漢字")&&strstr(metadata,"髙﨑𠮷"));
 assert(!strchr(metadata,'?'));
 const size_t n=1280u*720u*4u;
 unsigned char*pixels=malloc(n),*questions=malloc(n);assert(pixels&&questions);
 PlzRaster r;assert(plz_raster_init(&r,pixels,1280*4,1280,720));
 draw(&r,"??????");memcpy(questions,pixels,n);
 draw(&r,"日本語漢字");assert(memcmp(pixels,questions,n)&&ink(pixels,n)>1000);
 draw(&r,"𠮷");uint64_t supplementary=ink(pixels,n);assert(supplementary>100);
 draw(&r,"?");assert(ink(pixels,n)!=supplementary);
 const uint32_t samples[]={0x65e5,0x672c,0x6f22,0x5b57,0x3042,0x30a2,0x9ad9,0x20bb7,0x2013,0x2014,0x2026,0x2018,0x2019,0x201c,0x201d};
 for(size_t i=0;i<sizeof samples/sizeof samples[0];i++)assert(glyph(samples[i])->cp==samples[i]);
 draw(&r,metadata);
 assert(ink(pixels,n)>3000);
 if(argc==2){FILE*f=fopen(argv[1],"wb");assert(f);fprintf(f,"P6\n1280 720\n255\n");for(size_t i=0;i<n;i+=4)assert(fwrite(pixels+i,1,3,f)==3);assert(fclose(f)==0);}
 free(pixels);free(questions);
 printf("Japanese raster: %u glyphs, %zu rendered nonempty, %zu unified kanji; exact UTF-8 metadata incl U+20BB7, actual paint PASS\n",PLZ_JP_COUNT,drawn,kanji);
}
