#define _POSIX_C_SOURCE 200809L
#include "nup_metadata.h"
#include "sha256.h"
#include "scan.h"
#include "icon_fixtures.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
static void le(unsigned char*p,uint64_t x,unsigned n){for(unsigned i=0;i<n;i++)p[i]=(unsigned char)(x>>(8*i));}
static void hash_toc(unsigned char*raw,size_t n){PlzSha256 h;plz_sha256_init(&h);plz_sha256_update(&h,raw+128,n);plz_sha256_final(&h,raw+24);}
static size_t tlv(unsigned char*p,unsigned type,const unsigned char*b,size_t n){le(p,type,2);le(p+4,n,4);memcpy(p+8,b,n);return n+8;}
static void write_file(const char*p,const unsigned char*b,size_t n){FILE*f=fopen(p,"wb");assert(f&&fwrite(b,1,n,f)==n&&!fclose(f));}
typedef struct {unsigned found;bool base;} Found;
static void found(const PlzScanItem*i,void*c){Found*f=c;if(i->kind==PLZ_NUP_INVENTORY&&i->status==PLZ_HEADER_RECOGNIZED){assert(!strcmp(i->display_name,"Sample game")&&i->icon_available&&!i->content_only);f->found++;}}
static void platform_found(const PlzScanItem*i,void*c){if(i->kind==PLZ_NUP_INVENTORY&&i->status==PLZ_HEADER_RECOGNIZED){assert(i->platform==PLZ_PLATFORM_SWITCH2);(*(unsigned*)c)++;}}
static void verified_platform(void){
 char root[]="/tmp/plz-nup-platform-XXXXXX";assert(mkdtemp(root));char p[256];snprintf(p,sizeof p,"%s/Platform.nup",root);
 const size_t toc_len=232,blob=368,meta_size=0x4000+8,file_off=(blob+meta_size+15)&~(size_t)15,total=file_off+0x4000;
 unsigned char*raw=calloc(1,total);assert(raw);memcpy(raw,"NUP\1",4);le(raw+4,128,2);le(raw+6,1,2);le(raw+8,128,8);le(raw+16,toc_len,8);le(raw+56,blob,8);le(raw+64,total,8);le(raw+72,1,4);
 unsigned char*t=raw+128;memcpy(t,"TOC\1",4);le(t+4,1,4);le(t+8,1,8);le(t+16,1,8);le(t+24,220,8);le(t+32,12,8);
 unsigned char*pack=t+48;le(pack,0x1234,8);le(pack+12,UINT32_MAX,4);le(pack+16,UINT32_MAX,4);le(pack+32,blob,8);le(pack+40,meta_size,4);
 unsigned char*dir=t+112;le(dir+12,1,4);unsigned char*record=t+136;le(record+4,12,4);le(record+8,0x4000,8);le(record+16,file_off,8);le(record+24,0x4000,8);le(t+216,1,4);memcpy(t+220,"control.nacp",12);
 le(raw+blob,2,2);le(raw+blob+4,0x4000,4);unsigned char*nacp=raw+blob+8;PlzNroMetadata m;bool base=false;
 memcpy(nacp+2*0x300u,"Synthetic control title",23);memcpy(nacp+2*0x300u+0x200,"Synthetic publisher",19);memcpy(nacp+0x3060,"9.8.7",5);
 const unsigned char values[][2]={{3,1},{2,0},{0,0},{2,99},{2,1}};const PlzGamePlatform expected[]={PLZ_PLATFORM_SWITCH2,PLZ_PLATFORM_SWITCH1,PLZ_PLATFORM_UNKNOWN,PLZ_PLATFORM_UNKNOWN,PLZ_PLATFORM_SWITCH2};
 for(size_t i=0;i<sizeof values/sizeof*values;i++){
  nacp[0x3214]=values[i][0];nacp[0x3217]=values[i][1];memcpy(raw+file_off,nacp,0x4000);
  PlzSha256 h;plz_sha256_init(&h);plz_sha256_update(&h,nacp,0x4000);plz_sha256_final(&h,record+32);hash_toc(raw,toc_len);write_file(p,raw,total);
  assert(plz_nup_metadata_read(p,&m,NULL,0,NULL,&base)&&base&&m.platform==expected[i]);
  assert(!strcmp(m.name,"Synthetic control title")&&!strcmp(m.publisher,"Synthetic publisher")&&!strcmp(m.version,"9.8.7"));
 }
 /* Mutating TLV after TOC hash verification cannot establish platform. */
 nacp[0x3217]=0;write_file(p,raw,total);assert(plz_nup_metadata_read(p,&m,NULL,0,NULL,&base)&&m.platform==PLZ_PLATFORM_UNKNOWN&&!m.name[0]&&!m.publisher[0]&&!m.version[0]);
 nacp[0x3217]=1;memcpy(t+220,"wrong___.ncp",12);hash_toc(raw,toc_len);write_file(p,raw,total);assert(plz_nup_metadata_read(p,&m,NULL,0,NULL,&base)&&m.platform==PLZ_PLATFORM_UNKNOWN);
 memcpy(t+220,"control.nacp",12);hash_toc(raw,toc_len);write_file(p,raw,total-0x4000);assert(plz_nup_metadata_read(p,&m,NULL,0,NULL,&base)&&m.platform==PLZ_PLATFORM_SWITCH2); /* no game file extent required/read */
 unsigned seen=0;PlzScan*scan=plz_scan_new(root,0,0,platform_found,&seen);assert(scan);while(plz_scan_step(scan,8)==PLZ_SCAN_ACTIVE){}assert(seen==1);plz_scan_free(scan);
 free(raw);assert(!unlink(p)&&!rmdir(root));puts("PASS platform only from complete matching NACP hash in verified TOC, old zeros/unknown/tampered metadata remain unknown");
}

