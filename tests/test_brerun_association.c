/* SPDX-License-Identifier: ISC
 * Synthetic metadata/footer fixtures; no real NRO executable or game content. */
#define _POSIX_C_SOURCE 200809L
#include "brerun_association.h"
#include "sha256.h"
#include "brerun_link_view.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
static void le(unsigned char*p,uint64_t v,unsigned n){for(unsigned i=0;i<n;i++)p[i]=(unsigned char)(v>>(i*8));}
static void file(const char*path,const void*b,size_t n){FILE*f=fopen(path,"wb");assert(f&&fwrite(b,1,n,f)==n&&!fclose(f));}
static uint32_t crc32(const unsigned char*p,size_t n){uint32_t c=UINT32_MAX;for(size_t i=0;i<n;i++){c^=p[i];for(unsigned j=0;j<8;j++)c=(c>>1)^((0u-(c&1u))&0xedb88320u);}return ~c;}
static void nup(const char*p,bool base){unsigned char raw[512]={0};const size_t toc=136,blob=272;memcpy(raw,"NUP\1",4);le(raw+4,128,2);le(raw+6,1,2);le(raw+8,128,8);le(raw+16,toc,8);le(raw+56,blob,8);le(raw+72,1,4);unsigned char*t=raw+128;memcpy(t,"TOC\1",4);le(t+4,1,4);le(t+8,1,8);le(t+24,toc,8);unsigned char*pack=t+48;pack[24]=base?0:1;le(pack+12,UINT32_MAX,4);le(pack+16,UINT32_MAX,4);le(pack+32,blob,8);const char*name="Same game title";size_t n=strlen(name);le(raw+blob,5,2);le(raw+blob+4,n,4);memcpy(raw+blob+8,name,n);le(pack+40,n+8,4);le(raw+64,blob+n+8,8);PlzSha256 h;plz_sha256_init(&h);plz_sha256_update(&h,t,toc);plz_sha256_final(&h,raw+24);file(p,raw,blob+n+8);}
static void shortcut(const char*p,const char*id,const char*revision,unsigned variant,bool corrupt){size_t n=128+56+0x4000+280;unsigned char*raw=calloc(1,n);assert(raw);memcpy(raw+16,"NRO0",4);le(raw+24,128,4);raw[64]=(unsigned char)variant;
 unsigned char*footer=raw+n-280;memcpy(footer,"BRHBC01\n",8);unsigned char*r=footer+8;memcpy(r,id,32);memcpy(r+33,"Same game title",15);memcpy(r+129,"1.0",3);memcpy(r+161,"0100123456789abc",16);r[178]=2;r[179]=1;memcpy(r+197,revision,32);le(raw+n-4,crc32(raw,n-4),4);if(corrupt)raw[n-1]^=1;file(p,raw,n);free(raw);}
