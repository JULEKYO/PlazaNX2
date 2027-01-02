#define _POSIX_C_SOURCE 200809L
#include "scan.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
typedef struct { unsigned n,nro,nup,bad,unsupported,backend; PlzLibrary *library; } Counts;
static void found(const PlzScanItem*i,void*arg){
 Counts*c=arg;c->n++;
 assert(!strncmp(i->path,"sdmc:/",6));
 assert(!strstr(i->path,"saves/"));
 if(i->status==PLZ_HEADER_RECOGNIZED){
  assert(plz_entry_discover(c->library,i->path,i->display_name,i->kind)==PLZ_OK);
  if(i->kind==PLZ_HOME_BREW)c->nro++;else c->nup++;
  if(!strcmp(i->path,"sdmc:/switch/nx2-brerun/nx2-brerun.nro"))c->backend++;
 }else if(i->status==PLZ_HEADER_MALFORMED)c->bad++;
 else if(i->status==PLZ_HEADER_UNSUPPORTED)c->unsupported++;
}
static void put(unsigned char*b,unsigned offset,uint64_t value,unsigned n){for(unsigned i=0;i<n;i++)b[offset+i]=(unsigned char)(value>>(8*i));}
static void write_file(const char*path,const void*b,size_t n){FILE*f=fopen(path,"wb");assert(f);assert(fwrite(b,1,n,f)==n);assert(!fclose(f));}
static void mkdir_rel(const char*r,const char*n){char p[2048];assert(snprintf(p,sizeof p,"%s/%s",r,n)>0);assert(!mkdir(p,0700));}
static void file_rel(const char*r,const char*n,const void*b,size_t bytes){char p[2048];assert(snprintf(p,sizeof p,"%s/%s",r,n)>0);write_file(p,b,bytes);}
static void remove_rel(const char*r,const char*n){char p[2048];assert(snprintf(p,sizeof p,"%s/%s",r,n)>0);assert(!unlink(p));}
static void rmdir_rel(const char*r,const char*n){char p[2048];assert(snprintf(p,sizeof p,"%s/%s",r,n)>0);assert(!rmdir(p));}
static void inventory_exclusions(void){
 char root[]="/tmp/plz-inventory-XXXXXX";assert(mkdtemp(root));
 const char*dirs[]={"kaiHEN","kaiHEN/bin","kaiHEN/contents","atmosphere","Nintendo","Games","Games/mods","switch","switch/Plaza-NX2"};
 for(size_t i=0;i<sizeof dirs/sizeof*dirs;i++)mkdir_rel(root,dirs[i]);
 unsigned char pfs[96]={0};memcpy(pfs,"PFS0",4);put(pfs,4,1,4);put(pfs,8,1,4);
 const char*files[]={"kaiHEN/bin/reload.nsp","kaiHEN/contents/exefs.nsp","atmosphere/anything.nsp","Nintendo/internal.nsp","switch/Plaza-NX2/internal.nsp","Games/EXEFS.NSP","Games/reload.nsp","Games/Reloaded.nsp","Games/mods/Real Game.nsp"};
 for(size_t i=0;i<sizeof files/sizeof*files;i++)file_rel(root,files[i],pfs,sizeof pfs);
 Counts c={.library=plz_library_new(8)};PlzScan*s=plz_scan_new(root,0,0,found,&c);assert(s&&c.library);
 PlzScanState st;do{st=plz_scan_step(s,16);}while(st==PLZ_SCAN_ACTIVE);
 assert(st==PLZ_SCAN_DONE&&c.n==2&&plz_entry_count(c.library)==2);
 assert(plz_entry_find(c.library,"sdmc:/Games/Reloaded.nsp")&&plz_entry_find(c.library,"sdmc:/Games/mods/Real Game.nsp"));
 assert(!plz_inventory_path_allowed("sdmc:/kaiHEN/bin/hen/reload.nsp")&&!plz_inventory_path_allowed("sdmc:/Games/EXEFS.NSP"));
 assert(plz_inventory_path_allowed("sdmc:/Games/reload collection.nsp")&&plz_inventory_path_allowed("sdmc:/kaihen-backups/Game.nsp"));
 plz_scan_free(s);plz_library_free(c.library);
 for(size_t i=0;i<sizeof files/sizeof*files;i++)remove_rel(root,files[i]);
 for(size_t i=sizeof dirs/sizeof*dirs;i>0;i--)rmdir_rel(root,dirs[i-1]);
 assert(!rmdir(root));
}
static void split_inventory(void){
 char root[]="/tmp/plz-splits-XXXXXX";assert(mkdtemp(root));
 const char*dirs[]={"Games","Games/Transfer Game","nx2-relink","iz2s","iz2s/modules","iz2s/modules/nx2-brerun","iz2s/modules/nx2-brerun/saves","nx2-brerun","nx2-brerun/games","nx2","switch","switch/nx2-brerun","switch/nx2-brerun/config","switch/nx2-relink"};
 for(size_t i=0;i<sizeof dirs/sizeof*dirs;i++)mkdir_rel(root,dirs[i]);
 unsigned char nup[128]={0};memcpy(nup,"NUP\1",4);put(nup,4,128,2);put(nup,6,1,2);put(nup,8,128,8);put(nup,16,16,8);put(nup,56,144,8);put(nup,64,10000,8);put(nup,72,1,4);
 const char*files[]={"Games/Game.nup.001","Games/Other.nup.aa","Games/Part.nup.part1","Games/Flip.part1.nup","Games/Numeric.001.nup","Games/Legacy.nu0","Games/Transfer Game/001","nx2-relink/game.nup","iz2s/modules/nx2-brerun/game.nup","nx2-brerun/games/game.nup","nx2/game.nup","switch/nx2-brerun/game.nup","switch/nx2-relink/game.nup"};
 for(size_t i=0;i<sizeof files/sizeof*files;i++)file_rel(root,files[i],nup,sizeof nup);
 const char*skip[]={"Games/Game.nup.002","Games/Other.nup.ab","Games/Part.nup.part2","Games/Flip.part2.nup","Games/Numeric.002.nup","Games/Legacy.nu1","Games/Transfer Game/002","iz2s/modules/nx2-brerun/saves/secret.nup","switch/nx2-brerun/config/secret.nup","nx2-brerun/private.nup"};
 /* Even a valid-looking header in an unapproved subsequent part or private
    path must never be treated as a game or inspected. */
 for(size_t i=0;i<sizeof skip/sizeof*skip;i++)file_rel(root,skip[i],nup,sizeof nup);
 Counts c={.library=plz_library_new(32)};PlzScan*s=plz_scan_new(root,0,0,found,&c);assert(s&&c.library);
 PlzScanState st;do{st=plz_scan_step(s,16);}while(st==PLZ_SCAN_ACTIVE);
 assert(st==PLZ_SCAN_DONE&&c.n==sizeof files/sizeof*files&&plz_entry_count(c.library)==sizeof files/sizeof*files);
 char path[2048];for(size_t i=0;i<sizeof files/sizeof*files;i++){snprintf(path,sizeof path,"sdmc:/%s",files[i]);const PlzEntry*e=plz_entry_find(c.library,path);assert(e&&e->kind==PLZ_NUP_INVENTORY&&e->platform==PLZ_PLATFORM_UNKNOWN&&!e->icon_available);}
 assert(!strcmp(plz_entry_find(c.library,"sdmc:/Games/Transfer Game/001")->name,"Transfer Game"));
 for(size_t i=0;i<sizeof skip/sizeof*skip;i++){snprintf(path,sizeof path,"sdmc:/%s",skip[i]);assert(!plz_entry_find(c.library,path));}
 assert(plz_nup_candidate_path("sdmc:/Games/file.nup.000")&&plz_nup_candidate_path("sdmc:/Games/Name/00")&&!plz_nup_candidate_path("sdmc:/Other/Name/00"));
 plz_scan_free(s);
 /* First-part paths are real identities accepted by persistence as well. */
 mkdir_rel(root,"plaza-test-config");snprintf(path,sizeof path,"%s/plaza-test-config",root);assert(plz_library_save(c.library,path)==PLZ_CONFIG_OK);plz_library_free(c.library);
 c.library=plz_library_new(32);assert(c.library&&plz_library_load(c.library,path)==PLZ_CONFIG_OK&&plz_entry_count(c.library)==sizeof files/sizeof*files);plz_library_free(c.library);
 remove_rel(root,"plaza-test-config/plz-library.v1");rmdir_rel(root,"plaza-test-config");
 for(size_t i=0;i<sizeof files/sizeof*files;i++)remove_rel(root,files[i]);
 for(size_t i=0;i<sizeof skip/sizeof*skip;i++)remove_rel(root,skip[i]);
 for(size_t i=sizeof dirs/sizeof*dirs;i>0;i--)rmdir_rel(root,dirs[i-1]);
 assert(!rmdir(root));puts("PASS known BreRun library folders, all first-part NUP patterns, incomplete header-only inventory, private and subsequent parts excluded");
}
typedef struct {unsigned total,nro;bool saw_game;} Ordered;
static void order_found(const PlzScanItem*i,void*arg){Ordered*c=arg;if(i->status!=PLZ_HEADER_RECOGNIZED)return;c->total++;if(i->kind==PLZ_HOME_BREW){assert(!c->saw_game);c->nro++;}else c->saw_game=true;}
static void homebrew_priority(void){
 char root[]="/tmp/plz-hb-first-XXXXXX";assert(mkdtemp(root));
 const char*dirs[]={"Games","switch","switch/Tools","switch/Tools/config","switch/Tools/bin","switch/Tools/saves"};
 for(size_t i=0;i<sizeof dirs/sizeof*dirs;i++)mkdir_rel(root,dirs[i]);
 unsigned char nro[128]={0};memcpy(nro+16,"NRO0",4);put(nro,24,sizeof nro,4);
 const char*apps[]={"switch/Tools/config/Valid.nro","switch/Tools/bin/Second.nro","switch/Tools/Outer.nro","switch/Tools/saves/Private.nro"};
 for(size_t i=0;i<sizeof apps/sizeof*apps;i++)file_rel(root,apps[i],nro,sizeof nro);
 unsigned char nup[160]={0};memcpy(nup,"NUP\1",4);put(nup,4,128,2);put(nup,6,1,2);put(nup,8,128,8);put(nup,16,16,8);put(nup,56,144,8);put(nup,64,160,8);put(nup,72,1,4);file_rel(root,"Games/Before.nup",nup,sizeof nup);
 Ordered c={0};PlzScan*s=plz_scan_new(root,0,0,order_found,&c);assert(s);
 while(plz_scan_step(s,1)==PLZ_SCAN_ACTIVE){}assert(c.total==4&&c.nro==3&&c.saw_game);plz_scan_free(s);
 assert(plz_scan_revalidate_nro(root,"sdmc:/switch/Tools/config/Valid.nro")&&plz_scan_revalidate_nro(root,"sdmc:/switch/Tools/bin/Second.nro")&&!plz_scan_revalidate_nro(root,"sdmc:/switch/Tools/saves/Private.nro"));
 for(size_t i=0;i<sizeof apps/sizeof*apps;i++)remove_rel(root,apps[i]);
 remove_rel(root,"Games/Before.nup");
 for(size_t i=sizeof dirs/sizeof*dirs;i>0;i--)rmdir_rel(root,dirs[i-1]);
 assert(!rmdir(root));puts("PASS ordinary /switch apps first, no duplicate traversal, nested config/bin apps included, private saves excluded");
}
static unsigned internal_audits;
static void internal_audit(const PlzScanItem*i,void*context){(void)context;if(i->reason==PLZ_SCAN_REASON_INTERNAL_COMPONENT)internal_audits++;}
static void emulator_resources(void){
 char root[]="/tmp/plz-emu-resources-XXXXXX";assert(mkdtemp(root));
 const char*dirs[]={"switch","switch/RetroArch","switch/RetroArch/cores","switch/RetroArch/shaders","switch/Tools","switch/Tools/cores"};
 for(size_t i=0;i<sizeof dirs/sizeof*dirs;i++)mkdir_rel(root,dirs[i]);
 unsigned char nro[128]={0};memcpy(nro+16,"NRO0",4);put(nro,24,sizeof nro,4);
 const char*visible[]={"switch/RetroArch/retroarch.nro","switch/Tools/cores/Independent.nro","switch/RetroArchish.nro"};
 for(size_t i=0;i<sizeof visible/sizeof*visible;i++)file_rel(root,visible[i],nro,sizeof nro);
 file_rel(root,"switch/flat_LIBRETRO_libnx.NRO",nro,sizeof nro);
 char name[128];for(unsigned i=0;i<2000;i++){snprintf(name,sizeof name,"switch/RetroArch/cores/core%u.nro",i);file_rel(root,name,nro,sizeof nro);}
 for(unsigned i=0;i<500;i++){snprintf(name,sizeof name,"switch/Tools/resource%u.png",i);file_rel(root,name,nro,sizeof nro);}
 for(unsigned scope=PLZ_SCAN_SCOPE_FULL;scope<=PLZ_SCAN_SCOPE_QUICK;scope++){
  Counts c={.library=plz_library_new(8)};PlzScan*s=plz_scan_new_scope(root,0,0,found,&c,(PlzScanScope)scope);internal_audits=0;plz_scan_set_audit(s,internal_audit,NULL);
  PlzScanState st;do{st=plz_scan_step(s,128);}while(st==PLZ_SCAN_ACTIVE);
  PlzScanStats stats=plz_scan_stats(s);assert(st==PLZ_SCAN_DONE&&c.nro==3&&internal_audits==3&&stats.visited<550);
  printf("Resource profile scope=%u visited=%llu regular noncandidate stat skips=%llu internal audit=%u\n",scope,(unsigned long long)stats.visited,(unsigned long long)stats.irrelevant_regular_skipped,internal_audits);
  plz_scan_free(s);plz_library_free(c.library);
 }
 assert(plz_scan_nro_selected_policy("sdmc:/switch/RetroArch/cores/core1.nro")==PLZ_SCAN_REASON_INTERNAL_COMPONENT);
 assert(plz_scan_nro_selected_policy("sdmc:/switch/Tools/cores/Independent.nro")==PLZ_SCAN_REASON_ACCEPTED);
 assert(plz_homebrew_internal_component("switch/flat_LIBRETRO_libnx.NRO"));
 for(unsigned i=0;i<2000;i++){snprintf(name,sizeof name,"switch/RetroArch/cores/core%u.nro",i);remove_rel(root,name);}
 for(unsigned i=0;i<500;i++){snprintf(name,sizeof name,"switch/Tools/resource%u.png",i);remove_rel(root,name);}
 for(size_t i=0;i<sizeof visible/sizeof*visible;i++)remove_rel(root,visible[i]);
 remove_rel(root,"switch/flat_LIBRETRO_libnx.NRO");for(size_t i=sizeof dirs/sizeof*dirs;i>0;i--)rmdir_rel(root,dirs[i-1]);assert(!rmdir(root));
}
int main(void){
 emulator_resources();
 homebrew_priority();
 split_inventory();
 inventory_exclusions();
 char root[]="/tmp/plz-discover-XXXXXX";assert(mkdtemp(root));
 mkdir_rel(root,"switch");mkdir_rel(root,"Games");mkdir_rel(root,"Games/deep");mkdir_rel(root,"switch/nx2-brerun");mkdir_rel(root,"switch/nx2-brerun/saves");
 mkdir_rel(root,"switch/Plaza-NX2");mkdir_rel(root,"switch/Plaza-NX2/icons");mkdir_rel(root,"switch/Plaza-NX2/themes");
 unsigned char nro[128]={0};memcpy(nro+16,"NRO0",4);put(nro,24,sizeof nro,4);
 unsigned char nup[160]={0};memcpy(nup,"NUP\1",4);put(nup,4,128,2);put(nup,6,1,2);put(nup,8,128,8);put(nup,16,16,8);put(nup,56,144,8);put(nup,64,160,8);put(nup,72,1,4);
 file_rel(root,"switch/Tools.NRO",nro,sizeof nro);
 file_rel(root,"switch/Plaza-NX2/icons/not-an-app.nro",nro,sizeof nro);file_rel(root,"switch/Plaza-NX2/themes/not-a-game.nup",nup,sizeof nup);
 assert(!plz_scan_revalidate_nro(root,"sdmc:/switch/Plaza-NX2/icons/not-an-app.nro"));
 file_rel(root,"switch/nx2-brerun/nx2-brerun.nro",nro,sizeof nro);
 file_rel(root,"Games/deep/valid.NUP",nup,sizeof nup);
 file_rel(root,"switch/nx2-brerun/saves/secret.nup",nup,sizeof nup);
 file_rel(root,"Games/bad.nup","bad",3);
 nup[3]=2;file_rel(root,"Games/future.nup",nup,sizeof nup);
 char link[2048];snprintf(link,sizeof link,"%s/Games/link.nup",root);assert(!symlink("/dev/zero",link));
 Counts c={.library=plz_library_new(8)};assert(c.library);PlzScan*s=plz_scan_new(root,0,0,found,&c);assert(s);
 assert(plz_scan_step(s,0)==PLZ_SCAN_ACTIVE);assert(!plz_scan_stats(s).visited);
 PlzScanState st;unsigned ticks=0;do{st=plz_scan_step(s,1);assert(++ticks<100);}while(st==PLZ_SCAN_ACTIVE);
 assert(st==PLZ_SCAN_DONE&&c.n==5&&c.nro==2&&c.nup==1&&c.bad==1&&c.unsupported==1&&c.backend==1);
 PlzScanStats stats=plz_scan_stats(s);assert(stats.excluded==2&&stats.symlinks==1&&stats.candidates==5);
 assert(plz_entry_count(c.library)==3);assert(plz_entry_find(c.library,"sdmc:/Games/deep/valid.NUP")->kind==PLZ_NUP_INVENTORY);assert(!plz_entry_find(c.library,"sdmc:/switch/nx2-brerun/saves/secret.nup"));plz_library_free(c.library);
 plz_scan_free(s);puts("PASS: header-only mixed NRO/NUP scan, nested path, case-insensitive extensions, backend save exclusion, safe shortcut probe, symlink skip");
 s=plz_scan_new(root,1,0,NULL,NULL);do{st=plz_scan_step(s,16);}while(st==PLZ_SCAN_ACTIVE);assert(st==PLZ_SCAN_PARTIAL&&plz_scan_stats(s).depth_skipped);plz_scan_free(s);
 s=plz_scan_new(root,0,1,NULL,NULL);do{st=plz_scan_step(s,16);}while(st==PLZ_SCAN_ACTIVE);assert(st==PLZ_SCAN_CAPPED&&plz_scan_stats(s).visited==1);plz_scan_free(s);
 s=plz_scan_new(root,0,0,NULL,NULL);plz_scan_cancel(s);assert(plz_scan_step(s,16)==PLZ_SCAN_CANCELLED);plz_scan_free(s);
 s=plz_scan_new("/definitely/nonexistent-plaza-root",0,0,NULL,NULL);assert(plz_scan_step(s,16)==PLZ_SCAN_PARTIAL);plz_scan_free(s);
 puts("PASS: limits, partial root errors and cancellation");
 remove_rel(root,"switch/Plaza-NX2/icons/not-an-app.nro");remove_rel(root,"switch/Plaza-NX2/themes/not-a-game.nup");rmdir_rel(root,"switch/Plaza-NX2/icons");rmdir_rel(root,"switch/Plaza-NX2/themes");rmdir_rel(root,"switch/Plaza-NX2");
 remove_rel(root,"switch/Tools.NRO");remove_rel(root,"switch/nx2-brerun/nx2-brerun.nro");remove_rel(root,"switch/nx2-brerun/saves/secret.nup");remove_rel(root,"Games/deep/valid.NUP");remove_rel(root,"Games/bad.nup");remove_rel(root,"Games/future.nup");remove_rel(root,"Games/link.nup");
 rmdir_rel(root,"switch/nx2-brerun/saves");rmdir_rel(root,"switch/nx2-brerun");rmdir_rel(root,"switch");rmdir_rel(root,"Games/deep");rmdir_rel(root,"Games");assert(!rmdir(root));
}
