/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "hpak_catalog.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#define H "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"
#define Z "0000000000000000000000000000000000000000000000000000000000000000"
static const char *entry="{\"name\":\"sample\",\"version\":\"1.0.0\",\"file\":\"sample.NRO\",\"sha256\":\"" H "\",\"size\":3,\"direct_url\":\"https://hpak.ouncebrew.org/core/packages/sample/1.0.0\",\"title\":\"Test \\u65e5\\u672c\\u8a9e\",\"author\":\"Example\",\"description\":\"Line\\nbreak and \\ud83d\\ude00\",\"category\":\"Tools\",\"requiredDeletion\":[\"sdmc:/Nintendo\"],\"unknown\":{\"anything\":[1,true,null,-1.2e+4]}}";
static void json(char *b,size_t cap,const char *r){
 int n=snprintf(b,cap,"{\"name\":\"Fixture\",\"packages\":[%s]}",r);assert(n>0&&(size_t)n<cap);
}
static void offer(char *b,size_t cap,const char *name,const char *hash,const char *repo,const char *file,const char *size,const char *url){
 int n=snprintf(b,cap,"{\"name\":\"%s\",\"version\":\"1.0.0\",\"file\":\"%s\",\"sha256\":\"%s\",\"size\":%s,\"direct_url\":\"%s%s/packages/%s/1.0.0\"}",name,file,hash,size,url,repo,name);assert(n>0&&(size_t)n<cap);
}
#define BASE "https://hpak.ouncebrew.org/"
int main(void){
 PlzHpakCatalog *c=calloc(1,sizeof(*c));assert(c);
 char b[4096],r[2048];
 assert(!strcmp(plz_hpak_index_url(PLZ_HPAK_CORE),BASE "core/repo.json"));
 json(b,sizeof(b),entry);assert(plz_hpak_parse(c,PLZ_HPAK_CORE,b,strlen(b))&&c->count==1&&!c->rejected);
 PlzHpakEntry *e=&c->row[0];
 assert(e->kind==PLZ_HPAK_NRO&&!strcmp(e->title,"Test 日本語")&&!strcmp(e->description,"Line break and 😀"));
 assert(plz_hpak_matches(e,"日本語","tools")&&plz_hpak_matches(e,"EXAMPLE",NULL)&&!plz_hpak_matches(e,"wrong",NULL));
 assert(!strcmp(e->download_url,BASE "core/packages/sample/1.0.0/sample.NRO"));
 char temp[]="/tmp/plz-hpak-XXXXXX";int fd=mkstemp(temp);assert(fd>=0&&write(fd,"abc",3)==3&&!close(fd));
 assert(plz_hpak_verify(e,temp));FILE*f=fopen(temp,"wb");assert(f&&fputs("abd",f)>=0&&!fclose(f));assert(!plz_hpak_verify(e,temp));
 f=fopen(temp,"wb");assert(f&&fputs("abc",f)>=0&&!fclose(f));assert(plz_hpak_verify(e,temp));
 char sym[256];snprintf(sym,sizeof(sym),"%s-link",temp);assert(!symlink(temp,sym));assert(!plz_hpak_verify(e,sym));
 offer(r,sizeof(r),"sample",H,"community","sample.NRO","3",BASE);json(b,sizeof(b),r);
 assert(plz_hpak_parse(c,PLZ_HPAK_COMMUNITY,b,strlen(b))&&c->count==1&&c->row[0].repo_mask==3);
 offer(r,sizeof(r),"sample",Z,"community","sample.NRO","3",BASE);json(b,sizeof(b),r);
 assert(plz_hpak_parse(c,PLZ_HPAK_COMMUNITY,b,strlen(b))&&c->count==2&&c->row[0].conflict&&c->row[1].conflict);
 assert(!plz_hpak_verify(&c->row[0],temp));
 const char *bad[]={"../oops","..","/outside","bad/part","Bad","-bad","bad+name"};
 for(size_t i=0;i<sizeof(bad)/sizeof(*bad);i++){
  offer(r,sizeof(r),bad[i],H,"community","sample.nro","3",BASE);json(b,sizeof(b),r);
  assert(plz_hpak_parse(c,PLZ_HPAK_COMMUNITY,b,strlen(b))&&c->count==1&&c->rejected==1&&!c->row[0].conflict);
 }
 offer(r,sizeof(r),"sample",H,"community","../x.nro","3",BASE);json(b,sizeof(b),r);
 assert(plz_hpak_parse(c,PLZ_HPAK_COMMUNITY,b,strlen(b))&&c->count==1&&c->rejected==1);
 offer(r,sizeof(r),"sample",H,"community","sample.nro","3","https://evil.example/");json(b,sizeof(b),r);
 assert(plz_hpak_parse(c,PLZ_HPAK_COMMUNITY,b,strlen(b))&&c->count==1&&c->rejected==1);
 offer(r,sizeof(r),"sample",H,"community","sample.nro","1e3",BASE);json(b,sizeof(b),r);
 assert(plz_hpak_parse(c,PLZ_HPAK_COMMUNITY,b,strlen(b))&&c->count==1&&c->rejected==1);
 const char *badjson[]={"{\"packages\":[{\"name\":\"a\",\"name\":\"b\"}]}","{\"packages\":[],\"packages\":[]}","{\"packages\":[{\"title\":\"\\ud800x\"}]}","{\"packages\":[]}junk","{\"name\":\"no package array\"}","{\"packages\":[1]}"};
 for(size_t i=0;i<sizeof(badjson)/sizeof(*badjson);i++)assert(!plz_hpak_parse(c,PLZ_HPAK_CORE,badjson[i],strlen(badjson[i]))&&c->count==1);
 offer(r,sizeof(r),"other",H,"community","sample.zip","3",BASE);json(b,sizeof(b),r);
 assert(plz_hpak_parse(c,PLZ_HPAK_COMMUNITY,b,strlen(b))&&c->count==2&&c->row[1].kind==PLZ_HPAK_ZIP);
 const char*empty="{\"packages\":[]}";
 assert(plz_hpak_parse(c,PLZ_HPAK_CORE,empty,strlen(empty))&&c->count==1&&!strcmp(c->row[0].name,"other"));
 assert(!unlink(sym)&&!unlink(temp));free(c);
 puts("PASS HPAK catalog: documented schema, Unicode, search, source pinning, checksum/size, duplicate conflict, hostile paths, malformed input, atomic refresh");
 return 0;
}
