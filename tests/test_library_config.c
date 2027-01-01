#define _POSIX_C_SOURCE 200809L
#include "library.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#define PRIMARY "plz-library.v1"
#define BACKUP PRIMARY ".bak"
#define TEMP PRIMARY ".tmp"
#define BACKUP_TEMP PRIMARY ".bak.tmp"
static void path(char*out,const char*d,const char*n){assert(snprintf(out,512,"%s/%s",d,n)<512);}
static void bytes(const char*p,const unsigned char*b,size_t n){FILE*f=fopen(p,"wb");assert(f&&fwrite(b,1,n,f)==n&&!fclose(f));}
static unsigned char *readall(const char*p,size_t*n){FILE*f=fopen(p,"rb");assert(f&&!fseek(f,0,SEEK_END));long len=ftell(f);assert(len>=0&&!fseek(f,0,SEEK_SET));*n=(size_t)len;unsigned char*b=malloc(*n?*n:1);assert(b&&fread(b,1,*n,f)==*n&&!fclose(f));return b;}
static uint32_t u32(const unsigned char*b){return (uint32_t)b[0]|((uint32_t)b[1]<<8)|((uint32_t)b[2]<<16)|((uint32_t)b[3]<<24);}
static void put32(unsigned char*b,uint32_t v){for(int i=0;i<4;i++)b[i]=(unsigned char)(v>>(i*8));}
static void fixcrc(unsigned char*b,size_t n){uint32_t c=UINT32_MAX;for(size_t i=0;i<n-4;i++){c^=b[i];for(int j=0;j<8;j++)c=(c>>1)^((0u-(c&1u))&0xedb88320u);}put32(b+n-4,c^UINT32_MAX);}
static void assert_sentinel(PlzLibrary*l){assert(plz_entry_count(l)==1&&!strcmp(plz_entry_at(l,0)->name,"sentinel"));}
static void reject_in_dir(const char*d,const char*p,unsigned char*b,size_t n,PlzLibrary*l){fixcrc(b,n);bytes(p,b,n);assert(plz_library_load(l,d)==PLZ_CONFIG_INVALID);assert_sentinel(l);}
int main(void){
 char dir[]="/tmp/plaza-config-XXXXXX";assert(mkdtemp(dir));char p[512],bak[512],tmp[512],btmp[512],outside[512];
 path(p,dir,PRIMARY);path(bak,dir,BACKUP);path(tmp,dir,TEMP);path(btmp,dir,BACKUP_TEMP);path(outside,dir,"other-save.bin");
 const char *a="sdmc:/switch/A.nro",*b="sdmc:/switch/B.nro";uint32_t f,g,deleted,after;
 const unsigned char marker[]={1,8,2,9,3};bytes(outside,marker,sizeof marker);
 PlzLibrary*l=plz_library_new(8),*loaded=plz_library_new(8),*sentinel=plz_library_new(8);assert(l&&loaded&&sentinel);
 assert(plz_entry_discover(sentinel,"sdmc:/sentinel.nro","sentinel",PLZ_HOME_BREW)==PLZ_OK);
 assert(plz_library_load(sentinel,dir)==PLZ_CONFIG_MISSING);assert_sentinel(sentinel);
 assert(plz_folder_create(l,"Retro",0x112233,&f)==PLZ_OK);
 assert(plz_folder_create(l,"Tools",0xfedcba,&g)==PLZ_OK);
 assert(plz_folder_create(l,"Delete",0,&deleted)==PLZ_OK&&plz_folder_delete(l,deleted)==PLZ_OK);
 assert(plz_entry_discover(l,a,"A title",PLZ_HOME_BREW)==PLZ_OK);
 assert(plz_entry_discover(l,b,"B title",PLZ_HOME_BREW)==PLZ_OK);
 assert(plz_entry_folder(l,a,g)==PLZ_OK&&plz_entry_favourite(l,a,true)==PLZ_OK&&plz_entry_hidden(l,b,true)==PLZ_OK);
 assert(plz_library_save(l,dir)==PLZ_CONFIG_OK);
 assert(plz_library_load(loaded,dir)==PLZ_CONFIG_OK);
 assert(plz_folder_at(loaded,0)->id==f&&plz_folder_at(loaded,0)->color==0x112233);
 assert(plz_folder_at(loaded,1)->id==g&&plz_entry_find(loaded,a)->folder==g&&plz_entry_find(loaded,a)->favourite&&plz_entry_find(loaded,b)->hidden);
 assert(!strcmp(plz_entry_find(loaded,a)->path,a)&&!strcmp(plz_entry_find(loaded,a)->name,"A title"));
 assert(plz_folder_create(loaded,"New",0,&after)==PLZ_OK&&after>deleted);
 PlzLibrary*tiny=plz_library_new(1);assert(tiny&&plz_library_load(tiny,dir)==PLZ_CONFIG_CAPACITY&&!plz_entry_count(tiny));plz_library_free(tiny);
 size_t n;unsigned char*good=readall(p,&n),*bad=malloc(n+1);assert(bad);
 /* Header 24 bytes; each folder record 12+name length. */
 size_t f1=24,f2=f1+12+u32(good+f1+8),e1=f2+12+u32(good+f2+8);
 size_t e2=e1+16+u32(good+e1+12)+4+u32(good+e1+16+u32(good+e1+12));
 memcpy(bad,good,n);put32(bad+8,2);reject_in_dir(dir,p,bad,n,sentinel);
 memcpy(bad,good,n);put32(bad+12,PLZ_FOLDER_MAX+1);reject_in_dir(dir,p,bad,n,sentinel);
 memcpy(bad,good,n);put32(bad+f2,f);reject_in_dir(dir,p,bad,n,sentinel);
 memcpy(bad,good,n);memcpy(bad+f2+12,"retro",5);reject_in_dir(dir,p,bad,n,sentinel);
 memcpy(bad,good,n);put32(bad+20,g);reject_in_dir(dir,p,bad,n,sentinel);
 memcpy(bad,good,n);put32(bad+e1+4,9999);reject_in_dir(dir,p,bad,n,sentinel);
 memcpy(bad,good,n);put32(bad+e1+8,4);reject_in_dir(dir,p,bad,n,sentinel);
 memcpy(bad,good,n);put32(bad+e1,99);reject_in_dir(dir,p,bad,n,sentinel);
 memcpy(bad,good,n);put32(bad+e1+12,PLZ_PATH_CAP);reject_in_dir(dir,p,bad,n,sentinel);
 memcpy(bad,good,n);bad[e1+16+6]=0;reject_in_dir(dir,p,bad,n,sentinel);
 memcpy(bad,good,n);memcpy(bad+e2+16,good+e1+16,strlen(a));bad[e2+16+strlen(a)-5]='a';reject_in_dir(dir,p,bad,n,sentinel);
 memcpy(bad,good,n);bad[n-5]^=1;bytes(p,bad,n);assert(plz_library_load(sentinel,dir)==PLZ_CONFIG_INVALID);assert_sentinel(sentinel);
 bytes(p,good,n-1);assert(plz_library_load(sentinel,dir)==PLZ_CONFIG_INVALID);assert_sentinel(sentinel);
 memcpy(bad,good,n);bad[n]=0;bytes(p,bad,n+1);assert(plz_library_load(sentinel,dir)==PLZ_CONFIG_INVALID);assert_sentinel(sentinel);
 assert(plz_library_save(l,dir)==PLZ_CONFIG_INVALID); /* no verified backup */
 bytes(p,good,n);assert(plz_folder_rename(l,g,"Changed")==PLZ_OK);
 assert(plz_library_save(l,dir)==PLZ_CONFIG_OK);
 size_t bn;unsigned char*prior=readall(bak,&bn);assert(bn==n&&!memcmp(prior,good,n));free(prior);
 bytes(p,marker,sizeof marker);assert(plz_library_load(loaded,dir)==PLZ_CONFIG_BACKUP);
 assert(!strcmp(plz_folder_at(loaded,1)->name,"Tools"));
 assert(plz_library_save(loaded,dir)==PLZ_CONFIG_OK);
 assert(plz_library_load(loaded,dir)==PLZ_CONFIG_OK);
 prior=readall(bak,&bn);assert(bn==n&&!memcmp(prior,good,n));free(prior);
 bytes(tmp,marker,sizeof marker);assert(plz_library_save(l,dir)==PLZ_CONFIG_IO);assert(!unlink(tmp));
 bytes(btmp,marker,sizeof marker);assert(plz_library_save(l,dir)==PLZ_CONFIG_IO);assert(!unlink(btmp));
 assert(!unlink(p));assert(!symlink(outside,p));assert(plz_library_save(l,dir)==PLZ_CONFIG_INVALID);assert(plz_library_load(loaded,dir)==PLZ_CONFIG_BACKUP);assert(!unlink(p));
 prior=readall(outside,&bn);assert(bn==sizeof marker&&!memcmp(prior,marker,bn));free(prior);
 /* V3 aliases preserve original discovered name, identity and user organization. */
 assert(plz_entry_alias(l,a,"My app")==PLZ_OK);
 assert(plz_entry_alias(l,a,"bad/path")==PLZ_INVALID);
 assert(plz_folder_color(l,g,0x33aabb)==PLZ_OK);
 assert(plz_folder_color(l,g,0xff000000)==PLZ_INVALID);
 assert(plz_entry_discover_installed(l,0x1234,"Installed game",PLZ_PLATFORM_SWITCH1)==PLZ_OK);
 assert(plz_entry_alias(l,"title:0000000000001234","Console game")==PLZ_OK);
 assert(plz_library_save(l,dir)==PLZ_CONFIG_OK);
 assert(plz_library_load(loaded,dir)==PLZ_CONFIG_OK);
 assert(plz_folder_at(loaded,1)->color==0x33aabb);
 assert(!strcmp(plz_entry_display_name(plz_entry_find(loaded,a)),"My app"));
 assert(!strcmp(plz_entry_find(loaded,a)->name,"A title")&&plz_entry_find(loaded,a)->favourite&&plz_entry_find(loaded,a)->folder==g);
 assert(!strcmp(plz_entry_display_name(plz_entry_find(loaded,b)),"B title"));
 assert(plz_entry_discover(loaded,a,"Refreshed metadata",PLZ_HOME_BREW)==PLZ_OK);
 assert(!strcmp(plz_entry_display_name(plz_entry_find(loaded,a)),"My app"));
 assert(!strcmp(plz_entry_display_name(plz_entry_find(loaded,"title:0000000000001234")),"Console game"));
 assert(plz_entry_alias(loaded,a,"")==PLZ_OK&&!strcmp(plz_entry_display_name(plz_entry_find(loaded,a)),"Refreshed metadata"));
 /* A valid CRC cannot make a malformed alias acceptable. */
 size_t v3n;unsigned char*v3=readall(p,&v3n);assert(!memcmp(v3,"PLZLIB03",8));
 size_t first=24;for(unsigned i=0;i<2;i++)first+=12+u32(v3+first+8);
 size_t ali=first+16+u32(v3+first+12);ali+=4+u32(v3+ali);assert(u32(v3+ali)==6);
 v3[ali+4]='/';fixcrc(v3,v3n);bytes(p,v3,v3n);assert(!unlink(bak));
 assert(plz_library_load(sentinel,dir)==PLZ_CONFIG_INVALID);assert_sentinel(sentinel);
 free(v3);assert(!unlink(p));bytes(p,good,n);assert(plz_library_load(loaded,dir)==PLZ_CONFIG_OK);
 assert(plz_library_save(l,dir)==PLZ_CONFIG_OK);assert(!unlink(p));
 /* V4 persists actual manual order, chosen sort and accepted request history. */
 assert(plz_library_set_sort(l,PLZ_SORT_RECENT)==PLZ_OK);
 assert(plz_entry_swap_order(l,a,b)==PLZ_OK&&plz_folder_swap_order(l,f,g)==PLZ_OK);
 assert(plz_entry_record_launch(l,a)==PLZ_OK&&plz_entry_record_launch(l,"title:0000000000001234")==PLZ_OK);
 assert(plz_library_save(l,dir)==PLZ_CONFIG_OK&&plz_library_load(loaded,dir)==PLZ_CONFIG_OK);
 assert(plz_library_sort_mode(loaded)==PLZ_SORT_RECENT);
 assert(plz_entry_find(loaded,a)->manual_order==2&&plz_entry_find(loaded,b)->manual_order==1);
 assert(plz_folder_at(loaded,0)->manual_order==2&&plz_folder_at(loaded,1)->manual_order==1);
 assert(plz_entry_find(loaded,a)->last_used==1&&plz_entry_find(loaded,"title:0000000000001234")->last_used==2);
 assert(plz_entry_record_launch(loaded,b)==PLZ_OK&&plz_entry_find(loaded,b)->last_used==3);
 assert(plz_entry_discover(loaded,"sdmc:/switch/C.nro","C",PLZ_HOME_BREW)==PLZ_OK&&plz_entry_find(loaded,"sdmc:/switch/C.nro")->manual_order==4);
 assert(plz_folder_delete(loaded,g)==PLZ_OK&&plz_folder_at(loaded,0)->manual_order==1);
 size_t v4n;unsigned char*v4=readall(p,&v4n);assert(!memcmp(v4,"PLZLIB04",8));
 size_t first_rank=28+12+u32(v4+28+8);put32(v4+first_rank,0);fixcrc(v4,v4n);bytes(p,v4,v4n);assert(!unlink(bak));
 assert(plz_library_load(sentinel,dir)==PLZ_CONFIG_INVALID);assert_sentinel(sentinel);
 free(v4);assert(!unlink(p));bytes(p,good,n);assert(plz_library_save(l,dir)==PLZ_CONFIG_OK);assert(!unlink(p));
 /* V5 keeps folder presentation independent of menu theme and prior order. */
 assert(plz_library_set_folder_style(l,1)==PLZ_OK&&plz_library_set_folder_style(l,2)==PLZ_INVALID);
 assert(plz_folder_icon(l,g,6)==PLZ_OK&&plz_folder_icon(l,g,PLZ_FOLDER_ICON_COUNT)==PLZ_INVALID);
 assert(plz_library_save(l,dir)==PLZ_CONFIG_OK&&plz_library_load(loaded,dir)==PLZ_CONFIG_OK);
 assert(plz_library_folder_style(loaded)==1&&plz_folder_at(loaded,1)->icon==6&&plz_folder_at(loaded,1)->manual_order==1);
 assert(plz_entry_find(loaded,a)->last_used==1&&plz_entry_find(loaded,a)->manual_order==2);
 size_t v5n;unsigned char*v5=readall(p,&v5n);assert(!memcmp(v5,"PLZLIB05",8));
 put32(v5+28,2);fixcrc(v5,v5n);bytes(p,v5,v5n);assert(!unlink(bak));
 assert(plz_library_load(sentinel,dir)==PLZ_CONFIG_INVALID);assert_sentinel(sentinel);
 free(v5);assert(!unlink(p));bytes(p,good,n);assert(plz_library_save(l,dir)==PLZ_CONFIG_OK);assert(!unlink(p));
 free(good);free(bad);plz_library_free(l);plz_library_free(loaded);plz_library_free(sentinel);
 char corrupt[512];path(corrupt,dir,PRIMARY ".corrupt");prior=readall(corrupt,&bn);assert(bn==sizeof marker&&!memcmp(prior,marker,bn));free(prior);
 assert(!unlink(corrupt)&&!unlink(bak)&&!unlink(outside)&&!rmdir(dir));
 puts("PASS versioned config roundtrip, stable IDs, CRC, validated duplicate/unknown fields, rollback, backup/recovery, exclusive temps, symlink/other-save guard");
 return 0;
}
