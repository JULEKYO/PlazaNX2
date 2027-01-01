/* SPDX-License-Identifier: ISC
 * Synthetic names/container metadata only. No commercial content. */
#define _POSIX_C_SOURCE 200809L
#include "library_view.h"
#include "scan.h"
#include "sha256.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
static const char*official="The Legend of Zelda: Ocarina of Time";
static void add(PlzLibrary*l,const char*path,const char*name,PlzEntryKind kind,bool match){
 assert(plz_entry_discover(l,path,name,kind)==PLZ_OK);const PlzEntry*e=plz_entry_find(l,path);assert(e&&e->platform==PLZ_PLATFORM_UNKNOWN);
 assert((plz_entry_suggested_platform(e)==PLZ_PLATFORM_SWITCH2)==match);assert((plz_entry_name_match(e)!=NULL)==match);
 if(match)assert(!strcmp(plz_entry_display_name(e),official)&&plz_entry_organization_platform(e)==PLZ_PLATFORM_SWITCH2);
}
static bool has(const PlzLibraryView*v,const PlzLibrary*l,const char*path){for(size_t i=0;i<v->count;i++){const PlzEntry*e=plz_library_view_entry(v,l,i);if(e&&!strcmp(e->path,path))return true;}return false;}
static void le(unsigned char*p,uint64_t x,unsigned n){for(unsigned i=0;i<n;i++)p[i]=(unsigned char)(x>>(8*i));}
typedef struct {PlzLibrary*l;unsigned found;} ScanState;
static void scan_found(const PlzScanItem*i,void*context){ScanState*s=context;if(i->kind!=PLZ_NUP_INVENTORY||i->status!=PLZ_HEADER_RECOGNIZED)return;
 assert(i->platform==PLZ_PLATFORM_UNKNOWN&&!i->icon_available&&!i->content_only);
 add(s->l,i->path,i->display_name,i->kind,true);assert(plz_entry_content_only(s->l,i->path,i->content_only)==PLZ_OK);assert(plz_entry_game_platform(s->l,i->path,i->platform)==PLZ_OK);s->found++;
}
static void scan_fixture(void){
 char root[]="/tmp/plz-catalog-scan-XXXXXX";assert(mkdtemp(root));char p[512];snprintf(p,sizeof p,"%s/Ocarina of Time.nup",root);
 unsigned char raw[512]={0};const size_t toc_len=136,blob=272;memcpy(raw,"NUP\1",4);le(raw+4,128,2);le(raw+6,1,2);le(raw+8,128,8);le(raw+16,toc_len,8);le(raw+56,blob,8);le(raw+72,1,4);
 unsigned char*t=raw+128;memcpy(t,"TOC\1",4);le(t+4,1,4);le(t+8,1,8);le(t+24,toc_len,8);unsigned char*pack=t+48;le(pack,0x1234,8);le(pack+12,UINT32_MAX,4);le(pack+16,UINT32_MAX,4);le(pack+32,blob,8);
 size_t n=strlen(official);le(raw+blob,5,2);le(raw+blob+4,n,4);memcpy(raw+blob+8,official,n);le(pack+40,n+8,4);le(raw+64,blob+n+8,8);
 PlzSha256 h;plz_sha256_init(&h);plz_sha256_update(&h,t,toc_len);plz_sha256_final(&h,raw+24);
 FILE*f=fopen(p,"wb");assert(f&&fwrite(raw,1,blob+n+8,f)==blob+n+8&&!fclose(f));
 ScanState state={plz_library_new(8),0};assert(state.l);PlzScan*s=plz_scan_new(root,0,0,scan_found,&state);assert(s);while(plz_scan_step(s,8)==PLZ_SCAN_ACTIVE){}assert(state.found==1);plz_scan_free(s);unsigned char icon[1024];size_t icon_size=0;assert(!plz_scan_read_nup_icon(root,"sdmc:/Ocarina of Time.nup",icon,sizeof icon,&icon_size)&&!icon_size);plz_library_free(state.l);assert(!unlink(p)&&!rmdir(root));
}
int main(void){
 PlzLibrary*l=plz_library_new(32);assert(l);const char*first="sdmc:/Games/anonymous.nup";
 add(l,first,"The Legend of Zelda\xe2\x84\xa2: Ocarina of Time",PLZ_NUP_INVENTORY,true);
 add(l,"sdmc:/Games/THE_LEGEND_OF_ZELDA_OCARINA_OF_TIME [0100123456789ABC][v0].NUP","Unnamed item",PLZ_NUP_INVENTORY,true);
 add(l,"sdmc:/Games/Zelda Ocarina of Time Remake/001","001",PLZ_NUP_INVENTORY,true);
 add(l,"sdmc:/Games/Ocarina of Time.nup.001","Ocarina of Time.nup.001",PLZ_NUP_INVENTORY,true);
 add(l,"sdmc:/Games/Other.nup","Ocarina of Time 3D",PLZ_NUP_INVENTORY,false);
 add(l,"sdmc:/Games/Fan.nup","Ocarina of Time fan port",PLZ_NUP_INVENTORY,false);
 add(l,"sdmc:/Games/Extra.nup","Not Ocarina of Time",PLZ_NUP_INVENTORY,false);
 add(l,"sdmc:/Games/Ocarina of Time [DLC].nup","Ocarina of Time [DLC].nup",PLZ_NUP_INVENTORY,false);
 add(l,"sdmc:/Games/Ocarina of Time [Update].nup","Ocarina of Time [Update].nup",PLZ_NUP_INVENTORY,false);
 add(l,"sdmc:/Games/Ocarina of Time.nsp","Ocarina of Time",PLZ_ARCHIVE_INVENTORY,false);
 add(l,"sdmc:/switch/Ocarina of Time.nro","Ocarina of Time",PLZ_HOME_BREW,false);
 assert(plz_entry_discover_installed(l,123,official,PLZ_PLATFORM_UNKNOWN)==PLZ_OK&&plz_entry_suggested_platform(plz_entry_find(l,"title:000000000000007b"))==PLZ_PLATFORM_UNKNOWN);
 assert(plz_entry_alias(l,"sdmc:/Games/Other.nup",official)==PLZ_OK&&plz_entry_organization_platform(plz_entry_find(l,"sdmc:/Games/Other.nup"))==PLZ_PLATFORM_UNKNOWN);
 assert(plz_entry_alias(l,first,"My Zelda") ==PLZ_OK&&!strcmp(plz_entry_display_name(plz_entry_find(l,first)),"My Zelda"));
 PlzLibraryView v;plz_library_view_init(&v);assert(plz_library_view_select(&v,l,PLZ_VIEW_SWITCH2,0)&&v.count==4&&has(&v,l,first));assert(plz_library_view_select(&v,l,PLZ_VIEW_UNKNOWN_GAMES,0)&&v.count==7&&!has(&v,l,first));
 assert(plz_library_view_select(&v,l,PLZ_VIEW_HOME,0));bool folder=false;for(size_t i=0;i<v.count;i++){const PlzFolder*f=plz_library_view_folder(&v,l,i);if(f&&f->id==PLZ_FOLDER_AUTO_SWITCH2)folder=true;}assert(folder);assert(plz_library_view_open_folder(&v,l,PLZ_FOLDER_AUTO_SWITCH2)&&v.count==4&&has(&v,l,first));
 assert(plz_entry_game_platform(l,first,PLZ_PLATFORM_SWITCH1)==PLZ_OK&&plz_entry_suggested_platform(plz_entry_find(l,first))==PLZ_PLATFORM_UNKNOWN&&plz_entry_organization_platform(plz_entry_find(l,first))==PLZ_PLATFORM_SWITCH1);
 assert(plz_library_view_select(&v,l,PLZ_VIEW_SWITCH1,0)&&v.count==1&&has(&v,l,first));
 assert(plz_entry_game_platform(l,first,PLZ_PLATFORM_UNKNOWN)==PLZ_OK&&plz_entry_suggested_platform(plz_entry_find(l,first))==PLZ_PLATFORM_SWITCH2);
 assert(plz_entry_content_only(l,first,true)==PLZ_OK&&plz_entry_suggested_platform(plz_entry_find(l,first))==PLZ_PLATFORM_UNKNOWN);assert(plz_entry_content_only(l,first,false)==PLZ_OK);
 assert(plz_entry_favourite(l,first,true)==PLZ_OK);char dir[]="/tmp/plz-catalog-config-XXXXXX";assert(mkdtemp(dir));assert(plz_library_save(l,dir)==PLZ_CONFIG_OK);PlzLibrary*q=plz_library_new(32);assert(q&&plz_library_load(q,dir)==PLZ_CONFIG_OK);assert(plz_entry_find(q,first)->favourite&&plz_entry_find(q,first)->platform==PLZ_PLATFORM_UNKNOWN&&plz_entry_suggested_platform(plz_entry_find(q,first))==PLZ_PLATFORM_UNKNOWN);assert(plz_entry_discover(q,first,official,PLZ_NUP_INVENTORY)==PLZ_OK&&plz_entry_find(q,first)->favourite&&plz_entry_suggested_platform(plz_entry_find(q,first))==PLZ_PLATFORM_SWITCH2);
 char path[512];snprintf(path,sizeof path,"%s/plz-library.v1",dir);assert(!unlink(path)&&!rmdir(dir));plz_library_free(q);plz_library_free(l);scan_fixture();puts("PASS exact current-session NUP title/filename aliases, false positives, verified precedence, content-only, library folders, persistence and actual synthetic scan without fabricated icon");
}
