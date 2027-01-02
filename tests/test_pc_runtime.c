/* SPDX-License-Identifier: ISC; synthetic fixtures, no actual game assets. */
#define _POSIX_C_SOURCE 200809L
#include "pc_runtime.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
static void path(char*out,const char*root,const char*relative){assert(snprintf(out,512,"%s/%s",root,relative)>0);}
static void file(const char*p,const void*b,size_t n){FILE*f=fopen(p,"wb");assert(f&&fwrite(b,1,n,f)==n&&!fclose(f));}
static void nro(const char*p,unsigned v){unsigned char raw[128]={0};memcpy(raw+16,"NRO0",4);raw[24]=128;raw[60]=(unsigned char)v;file(p,raw,sizeof raw);}
static unsigned launches;static bool available(void*c){(void)c;return true;}static bool launch(void*c,const char*p,const char*a){(void)c;assert(!strcmp(p,"sdmc:/switch/butterscotch/butterscotch.nro"));assert(!strcmp(a,"\"sdmc:/switch/butterscotch/butterscotch.nro\""));launches++;return true;}
int main(void){char root[]="/tmp/plz-rt-XXXXXX",p[512],q[512],c[512],asset[512];assert(mkdtemp(root));path(p,root,"switch");assert(!mkdir(p,0700));path(q,root,"switch/butterscotch");assert(!mkdir(q,0700));path(c,root,"config");assert(!mkdir(c,0700));path(p,root,"switch/butterscotch/butterscotch.nro");nro(p,1);path(asset,root,"switch/butterscotch/data.win");file(asset,"Synthetic marker only",21);
 PlzSession*s=plz_session_new(root,c,32);assert(s);while(plz_session_scan_state(s)==PLZ_SCAN_ACTIVE)plz_session_tick(s,32);
 PlzRuntimeReview r;PlzLaunchResult out;PlzLoader loader={available,launch,NULL};assert(plz_runtime_descriptor(PLZ_RUNTIME_BUTTERSCOTCH)->evidence==PLZ_RT_UPSTREAM_ARTIFACT);assert(plz_runtime_review(s,PLZ_RUNTIME_BUTTERSCOTCH,NULL,NULL,&r)==PLZ_RT_OK&&r.marker_size==21);assert(plz_runtime_launch(s,&r,false,&loader,&out)==PLZ_RT_CONFIRM_REQUIRED&&!launches);assert(plz_runtime_launch(s,&r,true,&loader,&out)==PLZ_RT_OK&&out==PLZ_LAUNCH_READY&&launches==1);
 assert(!unlink(asset));assert(plz_runtime_launch(s,&r,true,&loader,&out)==PLZ_RT_MARKER_MISSING&&launches==1);file(asset,"Different marker size",20);assert(plz_runtime_launch(s,&r,true,&loader,&out)==PLZ_RT_CHANGED&&launches==1);file(asset,"Synthetic marker only",21);nro(p,2);assert(plz_runtime_launch(s,&r,true,&loader,&out)==PLZ_RT_CHANGED&&launches==1);assert(plz_runtime_review(s,PLZ_RUNTIME_BUTTERSCOTCH,NULL,NULL,&r)==PLZ_RT_OK);assert(plz_runtime_launch(s,&r,true,NULL,&out)==PLZ_RT_OK&&out==PLZ_LAUNCH_UNAVAILABLE&&launches==1);
 assert(!unlink(p));assert(plz_runtime_launch(s,&r,true,&loader,&out)==PLZ_RT_NRO_MISSING_OR_STALE&&launches==1);nro(p,2);assert(!unlink(asset));assert(!symlink(p,asset));assert(plz_runtime_review(s,PLZ_RUNTIME_BUTTERSCOTCH,NULL,NULL,&r)==PLZ_RT_INVALID_MARKER);assert(!unlink(asset));file(asset,"Synthetic marker only",21);
 assert(plz_runtime_review(s,PLZ_RUNTIME_BUTTERSCOTCH,"sdmc:/switch/other.nro",NULL,&r)==PLZ_RT_INVALID_PATH);assert(plz_runtime_review(s,PLZ_RUNTIME_USER_PORT,"sdmc:/switch/../kaihen/test.nro","sdmc:/switch/butterscotch/data.win",&r)==PLZ_RT_INVALID_PATH);assert(plz_runtime_review(s,PLZ_RUNTIME_USER_PORT,"sdmc:/switch/butterscotch/butterscotch.nro","sdmc:/switch/butterscotch/saves/game.dat",&r)==PLZ_RT_INVALID_PATH);assert(plz_runtime_review(s,PLZ_RUNTIME_USER_PORT,"sdmc:/switch/butterscotch/butterscotch.nro","sdmc:/switch/butterscotch/data.win",&r)==PLZ_RT_OK);
 char doom[512],dn[512],dw[512];path(doom,root,"switch/doom");assert(!mkdir(doom,0700));path(dn,doom,"doom.nro");path(dw,doom,"doom2.wad");nro(dn,0);file(dw,"IWAD",4);
 assert(plz_runtime_descriptor(PLZ_RUNTIME_DOOM)->expected_sha256&&!strcmp(plz_runtime_descriptor(PLZ_RUNTIME_DOOM)->expected_sha256,"fead81ce9a3c6303f874453c6e402a62a350c9b42a9b5a3384b3fbfb56310108"));
 assert(plz_runtime_review_root(root,PLZ_RUNTIME_DOOM,NULL,NULL,NULL,NULL,&r)==PLZ_RT_NRO_HASH_MISMATCH&&!r.nro[0]);assert(!unlink(dn)&&!unlink(dw)&&!rmdir(doom));
 for(unsigned k=PLZ_RUNTIME_XASH3D;k<PLZ_RUNTIME_DOOM;k++)assert(plz_runtime_review(s,(PlzRuntimeKind)k,NULL,NULL,&r)==PLZ_RT_NOT_SUPPORTED);
 assert(launches==1);plz_session_free(s);assert(!unlink(p)&&!unlink(asset)&&!rmdir(q));path(p,root,"switch");assert(!rmdir(p));/* Session may create its own checkpoint under config; never test/modify other source files. */path(p,c,"discovery-index.v1");(void)unlink(p);path(p,c,"discovery-index.v1.bak");(void)unlink(p);(void)rmdir(c);(void)rmdir(root);puts("PASS runtime descriptors, explicit confirm, exact ordinary NRO path/argv, marker absence/change, runtime SHA change, symlink and protected path rejection, unavailable candidate gating");}
