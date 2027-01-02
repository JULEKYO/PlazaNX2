/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "local_update_view.h"
#include "sha256.h"
#include <switch.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>
#include <time.h>
#define N (128+56+0x4000)
static void *entry(void *arg){Thread*t=arg;t->entry(t->arg);return NULL;}
Result threadCreate(Thread*t,void(*fn)(void*),void*arg,void*s,size_t n,int p,int c){(void)s;(void)n;(void)p;(void)c;t->entry=fn;t->arg=arg;return 0;}
Result threadStart(Thread*t){return pthread_create(&t->id,NULL,entry,t);}
Result threadWaitForExit(Thread*t){return pthread_join(t->id,NULL);}
Result threadClose(Thread*t){(void)t;return 0;}
void mutexInit(Mutex*m){assert(!pthread_mutex_init(m,NULL));}
void mutexLock(Mutex*m){assert(!pthread_mutex_lock(m));}
void mutexUnlock(Mutex*m){assert(!pthread_mutex_unlock(m));}
static void put32(unsigned char*p,unsigned v){for(int i=0;i<4;i++)p[i]=(unsigned char)(v>>(i*8));}
static void nro(unsigned char b[N],unsigned seed,const char*v){memset(b,0,N);b[0]=(unsigned char)seed;memcpy(b+16,"NRO0",4);put32(b+24,128);memcpy(b+128,"ASET",4);put32(b+152,56);put32(b+160,0x4000);memcpy(b+184,"Plaza-NX2",9);memcpy(b+184+0x200,"JULEKYO",7);memcpy(b+184+0x3060,v,strlen(v));}
static void write_data(const char*path,const void*data,size_t n){FILE*f=fopen(path,"wb");assert(f&&fwrite(data,1,n,f)==n&&!fclose(f));}
static void text_file(const char*path,const char*s){write_data(path,s,strlen(s));}
static void equal(const char*path,const unsigned char*b){FILE*f=fopen(path,"rb");unsigned char z[N];assert(f&&fread(z,1,N,f)==N&&!memcmp(b,z,N)&&fgetc(f)==EOF&&!fclose(f));}
static void dir(const char*p){assert(!mkdir(p,0700));}
static const char live[]="sdmc:/switch/Plaza-NX2/Plaza-NX2.nro";
static const char candidate[]="sdmc:/switch/Plaza-NX2/update-inbox/switch/Plaza-NX2/Plaza-NX2.nro";
static const char manifest[]="sdmc:/switch/Plaza-NX2/update-inbox/SHA256SUMS.txt";
static void package(unsigned char*b){char hex[65],line[256];unsigned char raw[32];PlzSha256 h;plz_sha256_init(&h);plz_sha256_update(&h,b,N);plz_sha256_final(&h,raw);for(int i=0;i<32;i++)snprintf(hex+i*2,3,"%02x",raw[i]);snprintf(line,sizeof line,"%s  %s\n",hex,PLZ_LU_RELATIVE);write_data(candidate,b,N);text_file(manifest,line);}
static void settle(PlzLocalUpdateView*v){struct timespec n={0,1000000};for(unsigned k=0;k<2000&&v->worker;k++){nanosleep(&n,NULL);plz_local_update_poll(v);}assert(!v->worker&&v->stage==PLZ_LUV_RESULT);}
typedef struct {PlzRect rects[25];unsigned n;bool title,current,network,refresh,match;} Record;
static void check_rect(PlzRect r){assert(r.x>=0&&r.y>=0&&r.w>0&&r.h>0&&r.x+r.w<=1280&&r.y+r.h<=720);}
static void draw_rect(void*ctx,PlzRect r,int radius,uint32_t color){(void)ctx;(void)radius;(void)color;check_rect(r);}
static void draw_text(void*ctx,PlzRect r,int sz,uint32_t color,PlzTextAlign align,const char*s){(void)color;(void)align;assert(sz>0&&s);check_rect(r);Record*q=ctx;for(unsigned i=0;i<q->n;i++){PlzRect a=q->rects[i];assert(r.x+r.w<=a.x||r.x>=a.x+a.w||r.y+r.h<=a.y||r.y>=a.y+a.h);}assert(q->n<25);q->rects[q->n++]=r;q->title|=!strcmp(s,"Update Center");q->current|=strstr(s,"Version 0.1.0")!=NULL;q->network|=strstr(s,"Network release check: unavailable")!=NULL;q->refresh|=strstr(s,"Refresh local metadata")!=NULL;q->match|=strstr(s,"Manifest matches bytes")!=NULL;assert(!strstr(s,"Approve")&&!strstr(s,"stage")&&!strstr(s,"Hot Reload"));}
static void paint(const PlzLocalUpdateView*v,bool current,bool match){for(int s=0;s<PLZ_STYLE_COUNT;s++){Record r={0};PlzPaint p={draw_rect,draw_text,&r,NULL};plz_local_update_paint(v,&p,(PlzStyle)s,NULL);assert(r.title&&r.network&&r.current==current&&r.match==match&&r.refresh==(v->stage!=PLZ_LUV_PROBING));}}
int main(void){
 char tmp[]="/tmp/plz-update-dashboard-XXXXXX";assert(mkdtemp(tmp)&&!chdir(tmp));
 dir("sdmc:");dir("sdmc:/switch");dir("sdmc:/switch/Plaza-NX2");
 unsigned char a[N],b[N];nro(a,1,"0.1.0");nro(b,2,"0.2.0");write_data(live,a,N);text_file("sdmc:/hbmenu.nro","untouched");
 PlzLocalUpdateView v={0};plz_local_update_open_readonly(&v);assert(v.read_only&&v.stage==PLZ_LUV_INTRO);paint(&v,false,false);
 plz_local_update_command(&v,true,false);assert(v.stage==PLZ_LUV_PROBING);paint(&v,false,false);settle(&v);
 assert(v.current_result==PLZ_LU_OK&&!strcmp(v.current_image.version,"0.1.0")&&v.result==PLZ_LU_MISSING);paint(&v,true,false);
 dir("sdmc:/switch/Plaza-NX2/update-inbox");dir("sdmc:/switch/Plaza-NX2/update-inbox/switch");dir("sdmc:/switch/Plaza-NX2/update-inbox/switch/Plaza-NX2");text_file("sdmc:/switch/Plaza-NX2/update-inbox/BUILD-COMMIT.txt","1234567890abcdef1234567890abcdef12345678\n");package(b);
 plz_local_update_command(&v,true,false);settle(&v);assert(v.result==PLZ_LU_OK&&!strcmp(v.probe.candidate.version,"0.2.0"));paint(&v,true,true);
 /* Repeated A on valid manifest can only refresh. Never enter staging. */
 plz_local_update_command(&v,true,false);assert(v.stage==PLZ_LUV_PROBING);settle(&v);assert(v.stage!=PLZ_LUV_REVIEW&&v.result==PLZ_LU_OK);
 b[0]=33;write_data(candidate,b,N);plz_local_update_command(&v,true,false);settle(&v);assert(v.result==PLZ_LU_CHANGED&&v.current_result==PLZ_LU_OK);paint(&v,true,false);
 package(a);plz_local_update_command(&v,true,false);settle(&v);assert(v.result==PLZ_LU_SAME_VERSION);paint(&v,true,true);
 equal(live,a);equal(candidate,a);assert(access("sdmc:/switch/Plaza-NX2/.plaza-update",F_OK)!=0);
 plz_local_update_command(&v,false,true);assert(v.stage==PLZ_LUV_CLOSED&&!v.read_only);
 puts("PASS independent read-only Update Center: background refresh, missing inbox, matching manifest, altered bytes, same bytes, all six no-overlap views, no staging or replacement");
 return 0;
}