static void plain_nro(const char*p){unsigned char b[128]={0};memcpy(b+16,"NRO0",4);le(b+24,128,4);file(p,b,sizeof b);}
static void path(char*out,const char*root,const char*relative){assert(snprintf(out,512,"%s/%s",root,relative)>0);}
static void scan(PlzSession*s){while(plz_session_scan_state(s)==PLZ_SCAN_ACTIVE)plz_session_tick(s,32);}
static unsigned launches;static const char*expected_path;
static bool ready(void*c){(void)c;return true;}
static bool set_next(void*c,const char*p,const char*argv){(void)c;char expected[128];snprintf(expected,sizeof expected,"\"%s\"",expected_path);assert(!strcmp(p,expected_path)&&!strcmp(argv,expected)&&!strstr(argv,"--")&&!strstr(argv,"roms"));launches++;return true;}
int main(void){
 char root[]="/tmp/plz-brerun-link-XXXXXX";assert(mkdtemp(root));char p[512],q[512],config[512];path(p,root,"switch");assert(!mkdir(p,0700));path(p,root,"roms");assert(!mkdir(p,0700));path(config,root,"config");assert(!mkdir(config,0700));
 const char*inv1="sdmc:/roms/game-a.nup",*inv2="sdmc:/roms/game-b.nup",*content="sdmc:/roms/content.nup";
 path(p,root,inv1+6);nup(p,true);path(p,root,inv2+6);nup(p,true);path(p,root,content+6);nup(p,false);
 const char*id1="11111111111111111111111111111111",*id2="22222222222222222222222222222222",*rev="aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa";
 const char*a="sdmc:/switch/brerun-11111111111111111111111111111111.nro",*b="sdmc:/switch/brerun-22222222222222222222222222222222.nro",*bad="sdmc:/switch/brerun-33333333333333333333333333333333.nro";
 path(p,root,a+6);shortcut(p,id1,rev,1,false);path(p,root,b+6);shortcut(p,id2,rev,2,false);path(p,root,bad+6);plain_nro(p);path(p,root,"switch/brerun-test-11111111111111111111111111111111.nro");plain_nro(p);
 PlzSession*s=plz_session_new(root,config,32);assert(s);scan(s);assert(plz_brerun_candidate_count(s)==3);assert(plz_brerun_candidate_at(s,2)&&!plz_brerun_candidate_at(s,3));
 PlzBreRunAssociations*links=plz_brerun_associations_new();assert(links);PlzBreRunShortcut selected,other;assert(plz_brerun_shortcut_inspect(s,a,&selected)==PLZ_BR_OK&&!strcmp(selected.title,"Same game title")&&!strcmp(selected.id,id1));assert(plz_brerun_shortcut_inspect(s,b,&other)==PLZ_BR_OK&&!strcmp(other.id,id2));assert(plz_brerun_shortcut_inspect(s,bad,&other)==PLZ_BR_INVALID_SHORTCUT);
 /* Picker uses real scanner rows and two distinct decisions; no launch. */
 PlzBreRunLinkView view;assert(plz_brerun_link_view_open(&view,s,links,inv1,false));size_t chosen=0;while(strcmp(plz_brerun_candidate_at(s,chosen)->path,a))chosen++;while(view.selected<chosen)plz_brerun_link_view_move(&view,s,1,false);
 assert(plz_brerun_link_view_accept(&view,s,links)==PLZ_BR_VIEW_STAY&&view.stage==PLZ_BR_VIEW_CONFIRM&&!plz_brerun_association_lookup(links,inv1));
 assert(plz_brerun_link_view_cancel(&view)==PLZ_BR_VIEW_STAY&&view.stage==PLZ_BR_VIEW_PICK);assert(plz_brerun_link_view_accept(&view,s,links)==PLZ_BR_VIEW_STAY&&view.stage==PLZ_BR_VIEW_CONFIRM);
 assert(plz_brerun_link_view_touch(&view,s,links,395,520)==PLZ_BR_VIEW_CHANGED&&plz_brerun_association_lookup(links,inv1)&&launches==0);
 assert(plz_brerun_link_view_open(&view,s,links,inv1,true));assert(plz_brerun_link_view_cancel(&view)==PLZ_BR_VIEW_DONE&&plz_brerun_association_lookup(links,inv1));
 assert(plz_brerun_link_view_open(&view,s,links,inv1,true));assert(plz_brerun_link_view_accept(&view,s,links)==PLZ_BR_VIEW_CHANGED&&!plz_brerun_association_lookup(links,inv1)&&launches==0);
 assert(!plz_brerun_link_view_open(&view,s,links,content,false));
 PlzLoader loader={ready,set_next,NULL};PlzLaunchResult result;assert(!plz_brerun_association_lookup(links,inv1)&&plz_brerun_association_launch(links,s,inv1,&loader,&result)==PLZ_BR_UNLINKED&&!launches);
 assert(plz_brerun_association_set(links,s,inv1,&selected,false)==PLZ_BR_CANCELLED&&!plz_brerun_association_lookup(links,inv1));
 assert(plz_brerun_association_set(links,s,content,&selected,true)==PLZ_BR_INVALID_SOURCE);
 assert(plz_brerun_association_set(links,s,inv1,&selected,true)==PLZ_BR_OK&&plz_brerun_association_set(links,s,inv2,&selected,true)==PLZ_BR_CONFLICT);
 assert(plz_brerun_associations_save(links,config)==PLZ_CONFIG_OK);PlzBreRunAssociations*loaded=plz_brerun_associations_new();assert(loaded&&plz_brerun_associations_load(loaded,config)==PLZ_CONFIG_OK&&!strcmp(plz_brerun_association_lookup(loaded,inv1)->path,a));
 expected_path=a;assert(plz_brerun_association_launch(loaded,s,inv1,&loader,&result)==PLZ_BR_OK&&result==PLZ_LAUNCH_READY&&launches==1);
 /* Same opaque ID and revision, different generated bytes: never auto-reuse. */
 path(p,root,a+6);shortcut(p,id1,rev,9,false);assert(plz_brerun_association_launch(loaded,s,inv1,&loader,&result)==PLZ_BR_CHANGED&&launches==1);assert(plz_brerun_association_set(loaded,s,inv1,&selected,true)==PLZ_BR_CHANGED);
 assert(plz_brerun_shortcut_inspect(s,a,&selected)==PLZ_BR_OK&&plz_brerun_association_set(loaded,s,inv1,&selected,true)==PLZ_BR_OK);assert(plz_brerun_association_launch(loaded,s,inv1,&loader,&result)==PLZ_BR_OK&&launches==2);
 shortcut(p,id1,rev,9,true);assert(plz_brerun_association_launch(loaded,s,inv1,&loader,&result)==PLZ_BR_INVALID_SHORTCUT&&launches==2);assert(!unlink(p));assert(plz_brerun_association_launch(loaded,s,inv1,&loader,&result)==PLZ_BR_NOT_FRESH&&launches==2);
 path(q,root,b+6);assert(!symlink(q,p));assert(plz_brerun_association_launch(loaded,s,inv1,&loader,&result)==PLZ_BR_NOT_FRESH&&launches==2);assert(!unlink(p));shortcut(p,id1,rev,9,false);
 assert(plz_brerun_associations_save(loaded,config)==PLZ_CONFIG_OK);char cfg[512];path(cfg,config,PLZ_BR_ASSOC_FILE);FILE*corrupt=fopen(cfg,"r+b");assert(corrupt&&fseek(corrupt,12,SEEK_SET)==0&&fputc(0xff,corrupt)!=EOF&&!fclose(corrupt));assert(plz_brerun_associations_load(loaded,config)==PLZ_CONFIG_BACKUP);assert(plz_brerun_association_check(loaded,s,inv1,NULL)==PLZ_BR_CHANGED);
 assert(plz_brerun_association_remove(loaded,inv1)&&!plz_brerun_association_remove(loaded,inv1));assert(plz_brerun_association_launch(loaded,s,inv1,&loader,&result)==PLZ_BR_UNLINKED&&launches==2);
 /* Same title was never enough to link game-b, and no library files were changed. */
 assert(!plz_brerun_association_lookup(links,inv2));assert(plz_brerun_shortcut_inspect(s,b,&other)==PLZ_BR_OK&&!strcmp(other.id,id2));
 plz_brerun_associations_free(loaded);plz_brerun_associations_free(links);plz_session_free(s);
 const char*files[]={inv1+6,inv2+6,content+6,a+6,b+6,bad+6,"switch/brerun-test-11111111111111111111111111111111.nro","config/" PLZ_BR_ASSOC_FILE,"config/" PLZ_BR_ASSOC_FILE ".bak"};for(size_t i=0;i<sizeof files/sizeof files[0];i++){path(p,root,files[i]);assert(!unlink(p));}
 path(p,root,"switch");assert(!rmdir(p));path(p,root,"roms");assert(!rmdir(p));assert(!rmdir(config)&&!rmdir(root));puts("PASS explicit ordinary BreRun shortcut link, identical names not auto-associated, CRC/SHA replacement guard, path revalidation, content-only rejection, exact argv and FAT backup recovery");
}
