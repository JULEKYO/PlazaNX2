/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include <switch.h>
#include "store_view.h"
#include "plaza_catalog.h"
#include "sha256.h"
#include "raster.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/stat.h>
#include <unistd.h>
static void sleep_ns(uint64_t n){struct timespec t={(time_t)(n/1000000000u),(long)(n%1000000000u)};nanosleep(&t,NULL);}
#include "background_worker_thread_stub.h"
static void path(char*out,const char*a,const char*b){int n=snprintf(out,768,"%s/%s",a,b);assert(n>0&&n<768);}
static void plain(const char*p,const char*s){FILE*f=fopen(p,"wb");assert(f&&fputs(s,f)>=0&&!fclose(f));}
static void pack(const char*p,const char*version,const char*data){
 PlzSha256 h;unsigned char d[32];char hex[65];plz_sha256_init(&h);plz_sha256_update(&h,data,strlen(data));plz_sha256_final(&h,d);for(size_t i=0;i<32;i++)snprintf(hex+i*2,3,"%02x",d[i]);
 FILE*f=fopen(p,"wb");assert(f);fprintf(f,"PLZADDON1\nid demo\nversion %s\nname Demo\ndescription Example data\ntarget nx2\nfile %zu %s assets/test.txt\nend\n%s",version,strlen(data),hex,data);assert(!fclose(f));
}
static void wait_view(PlzStoreView*v){for(size_t i=0;i<3000;i++){plz_store_view_tick(v);if(!v->busy)return;sleep_ns(1000000);}assert(!"worker timeout");}
static void rect(void*ctx,PlzRect r,int radius,uint32_t color){(void)radius;(void)color;unsigned*n=ctx;(*n)++;assert(r.x>=0&&r.y>=0&&r.w>0&&r.h>0&&r.x+r.w<=1280&&r.y+r.h<=720);}
static void text(void*ctx,PlzRect r,int size,uint32_t c,PlzTextAlign a,const char*s){(void)c;(void)a;assert(s&&size>0);rect(ctx,r,0,0);}
static uint64_t raster_hash(const PlzStoreView*v){
 const size_t size=1280u*720u*4u;
 uint8_t*pixels=malloc(size);assert(pixels);memset(pixels,0x55,size);
 PlzRaster r;assert(plz_raster_init(&r,pixels,1280u*4u,1280,720));
 PlzPaint p=plz_raster_paint(&r);plz_store_view_paint(v,&p,PLZ_SWITCH_2,NULL);
 uint64_t h=UINT64_C(14695981039346656037);for(size_t i=0;i<size;i++){h^=pixels[i];h*=UINT64_C(1099511628211);}
 free(pixels);return h;
}
static void paint(const PlzStoreView*v){unsigned n=0;PlzPaint p={rect,text,&n,NULL};for(int st=0;st<PLZ_STYLE_COUNT;st++)plz_store_view_paint(v,&p,(PlzStyle)st,NULL);assert(n>30);}
int main(void){
 char root[]="/tmp/plz-store-view-XXXXXX";assert(mkdtemp(root));char config[768],sd[768],addons[768],inbox[768],store[768],package[768],save[768],p[768];
 path(config,root,"config");path(sd,root,"sd");assert(!mkdir(config,0700)&&!mkdir(sd,0700));
 path(addons,config,"addons");path(inbox,config,"addon-inbox");path(store,config,"store");assert(!mkdir(inbox,0700)&&!mkdir(store,0700));
 path(package,inbox,"demo.plzaddon");pack(package,"1.0","first");path(save,sd,"save");plain(save,"unchanged");
 path(p,store,"core.json");
 plain(p,"{\"name\":\"Core\",\"packages\":[{\"name\":\"sample\",\"version\":\"1.0\",\"title\":\"Test App\",\"category\":\"Tools\",\"file\":\"sample.nro\",\"sha256\":\"ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad\",\"size\":3,\"direct_url\":\"https://hpak.ouncebrew.org/core/packages/sample/1.0\"}]}");
 assert(PLZ_PLAZA_COUNT==33);
 for(size_t i=0;i<PLZ_PLAZA_COUNT;i++){const PlzPlazaEntry*e=&plz_plaza_catalog[i];assert(*e->title&&*e->author&&*e->category&&*e->description&&strchr(e->repository,'/')&&*e->license&&*e->version);for(size_t j=0;j<i;j++)assert(strcmp(e->repository,plz_plaza_catalog[j].repository));}
 PlzStoreView clean={0};assert(plz_store_view_open(&clean,sd,addons,sd));assert(clean.count==PLZ_PLAZA_COUNT&&clean.tab==PLZ_STORE_INDEPENDENT);wait_view(&clean);assert(clean.count==PLZ_PLAZA_COUNT&&clean.snapshot->source[0]==PLZ_STORE_SOURCE_MISSING&&clean.snapshot->source[1]==PLZ_STORE_SOURCE_MISSING);plz_store_view_close(&clean);
 PlzStoreView readonly={0};assert(plz_store_view_open_catalog(&readonly,config,addons,sd));assert(readonly.catalog_only&&readonly.count==PLZ_PLAZA_COUNT);wait_view(&readonly);paint(&readonly);
 assert(readonly.category_sizes[0]==PLZ_PLAZA_COUNT&&readonly.category_count==9);
 size_t countsum=0;for(unsigned i=1;i<readonly.category_count;i++)countsum+=readonly.category_sizes[i];assert(countsum==PLZ_PLAZA_COUNT);
 plz_store_view_command(&readonly,PLZ_STORE_CMD_RIGHT);assert(readonly.selected==1);
 plz_store_view_command(&readonly,PLZ_STORE_CMD_DOWN);assert(readonly.selected==4);
 plz_store_view_command(&readonly,PLZ_STORE_CMD_PAGE_NEXT);assert(readonly.selected==10);
 plz_store_view_command(&readonly,PLZ_STORE_CMD_ACCEPT);assert(readonly.catalog_detail);paint(&readonly);
 plz_store_view_command(&readonly,PLZ_STORE_CMD_BACK);assert(!readonly.catalog_detail&&readonly.selected==10);
 /* Reach the newly expanded catalog's last page and detail with actual controls. */
 for(unsigned i=0;i<6;i++)plz_store_view_command(&readonly,PLZ_STORE_CMD_PAGE_NEXT);
 assert(readonly.selected==PLZ_PLAZA_COUNT-1&&readonly.filtered[readonly.selected]==PLZ_PLAZA_COUNT-1);
 assert(!strcmp(plz_plaza_catalog[readonly.filtered[readonly.selected]].title,"LOVE Potion"));
 plz_store_view_command(&readonly,PLZ_STORE_CMD_ACCEPT);assert(readonly.catalog_detail);paint(&readonly);
 plz_store_view_command(&readonly,PLZ_STORE_CMD_BACK);
 /* Search a newly added project via the real on-screen keyboard. */
 plz_store_view_command(&readonly,PLZ_STORE_CMD_Y);
 const char*q="SUDOKUL";
 for(;*q;q++){readonly.key=(size_t)(*q-'A');plz_store_view_command(&readonly,PLZ_STORE_CMD_ACCEPT);}
 assert(!strcmp(readonly.query,"SUDOKUL")&&readonly.count==1&&!strcmp(plz_plaza_catalog[readonly.filtered[0]].title,"SuDokuL"));
 paint(&readonly);readonly.key=38;plz_store_view_command(&readonly,PLZ_STORE_CMD_ACCEPT);
 assert(!readonly.query[0]&&readonly.count==PLZ_PLAZA_COUNT);
 plz_store_view_command(&readonly,PLZ_STORE_CMD_BACK);
 plz_store_view_touch(&readonly,58,172);assert(readonly.category==1&&readonly.count==readonly.category_sizes[1]);paint(&readonly);
 plz_store_view_touch(&readonly,320,99);assert(readonly.keyboard);plz_store_view_touch(&readonly,350,380);assert(!strcmp(readonly.query,"A"));paint(&readonly);
 plz_store_view_command(&readonly,PLZ_STORE_CMD_BACK);assert(!readonly.keyboard);
 plz_store_view_command(&readonly,PLZ_STORE_CMD_NEXT);assert(readonly.tab==PLZ_STORE_CATALOG&&readonly.count==1);paint(&readonly);
 /* Compatibility filters compose with category/search, and never imply verification. */
 plz_store_view_command(&readonly,PLZ_STORE_CMD_PLUS);assert(readonly.compat==PLZ_COMPAT_SWITCH1_LISTED&&!readonly.count);paint(&readonly);
 plz_store_view_touch(&readonly,1000,100);assert(readonly.compat==PLZ_COMPAT_SWITCH2_LISTED&&!readonly.count);paint(&readonly);
 plz_store_view_command(&readonly,PLZ_STORE_CMD_PLUS);assert(readonly.compat==PLZ_COMPAT_SWITCH2_VERIFIED&&!readonly.count);paint(&readonly);
 plz_store_view_command(&readonly,PLZ_STORE_CMD_PLUS);assert(readonly.compat==PLZ_COMPAT_SWITCH2_UNKNOWN&&readonly.count==1);paint(&readonly);
 plz_store_view_command(&readonly,PLZ_STORE_CMD_PLUS);assert(readonly.compat==PLZ_COMPAT_ALL&&readonly.count==1);
 plz_store_view_command(&readonly,PLZ_STORE_CMD_ACCEPT);assert(readonly.catalog_detail&&!readonly.confirm&&!readonly.preview&&!readonly.handoff[0]&&!readonly.busy&&access(addons,F_OK)!=0);paint(&readonly);
 plz_store_view_touch(&readonly,1170,680);assert(!readonly.catalog_detail&&readonly.active);
 plz_store_view_touch(&readonly,150,540);assert(readonly.tab==PLZ_STORE_INDEPENDENT);
 size_t n2=0;for(size_t i=0;i<PLZ_PLAZA_COUNT;i++)n2+=plz_plaza_catalog[i].switch2_documented;uint64_t all_pixels=raster_hash(&readonly);
 plz_store_view_command(&readonly,PLZ_STORE_CMD_PLUS);assert(readonly.compat==PLZ_COMPAT_SWITCH1_LISTED&&readonly.count==PLZ_PLAZA_COUNT-n2&&readonly.category_sizes[0]==readonly.count);paint(&readonly);
 plz_store_view_touch(&readonly,1000,100);assert(readonly.compat==PLZ_COMPAT_SWITCH2_LISTED&&readonly.count==n2);paint(&readonly);uint64_t listed_pixels=raster_hash(&readonly);assert(listed_pixels!=all_pixels);
 plz_store_view_command(&readonly,PLZ_STORE_CMD_Y);const char*name="KAIPLAYER";for(;*name;name++){readonly.key=(size_t)(*name-'A');plz_store_view_command(&readonly,PLZ_STORE_CMD_ACCEPT);}
 assert(readonly.count==1&&!strcmp(plz_plaza_catalog[readonly.filtered[0]].title,"KaiPlayer"));
 plz_store_view_command(&readonly,PLZ_STORE_CMD_BACK);
 plz_store_view_command(&readonly,PLZ_STORE_CMD_PLUS);assert(readonly.compat==PLZ_COMPAT_SWITCH2_VERIFIED&&!readonly.count&&!readonly.catalog_detail);paint(&readonly);uint64_t verified_pixels=raster_hash(&readonly);assert(verified_pixels!=listed_pixels&&verified_pixels!=all_pixels);
 plz_store_view_command(&readonly,PLZ_STORE_CMD_PLUS);assert(!readonly.count);paint(&readonly);
 plz_store_view_touch(&readonly,1000,100);assert(readonly.compat==PLZ_COMPAT_ALL&&readonly.count==1);
 plz_store_view_touch(&readonly,150,583);assert(readonly.tab==PLZ_STORE_CATALOG);plz_store_view_touch(&readonly,450,200);assert(readonly.catalog_detail&&!readonly.confirm&&!readonly.handoff[0]);
 plz_store_view_command(&readonly,PLZ_STORE_CMD_BACK);plz_store_view_command(&readonly,PLZ_STORE_CMD_BACK);assert(!readonly.active&&!readonly.worker&&access(addons,F_OK)!=0);
 PlzStoreView v={0};assert(plz_store_view_open(&v,config,addons,sd));assert(v.tab==PLZ_STORE_INDEPENDENT&&v.count==PLZ_PLAZA_COUNT);paint(&v);wait_view(&v);
 assert(v.count==PLZ_PLAZA_COUNT&&v.category_count==9);
 for(size_t i=0;i<PLZ_PLAZA_COUNT;i++){assert(v.selected==i);paint(&v);if(i+1<PLZ_PLAZA_COUNT)plz_store_view_command(&v,PLZ_STORE_CMD_DOWN);}
 plz_store_view_command(&v,PLZ_STORE_CMD_PAGE_PREV);assert(v.selected==PLZ_PLAZA_COUNT-7);plz_store_view_touch(&v,50,570);assert(v.selected==PLZ_PLAZA_COUNT-13);
 size_t total=0;for(unsigned i=1;i<v.category_count;i++){plz_store_view_command(&v,PLZ_STORE_CMD_MINUS);assert(v.category==i&&v.count);total+=v.count;paint(&v);}assert(total==PLZ_PLAZA_COUNT);
 plz_store_view_command(&v,PLZ_STORE_CMD_MINUS);assert(!v.category&&v.count==PLZ_PLAZA_COUNT);
 assert(plz_plaza_matches(&plz_plaza_catalog[0],"bErNaRdO","Games")&&!plz_plaza_matches(&plz_plaza_catalog[0],"2048","Media"));
 plz_store_view_command(&v,PLZ_STORE_CMD_Y);plz_store_view_command(&v,PLZ_STORE_CMD_ACCEPT);assert(!strcmp(v.query,"A")&&v.count>=1);plz_store_view_command(&v,PLZ_STORE_CMD_BACK);
 plz_store_view_command(&v,PLZ_STORE_CMD_PREV);assert(v.tab==PLZ_STORE_CATALOG);
 assert(v.snapshot&&v.count==1&&v.snapshot->source[0]==PLZ_STORE_SOURCE_READY&&v.snapshot->source[1]==PLZ_STORE_SOURCE_MISSING);assert(v.category_count==2&&!strcmp(v.categories[1],"Tools"));plz_store_view_command(&v,PLZ_STORE_CMD_MINUS);assert(v.category==1&&v.count==1);plz_store_view_command(&v,PLZ_STORE_CMD_MINUS);assert(v.category==0);paint(&v);
 plz_store_view_command(&v,PLZ_STORE_CMD_Y);assert(v.keyboard);paint(&v);
 /* A key filters title or name, and B returns without launching. */
 plz_store_view_command(&v,PLZ_STORE_CMD_ACCEPT);assert(!strcmp(v.query,"A")&&v.count==1);plz_store_view_command(&v,PLZ_STORE_CMD_BACK);
 plz_store_view_command(&v,PLZ_STORE_CMD_PLUS);assert(v.confirm);paint(&v);plz_store_view_command(&v,PLZ_STORE_CMD_BACK);assert(!v.confirm);
 plz_store_view_command(&v,PLZ_STORE_CMD_PLUS);plz_store_view_command(&v,PLZ_STORE_CMD_ACCEPT);wait_view(&v);assert(!v.handoff[0]&&strstr(v.notice,"Install official"));
 plz_store_view_touch(&v,500,95);assert(v.tab==PLZ_STORE_INBOX&&v.count==1);paint(&v);
 plz_store_view_command(&v,PLZ_STORE_CMD_ACCEPT);wait_view(&v);assert(v.preview&&v.preview->preview&&v.preview->package_bytes>0);paint(&v);
 plz_store_view_command(&v,PLZ_STORE_CMD_BACK);assert(!v.preview&&access(addons,F_OK)!=0);
 plz_store_view_command(&v,PLZ_STORE_CMD_ACCEPT);wait_view(&v);assert(v.preview);pack(package,"2.0","changed");plz_store_view_command(&v,PLZ_STORE_CMD_ACCEPT);wait_view(&v);assert(!v.preview&&strstr(v.notice,"Checksum changed")&&access(addons,F_OK)!=0);
 plz_store_view_command(&v,PLZ_STORE_CMD_ACCEPT);wait_view(&v);assert(v.preview&&!strcmp(v.preview->preview->version,"2.0"));
 plz_store_view_touch(&v,300,555);wait_view(&v);assert(v.snapshot&&v.snapshot->installed_count==1&&!strcmp(v.notice,"OK"));
 plz_store_view_command(&v,PLZ_STORE_CMD_NEXT);assert(v.tab==PLZ_STORE_INSTALLED&&v.count==1);paint(&v);
 assert(v.snapshot->installed[0].state.enabled);
 plz_store_view_command(&v,PLZ_STORE_CMD_ACCEPT);assert(v.confirm);plz_store_view_command(&v,PLZ_STORE_CMD_ACCEPT);wait_view(&v);assert(!v.snapshot->installed[0].state.enabled);
 plz_store_view_command(&v,PLZ_STORE_CMD_Y);assert(v.confirm);plz_store_view_command(&v,PLZ_STORE_CMD_ACCEPT);wait_view(&v);assert(!v.snapshot->installed[0].state.current[0]&&v.snapshot->installed[0].state.previous[0]);
 plz_store_view_command(&v,PLZ_STORE_CMD_PLUS);assert(v.confirm);plz_store_view_command(&v,PLZ_STORE_CMD_ACCEPT);wait_view(&v);assert(v.snapshot->installed[0].state.enabled);
 char data[20];size_t n;assert(plz_addon_read(addons,"demo","assets/test.txt",data,sizeof data,&n)==PLZ_ADDON_OK&&n==7&&!memcmp(data,"changed",7));
 plz_store_view_command(&v,PLZ_STORE_CMD_BACK);assert(!v.active&&!v.worker);
 FILE*f=fopen(save,"rb");assert(f&&fgets(data,sizeof data,f)&&!strcmp(data,"unchanged")&&!fclose(f));
 /* Pure exact-identity validation helper tested with synthetic fingerprints.
  * Production calls it only with the pinned 1.0.3 release digests. */
 path(p,sd,"switch");assert(!mkdir(p,0700));char hpak[768],run[768],ldr[768],main[768],extra[768],handoff[PLZ_STORE_PATH_CAP];
 path(hpak,p,"hpak");assert(!mkdir(hpak,0700));path(run,hpak,"run");assert(!mkdir(run,0700));
 path(ldr,hpak,"hpak.nro");path(main,run,"hpak_main.nro");plain(ldr,"abc");plain(main,"abc");
 PlzStoreHandoffStamp stamp;const char*hash="ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad";
 assert(plz_store_test_hpak(sd,hash,hash,handoff,&stamp)==PLZ_ADDON_OK&&!strcmp(handoff,"sdmc:/switch/hpak/hpak.nro"));assert(plz_store_handoff_fresh(sd,handoff,&stamp));
 path(extra,run,"hpak_main.new");plain(extra,"staged");assert(plz_store_test_hpak(sd,hash,hash,handoff,&stamp)==PLZ_ADDON_CONFLICT&&!unlink(extra));
 path(extra,hpak,"other.nro");plain(extra,"unrelated");assert(plz_store_test_hpak(sd,hash,hash,handoff,&stamp)==PLZ_ADDON_CONFLICT&&!unlink(extra));
 path(extra,hpak,"hpak_main.bin");plain(extra,"legacy");assert(plz_store_test_hpak(sd,hash,hash,handoff,&stamp)==PLZ_ADDON_CONFLICT&&!unlink(extra));
 plain(main,"changed");assert(!plz_store_handoff_fresh(sd,"sdmc:/switch/hpak/hpak.nro",&stamp));assert(plz_store_test_hpak(sd,hash,hash,handoff,&stamp)==PLZ_ADDON_CHANGED);
 puts("PASS native-thread recording Store view: catalog, search, tabs, HPAK missing, preview/cancel, changed-file rejection, confirmed install, toggle/remove/rollback, six style paint geometry, save unchanged");
 return 0;
}
