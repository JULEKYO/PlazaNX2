#define _POSIX_C_SOURCE 200809L
#include "library_view.h"
#include "launch.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
static void put(const char*r,const char*n,const unsigned char*b,size_t size){
 char p[512];assert(snprintf(p,sizeof p,"%s/%s",r,n)>0);FILE*f=fopen(p,"wb");assert(f&&fwrite(b,1,size,f)==size&&!fclose(f));
}
static void dir(const char*r,const char*n){char p[512];assert(snprintf(p,sizeof p,"%s/%s",r,n)>0&&!mkdir(p,0700));}
static bool avail(void*c){(void)c;return true;}
static bool fail_call(void*c,const char*p,const char*a){(void)c;(void)p;(void)a;assert(0);return false;}
int main(void){
 char root[]="/tmp/plaza-game-library-XXXXXX";assert(mkdtemp(root));dir(root,"Games");dir(root,"Nintendo");dir(root,"BreRun");dir(root,"config");dir(root,"Games/import.nxbrerun");
 unsigned char pfs[42]={0};memcpy(pfs,"PFS0",4);pfs[4]=1;pfs[8]=2;
 unsigned char xci[512]={0};memcpy(xci+0x100,"HEAD",4);
 put(root,"Games/A.nsp",pfs,sizeof pfs);put(root,"Games/B.nsz",pfs,sizeof pfs);put(root,"Games/C.xci",xci,sizeof xci);
 put(root,"Games/wrong.nsp",xci,sizeof xci);put(root,"Games/A.update.nsp",pfs,sizeof pfs);
 put(root,"Nintendo/hidden.nsp",pfs,sizeof pfs);put(root,"BreRun/save.nsp",pfs,sizeof pfs);put(root,"Games/import.nxbrerun/hidden.nsp",pfs,sizeof pfs);
 char conf[512];assert(snprintf(conf,sizeof conf,"%s/config",root)>0);
 PlzSession*s=plz_session_new(root,conf,16);assert(s);
 while(plz_session_scan_state(s)==PLZ_SCAN_ACTIVE)plz_session_tick(s,8);
 PlzLibrary*l=plz_session_library(s);assert(plz_entry_count(l)==3);
 const char*a="sdmc:/Games/A.nsp",*b="sdmc:/Games/B.nsz",*c="sdmc:/Games/C.xci";
 assert(plz_entry_find(l,a)->platform==PLZ_PLATFORM_UNKNOWN&&plz_entry_find(l,b)->kind==PLZ_ARCHIVE_INVENTORY&&plz_entry_find(l,c)->platform==PLZ_PLATFORM_UNKNOWN);
 /* Synthetic trusted metadata provider inputs only: no on-console proof. */
 assert(plz_entry_game_platform(l,a,PLZ_PLATFORM_SWITCH1)==PLZ_OK);
 assert(plz_entry_discover_installed(l,0xabc,"Installed 2",PLZ_PLATFORM_SWITCH2)==PLZ_OK);
 const char*t="title:0000000000000abc";assert(plz_entry_find(l,t)->kind==PLZ_INSTALLED_TITLE);
 assert(plz_entry_discover_installed(l,0,"invalid",PLZ_PLATFORM_SWITCH2)==PLZ_INVALID);
 uint32_t f;assert(plz_folder_create(l,"Retro",0,&f)==PLZ_OK);
 assert(plz_entry_folder(l,a,f)==PLZ_OK&&plz_entry_favourite(l,a,true)==PLZ_OK&&plz_entry_folder(l,t,f)==PLZ_OK);
 PlzLibraryView v;plz_library_view_init(&v);
 assert(plz_library_view_select(&v,l,PLZ_VIEW_SWITCH1,0)&&v.count==1&&!strcmp(plz_library_view_entry(&v,l,0)->path,a));
 assert(plz_library_view_select(&v,l,PLZ_VIEW_SWITCH2,0)&&v.count==1&&!strcmp(plz_library_view_entry(&v,l,0)->path,t));
 assert(plz_library_view_select(&v,l,PLZ_VIEW_UNKNOWN_GAMES,0)&&v.count==2);
 assert(plz_library_view_select(&v,l,PLZ_VIEW_FOLDER,f)&&v.count==2);
 const PlzLoader loader={avail,fail_call,NULL};
 assert(plz_launch_homebrew(s,a,&loader)==PLZ_LAUNCH_NOT_HOME_BREW);
 assert(plz_launch_homebrew(s,t,&loader)==PLZ_LAUNCH_NOT_HOME_BREW);
 assert(plz_session_save(s)==PLZ_CONFIG_OK);plz_session_free(s);
 s=plz_session_new(root,conf,16);assert(s);l=plz_session_library(s);
 assert(plz_entry_find(l,a)->folder==f&&plz_entry_find(l,a)->favourite&&plz_entry_find(l,t)->folder==f);
 assert(plz_entry_find(l,a)->platform==PLZ_PLATFORM_UNKNOWN&&plz_entry_find(l,t)->platform==PLZ_PLATFORM_UNKNOWN);
 assert(plz_entry_discover_installed(l,0xabc,"Refreshed title",PLZ_PLATFORM_SWITCH2)==PLZ_OK&&plz_entry_find(l,t)->folder==f);
 plz_session_free(s);
 const char*files[]={"Games/A.nsp","Games/B.nsz","Games/C.xci","Games/wrong.nsp","Games/A.update.nsp","Nintendo/hidden.nsp","BreRun/save.nsp","Games/import.nxbrerun/hidden.nsp","config/plz-library.v1"};
 for(size_t i=0;i<sizeof files/sizeof files[0];i++){char p[512];snprintf(p,sizeof p,"%s/%s",root,files[i]);assert(!unlink(p));}
 const char*dirs[]={"Games/import.nxbrerun","Games","Nintendo","BreRun","config"};
 for(size_t i=0;i<sizeof dirs/sizeof dirs[0];i++){char p[512];snprintf(p,sizeof p,"%s/%s",root,dirs[i]);assert(!rmdir(p));}assert(!rmdir(root));
 puts("PASS archive header inventory, forbidden profile roots, typed installed identity, unknown vs verified categories, favourites/folders across config and no direct game launch");
}
