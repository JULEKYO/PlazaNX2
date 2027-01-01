#define _POSIX_C_SOURCE 200809L
#include "nro_metadata.h"
#include "icon_cache.h"
#include "icon_override.h"
#include <sys/stat.h>
#include "raster.h"
#include "icon_fixtures.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
static void le(unsigned char*p,uint64_t x,unsigned n){for(unsigned i=0;i<n;i++)p[i]=(unsigned char)(x>>(i*8));}
static bool reader(void*c,const PlzEntry*e,unsigned char*out,size_t cap,size_t*n){(void)e;unsigned*k=c;(*k)++;assert(cap>=sizeof jpeg);memcpy(out,jpeg,sizeof jpeg);*n=sizeof jpeg;return true;}
static const char*override_root;
static bool read_override(void*c,const PlzEntry*e,unsigned char*out,size_t cap,size_t*n){(void)c;return plz_icon_override_read(override_root,e,out,cap,n);}
static void progressive_cache(void){
 PlzIconCache*c=plz_icon_cache_new();assert(c);PlzIcon*ico=malloc(sizeof*ico);assert(ico&&plz_icon_decode(png,sizeof png,ico));
 PlzEntry*items=calloc(80,sizeof*items);const PlzEntry**entries=calloc(80,sizeof*entries);PlzVisualEntry*v=calloc(80,sizeof*v);assert(items&&entries&&v);
 for(size_t i=0;i<80;i++){snprintf(items[i].path,sizeof items[i].path,"sdmc:/switch/app%zu.nro",i);items[i].icon_available=true;entries[i]=&items[i];}
 PlzMenuLayout l={.start=0,.selected=31,.visible=32};PlzIconJob j;
 assert(plz_icon_cache_request(c,&l,entries,v,80,true,&j)&&!strcmp(j.entry.path,items[31].path));
 plz_icon_cache_publish(c,&j,ico);
 for(size_t i=1;i<32;i++){assert(plz_icon_cache_request(c,&l,entries,v,80,true,&j));plz_icon_cache_publish(c,&j,ico);}
 assert(!plz_icon_cache_request(c,&l,entries,v,80,true,&j));for(size_t i=0;i<32;i++)assert(v[i].icon_w==7&&v[i].icon_h==21);
 /* Failed result is remembered even after its image slot would be evicted. */
 l.start=32;l.selected=32;l.visible=1;assert(plz_icon_cache_request(c,&l,entries,v,80,true,&j));plz_icon_cache_publish(c,&j,NULL);assert(!plz_icon_cache_request(c,&l,entries,v,80,true,&j));
 for(size_t i=33;i<80;i++){l.start=l.selected=i;assert(plz_icon_cache_request(c,&l,entries,v,80,true,&j));plz_icon_cache_publish(c,&j,ico);}
 l.start=l.selected=32;assert(!plz_icon_cache_request(c,&l,entries,v,80,true,&j));
 items[32].icon_available=false;assert(plz_icon_cache_request(c,&l,entries,v,80,true,&j));
 plz_icon_cache_clear(c);plz_icon_cache_publish(c,&j,ico);assert(plz_icon_cache_request(c,&l,entries,v,80,true,&j)&&!v[32].icon_rgba);
 plz_icon_cache_publish(c,&j,ico);plz_icon_cache_bind(c,&l,entries,v,80);assert(v[32].icon_w==7);
 free(items);free(entries);free(v);free(ico);plz_icon_cache_free(c);
}
int main(void){
 progressive_cache();
 char file[]="/tmp/plaza-nro-icon-XXXXXX";int fd=mkstemp(file);assert(fd>=0);
 size_t n=128+56+sizeof jpeg+0x4000;unsigned char*raw=calloc(1,n);assert(raw);
 memcpy(raw+16,"NRO0",4);le(raw+24,128,4);unsigned char*a=raw+128;memcpy(a,"ASET",4);
 le(a+8,56,8);le(a+16,sizeof jpeg,8);le(a+24,56+sizeof jpeg,8);le(a+32,0x4000,8);
 memcpy(a+56,jpeg,sizeof jpeg);unsigned char*m=a+56+sizeof jpeg;memcpy(m,"Test metadata",13);memcpy(m+0x200,"Sample maker",12);memcpy(m+0x3060,"1.2.3",5);
 FILE*f=fdopen(fd,"wb");assert(f&&fwrite(raw,1,n,f)==n&&!fclose(f));
 PlzNroMetadata meta;unsigned char buf[1024];size_t bytes=0;
 assert(plz_nro_metadata_read(file,&meta,buf,sizeof buf,&bytes)&&!strcmp(meta.name,"Test metadata")&&!strcmp(meta.publisher,"Sample maker")&&!strcmp(meta.version,"1.2.3")&&meta.icon_available&&bytes==sizeof jpeg&&!memcmp(buf,jpeg,bytes));
 PlzIcon*icon=malloc(sizeof*icon);assert(icon&&plz_icon_decode(buf,bytes,icon)&&icon->w==16&&icon->h==8&&icon->rgba[0]>220);
 assert(plz_icon_decode(png,sizeof png,icon)&&icon->w==7&&icon->h==21&&icon->rgba[3]==200);
 assert(!plz_icon_decode(buf,20,icon)&&!icon->w);
 le(a+8,UINT64_MAX,8);f=fopen(file,"wb");assert(f&&fwrite(raw,1,n,f)==n&&!fclose(f));assert(!plz_nro_metadata_read(file,&meta,buf,sizeof buf,&bytes));free(raw);unlink(file);
 PlzEntry e[2]={0};strcpy(e[0].path,"sdmc:/switch/a.nro");strcpy(e[1].path,"sdmc:/switch/b.nro");e[0].icon_available=e[1].icon_available=true;
 const PlzEntry*entries[]={&e[0],&e[1]};PlzVisualEntry v[2]={0};PlzMenuLayout layout;assert(plz_menu_layout(PLZ_SWITCH_2,2,0,&layout));
 PlzIconCache*c=plz_icon_cache_new();assert(c);unsigned reads=0;
 plz_icon_cache_page(c,&layout,entries,v,2,reader,&reads);assert(reads==1&&v[0].icon_rgba!=NULL&&v[1].icon_rgba==NULL);
 plz_icon_cache_page(c,&layout,entries,v,2,reader,&reads);assert(reads==2&&v[1].icon_rgba!=NULL);
 plz_icon_cache_page(c,&layout,entries,v,2,reader,&reads);assert(reads==2);
 uint8_t*pixels=malloc(1280*720*4);assert(pixels);PlzRaster r;assert(plz_raster_init(&r,pixels,1280*4,1280,720));plz_raster_clear(&r,0x001122);
 PlzPaint paint=plz_raster_paint(&r);paint.image(paint.ctx,(PlzRect){100,100,100,100},12,v[0].icon_rgba,v[0].icon_w,v[0].icon_h);
 assert(pixels[(150*1280+150)*4]>220); /* wide thumbnail fitted, not stretched */
 assert(pixels[(110*1280+150)*4]==0&&pixels[(110*1280+150)*4+1]==0x11);free(pixels);
 char dir[]="/tmp/plz-icon-XXXXXX";assert(mkdtemp(dir));override_root=dir;char sub[256],local[256];
 snprintf(sub,sizeof sub,"%s/icons",dir);assert(!mkdir(sub,0700));char key[65],upper[65];assert(plz_icon_key(e[0].path,key)&&plz_icon_key("SDMC:/SWITCH/A.NRO",upper)&&!strcmp(key,upper));
 snprintf(local,sizeof local,"%s/icons/%s.png",dir,key);f=fopen(local,"wb");assert(f&&fwrite(png,1,sizeof png,f)==sizeof png&&!fclose(f));
 e[0].icon_available=false;plz_icon_cache_clear(c);reads=0;
 plz_icon_cache_page_with_override(c,&layout,entries,v,2,reader,read_override,&reads);
 assert(reads==0&&v[0].icon_w==7&&v[0].icon_h==21);
 plz_icon_cache_page_with_override(c,&layout,entries,v,2,reader,read_override,&reads);assert(reads==1&&v[1].icon_w==16);
 assert(plz_icon_override_read(dir,&e[0],buf,sizeof buf,&bytes)&&bytes==sizeof png&&!memcmp(buf,png,bytes));
 f=fopen(local,"wb");assert(f&&fwrite("BAD",1,3,f)==3&&!fclose(f));e[0].icon_available=true;
 plz_icon_cache_clear(c);reads=0;plz_icon_cache_page_with_override(c,&layout,entries,v,2,reader,read_override,&reads);
 assert(reads==1&&v[0].icon_w==16);assert(!unlink(local));assert(!symlink("/dev/zero",local));assert(!plz_icon_override_read(dir,&e[0],buf,sizeof buf,&bytes));assert(!unlink(local)&&!rmdir(sub)&&!rmdir(dir));
 plz_icon_cache_free(c);free(icon);
 puts("PASS actual NRO ASET metadata and icon bytes, JPEG/PNG decode, corrupt offsets rejected, one visible decode/frame, aspect-fit pixel rendering");
}