static size_t loc(unsigned char*p,const char*tag,const unsigned char*b,size_t n){size_t lang=strlen(tag);p[0]=(unsigned char)lang;memcpy(p+1,tag,lang);le(p+1+lang,n,4);memcpy(p+5+lang,b,n);return 5+lang+n;}
static void localized_metadata(void){
 char root[]="/tmp/plz-nup-localized-XXXXXX";assert(mkdtemp(root));char p[256];snprintf(p,sizeof p,"%s/Localized.nup",root);
 const size_t toc_len=136,blob=272;
 unsigned char raw[8192]={0},names[512]={0},icons[4096]={0},outimage[4096];PlzNroMetadata m;size_t outlen=0;bool base=false;
 memcpy(raw,"NUP\1",4);le(raw+4,128,2);le(raw+6,1,2);le(raw+8,128,8);le(raw+16,toc_len,8);le(raw+56,blob,8);le(raw+72,1,4);
 unsigned char*t=raw+128;memcpy(t,"TOC\1",4);le(t+4,1,4);le(t+8,1,8);le(t+24,toc_len,8);unsigned char*pack=t+48;le(pack,0x1234,8);le(pack+12,UINT32_MAX,4);le(pack+16,UINT32_MAX,4);le(pack+32,blob,8);
 const char*japanese="テスト";
 size_t n=loc(names,"ja",(const unsigned char*)japanese,strlen(japanese));
 size_t i=loc(icons,"ja",png,sizeof png);
 size_t used=tlv(raw+blob,9,names,n);used+=tlv(raw+blob+used,10,icons,i);
 le(pack+40,used,4);le(raw+64,blob+used,8);hash_toc(raw,toc_len);write_file(p,raw,blob+used);
 assert(plz_nup_metadata_read(p,&m,outimage,sizeof outimage,&outlen,&base)&&base&&!strcmp(m.name,japanese)&&m.icon_available&&outlen==sizeof png&&!memcmp(outimage,png,outlen));
 assert(plz_scan_read_nup_icon(root,"sdmc:/Localized.nup",outimage,sizeof outimage,&outlen)&&outlen==sizeof png);
 /* Deterministic English fallback regardless of record order and tag case. */
 size_t nja=n,ija=i;n+=loc(names+n,"EN-us",(const unsigned char*)"Synthetic EN",12);i+=loc(icons+i,"en-us",jpeg,sizeof jpeg);
 used=tlv(raw+blob,9,names,n);used+=tlv(raw+blob+used,10,icons,i);
 le(pack+40,used,4);le(raw+64,blob+used,8);hash_toc(raw,toc_len);write_file(p,raw,blob+used);
 assert(plz_nup_metadata_read(p,&m,outimage,sizeof outimage,&outlen,&base)&&!strcmp(m.name,"Synthetic EN")&&outlen==sizeof jpeg&&!memcmp(outimage,jpeg,outlen));
 /* Default metadata takes priority over localized values even when later. */
 size_t defaults=used;used+=tlv(raw+blob+used,5,(const unsigned char*)"Default title",13);used+=tlv(raw+blob+used,3,png,sizeof png);
 le(pack+40,used,4);le(raw+64,blob+used,8);hash_toc(raw,toc_len);write_file(p,raw,blob+used);
 assert(plz_nup_metadata_read(p,&m,outimage,sizeof outimage,&outlen,&base)&&!strcmp(m.name,"Default title")&&outlen==sizeof png);
 assert(plz_nup_metadata_read(p,&m,outimage,1,&outlen,&base)&&m.icon_available&&!outlen);
 /* Duplicate localized tags, repeated TLVs, empty tag, and overrun all fail closed. */
 size_t duplicate=n+loc(names+n,"en-US",(const unsigned char*)"Conflict",8);
 used=tlv(raw+blob,9,names,duplicate);le(pack+40,used,4);le(raw+64,blob+used,8);hash_toc(raw,toc_len);write_file(p,raw,blob+used);
 assert(!plz_nup_metadata_read(p,&m,outimage,sizeof outimage,&outlen,&base)&&!m.name[0]&&!outlen);
 used=tlv(raw+blob,9,names,nja);used+=tlv(raw+blob+used,9,names,nja);
 le(pack+40,used,4);le(raw+64,blob+used,8);hash_toc(raw,toc_len);write_file(p,raw,blob+used);assert(!plz_nup_metadata_read(p,&m,outimage,sizeof outimage,&outlen,&base));
 names[0]=0;used=tlv(raw+blob,9,names,nja);le(pack+40,used,4);le(raw+64,blob+used,8);hash_toc(raw,toc_len);write_file(p,raw,blob+used);assert(!plz_nup_metadata_read(p,&m,outimage,sizeof outimage,&outlen,&base));
 names[0]=2;le(names+3,UINT32_MAX,4);used=tlv(raw+blob,9,names,nja);le(pack+40,used,4);le(raw+64,blob+used,8);hash_toc(raw,toc_len);write_file(p,raw,blob+used);assert(!plz_nup_metadata_read(p,&m,outimage,sizeof outimage,&outlen,&base));
 /* Invalid image magic is not presented as usable artwork. */
 icons[7]=0;icons[8]=0;icons[9]=0;used=tlv(raw+blob,10,icons,ija);le(pack+40,used,4);le(raw+64,blob+used,8);hash_toc(raw,toc_len);write_file(p,raw,blob+used);assert(plz_nup_metadata_read(p,&m,outimage,sizeof outimage,&outlen,&base)&&!m.icon_available&&!outlen);
 (void)defaults;
 assert(!unlink(p)&&!rmdir(root));puts("PASS localized-only Japanese/English title and artwork, default precedence, case-insensitive duplicates, empty/overrun tag and malformed icon rejection");
}
int main(void){
 localized_metadata();
 verified_platform();
 static const unsigned char expected[]={0xba,0x78,0x16,0xbf,0x8f,0x01,0xcf,0xea,0x41,0x41,0x40,0xde,0x5d,0xae,0x22,0x23,0xb0,0x03,0x61,0xa3,0x96,0x17,0x7a,0x9c,0xb4,0x10,0xff,0x61,0xf2,0x00,0x15,0xad};
 PlzSha256 h;unsigned char dig[32];plz_sha256_init(&h);plz_sha256_update(&h,"a",1);plz_sha256_update(&h,"bc",2);plz_sha256_final(&h,dig);assert(!memcmp(dig,expected,32));
 char root[]="/tmp/plaza-nup-meta-XXXXXX";assert(mkdtemp(root));char p[256];snprintf(p,sizeof p,"%s/test.nup",root);
 unsigned char raw[2048]={0};const size_t toc_len=136,blob=272;
 memcpy(raw,"NUP\x01",4);le(raw+4,128,2);le(raw+6,1,2);le(raw+8,128,8);le(raw+16,toc_len,8);le(raw+56,blob,8);le(raw+72,1,4);
 unsigned char*t=raw+128;memcpy(t,"TOC\x01",4);le(t+4,1,4);le(t+8,1,8);le(t+24,toc_len,8);
 unsigned char*pack=t+48;le(pack,0x1234,8);le(pack+12,UINT32_MAX,4);le(pack+16,UINT32_MAX,4);le(pack+32,blob,8);
 size_t used=0;used+=tlv(raw+blob+used,5,(const unsigned char*)"Sample game",11);used+=tlv(raw+blob+used,6,(const unsigned char*)"Maker",5);used+=tlv(raw+blob+used,4,(const unsigned char*)"1.0",3);used+=tlv(raw+blob+used,3,png,sizeof png);
 le(pack+40,used,4);le(raw+64,blob+used,8);hash_toc(raw,toc_len);write_file(p,raw,blob+used);
 PlzNroMetadata m;unsigned char image[1024];size_t n=0;bool base=false;
 assert(plz_nup_metadata_read(p,&m,image,sizeof image,&n,&base)&&base&&!strcmp(m.name,"Sample game")&&!strcmp(m.publisher,"Maker")&&!strcmp(m.version,"1.0")&&n==sizeof png&&!memcmp(image,png,n));
 Found f={0};PlzScan*s=plz_scan_new(root,0,0,found,&f);assert(s);while(plz_scan_step(s,8)==PLZ_SCAN_ACTIVE){}assert(f.found==1);plz_scan_free(s);
 assert(plz_scan_read_nup_icon(root,"sdmc:/test.nup",image,sizeof image,&n)&&n==sizeof png);
 /* The first segment may contain all metadata even though package data
    extends beyond it; only read ranges physically available in this file. */
 char split[256];snprintf(split,sizeof split,"%s/test.nup.001",root);le(raw+64,blob+used+8192,8);write_file(split,raw,blob+used);
 assert(plz_nup_metadata_read(split,&m,image,sizeof image,&n,&base)&&base&&!strcmp(m.name,"Sample game")&&n==sizeof png);
 assert(plz_scan_read_nup_icon(root,"sdmc:/test.nup.001",image,sizeof image,&n)&&n==sizeof png);
 write_file(split,raw,blob+used-1);assert(!plz_nup_metadata_read(split,&m,image,sizeof image,&n,&base)&&!m.icon_available&&!n);
 assert(!plz_scan_read_nup_icon(root,"sdmc:/test.nup.001",image,sizeof image,&n));assert(!unlink(split));le(raw+64,blob+used,8);
 t[47]=1;write_file(p,raw,blob+used);assert(!plz_nup_metadata_read(p,&m,image,sizeof image,&n,&base)&&!m.icon_available&&!n);t[47]=0;
 le(pack+32,UINT64_MAX,8);hash_toc(raw,toc_len);write_file(p,raw,blob+used);assert(!plz_nup_metadata_read(p,&m,image,sizeof image,&n,&base));
 le(pack+32,blob,8);pack[24]=1;pack[25]=1;hash_toc(raw,toc_len);write_file(p,raw,blob+used);assert(plz_nup_metadata_read(p,&m,image,sizeof image,&n,&base)&&!base);
 pack[24]=0;pack[25]=0;size_t dup=tlv(raw+blob+used,5,(const unsigned char*)"Duplicate",9);le(pack+40,used+dup,4);le(raw+64,blob+used+dup,8);hash_toc(raw,toc_len);write_file(p,raw,blob+used+dup);assert(!plz_nup_metadata_read(p,&m,image,sizeof image,&n,&base));
 unlink(p);rmdir(root);puts("PASS SHA-256 reference vector, actual NUP TOC hash and bounded metadata/icon TLVs, corruption and duplicate rejection, content-only separation");
}
