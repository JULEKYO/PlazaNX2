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
int main(void){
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
