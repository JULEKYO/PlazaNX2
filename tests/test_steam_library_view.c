/* SPDX-License-Identifier: ISC — host-only synthetic metadata, no account. */
#define _POSIX_C_SOURCE 200809L
#include <switch.h>
#include "steam_library_view.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
static void sleep_ns(uint64_t n){struct timespec t={(time_t)(n/1000000000u),(long)(n%1000000000u)};nanosleep(&t,NULL);}
#include "background_worker_thread_stub.h"
static const char good[]="PLZSTEAM1\n2027-01-02T09:00:00Z\n3\n2\tZulu\n1\tAlpha\n3\t日本語\n";
static void writefile(const char*p,const char*s){FILE*f=fopen(p,"wb");assert(f&&fputs(s,f)>=0&&!fclose(f));}
static void wait_view(PlzSteamView*v){for(unsigned i=0;i<2000&&v->worker;i++){plz_steam_view_tick(v);sleep_ns(1000000);}assert(!v->worker);}
static void rect(void*x,PlzRect r,int radius,uint32_t c){(void)radius;(void)c;(*(unsigned*)x)++;assert(r.x>=0&&r.y>=0&&r.w>0&&r.h>0&&r.x+r.w<=1280&&r.y+r.h<=720);}
static void text(void*x,PlzRect r,int sz,uint32_t c,PlzTextAlign a,const char*s){(void)a;assert(sz>0&&s);rect(x,r,0,c);}
static void paint(const PlzSteamView*v){unsigned seen=0;PlzPaint p={rect,text,&seen,NULL};for(int st=0;st<PLZ_STYLE_COUNT;st++)plz_steam_view_paint(v,&p,(PlzStyle)st,NULL);assert(seen>20);}
int main(void){
 PlzSteamSnapshot*s=calloc(1,sizeof*s);assert(s);
 assert(plz_steam_snapshot_parse((const unsigned char*)good,strlen(good),s)&&s->count==3&&s->record[0].appid==1&&s->record[1].appid==2&&s->record[2].appid==3);
 const char*bad[]={"PLZSTEAM1\n2027-02-29T09:00:00Z\n0\n","PLZSTEAM1\n2027-01-02T09:00:00Z\n513\n","PLZSTEAM1\n2027-01-02T09:00:00Z\n2\n1\tA\n1\tB\n","PLZSTEAM1\n2027-01-02T09:00:00Z\n1\n4294967296\tA\n","PLZSTEAM1\n2027-01-02T09:00:00Z\n1\n1\t\xc0\x80\n","PLZSTEAM1\n2027-01-02T09:00:00Z\n1\n1\t\xe2\x80\xae" "A\n","PLZSTEAM1\n2027-01-02T09:00:00Z\n1\n1\tA\tB\n","PLZSTEAM1\n2027-01-02T09:00:00Z\n0\nextra\n","PLZSTEAM1\n2027-01-02T09:00:00Z\n1\n1\tA"};
 for(size_t i=0;i<sizeof bad/sizeof*bad;i++)assert(!plz_steam_snapshot_parse((const unsigned char*)bad[i],strlen(bad[i]),s)&&!s->count);
 const char empty[]="PLZSTEAM1\n2028-02-29T09:00:00Z\n0\n";assert(plz_steam_snapshot_parse((const unsigned char*)empty,strlen(empty),s)&&!s->count);
 assert(!plz_steam_snapshot_parse((const unsigned char*)empty,PLZ_STEAM_MAX_BYTES+1,s));
 char root[]="/tmp/plz-steam-view-XXXXXX",sw[512],dir[512],path[512],unrelated[512];assert(mkdtemp(root));snprintf(sw,sizeof sw,"%s/switch",root);snprintf(dir,sizeof dir,"%s/switch/Plaza-NX2",root);snprintf(path,sizeof path,"%s/%s",root,PLZ_STEAM_FILENAME);snprintf(unrelated,sizeof unrelated,"%s/save.txt",root);assert(!mkdir(sw,0700)&&!mkdir(dir,0700));writefile(unrelated,"untouched");
 PlzSteamView v={0};assert(plz_steam_view_open(&v,root)&&v.result==PLZ_STEAM_IDLE&&!v.worker);paint(&v);plz_steam_view_command(&v,PLZ_STEAM_REFRESH);wait_view(&v);assert(v.result==PLZ_STEAM_MISSING);paint(&v);
 writefile(path,good);plz_steam_view_touch(&v,760,685);wait_view(&v);assert(v.result==PLZ_STEAM_READY&&v.count==3);paint(&v);
 plz_steam_view_touch(&v,330,676);assert(v.official_help);paint(&v);
 plz_steam_view_touch(&v,1100,676);assert(!v.official_help&&v.selected==0&&v.count==3);
 plz_steam_view_touch(&v,479,416);assert(v.category==1&&v.count==1);plz_steam_view_touch(&v,355,416);assert(v.category==0&&v.count==3);
 plz_steam_view_touch(&v,1010,31);assert(v.keyboard);plz_steam_view_touch(&v,123,313);assert(!strcmp(v.query,"A")&&v.count==1);paint(&v);
 plz_steam_view_command(&v,PLZ_STEAM_BACK);plz_steam_view_touch(&v,124,230);assert(v.detail&&v.snapshot->record[v.filtered[v.selected]].appid==1);paint(&v);
 plz_steam_view_command(&v,PLZ_STEAM_BACK);assert(!v.detail&&v.count==1);plz_steam_view_command(&v,PLZ_STEAM_SEARCH);v.key=38;plz_steam_view_command(&v,PLZ_STEAM_ACCEPT);assert(!*v.query&&v.count==3);plz_steam_view_command(&v,PLZ_STEAM_BACK);
 writefile(path,bad[0]);plz_steam_view_command(&v,PLZ_STEAM_REFRESH);wait_view(&v);assert(v.result==PLZ_STEAM_INVALID&&!v.snapshot&&!v.count);paint(&v);
 assert(!unlink(path));assert(!symlink(unrelated,path));assert(plz_steam_snapshot_load(root,s)==PLZ_STEAM_INVALID);assert(!unlink(path));writefile(path,good);plz_steam_view_command(&v,PLZ_STEAM_REFRESH);plz_steam_view_command(&v,PLZ_STEAM_BACK);wait_view(&v);assert(!v.active);
 FILE*f=fopen(unrelated,"rb");char verify[16];assert(f&&fgets(verify,sizeof verify,f)&&!strcmp(verify,"untouched")&&!fclose(f));
 assert(!unlink(path)&&!unlink(unrelated)&&!rmdir(dir)&&!rmdir(sw)&&!rmdir(root));free(s);puts("PASS Steam metadata parser, bounded UTF-8/IDs/date, duplicate/path rejection, threaded explicit reload, categories/search/details, six styles, read-only cancellation");
}
