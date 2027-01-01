#define _POSIX_C_SOURCE 200809L
#include "../src/app/stream_handoff.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
static void le32(unsigned char*p,unsigned v){for(unsigned i=0;i<4;i++)p[i]=(unsigned char)(v>>(i*8));}
static void fixture(const char *path,const char *name,const char *publisher,unsigned char tweak){
 unsigned char b[128+56+0x4000]={0};memcpy(b+16,"NRO0",4);le32(b+24,128);
 b[0]=tweak;memcpy(b+128,"ASET",4);le32(b+128+24,56);le32(b+128+32,0x4000);
 strcpy((char*)b+128+56,name);strcpy((char*)b+128+56+0x200,publisher);strcpy((char*)b+128+56+0x3060,"1.0.0");
 FILE*f=fopen(path,"wb");assert(f);assert(fwrite(b,1,sizeof b,f)==sizeof b);assert(!fclose(f));
}
int main(void){
 char d[]="/tmp/plz-stream-test-XXXXXX";assert(mkdtemp(d));assert(!chdir(d));assert(!mkdir("switch",0700));assert(!mkdir("switch/moonlight-nx2",0700));
 const char*path="switch/moonlight-nx2/moonlight-nx2.nro",*title="Super Moonlight NX2",*publisher="Azkali / UnderwaterOverground / David Kalil Braga";
 PlzStreamCandidate c;PlzStreamHandoff h;
 assert(plz_stream_probe(d,0,&c)==PLZ_STREAM_MISSING);
 fixture(path,"Moonlight impostor",publisher,0);assert(plz_stream_probe(d,0,&c)==PLZ_STREAM_UNMATCHED);
 fixture(path,title,"Someone else",0);assert(plz_stream_probe(d,0,&c)==PLZ_STREAM_UNMATCHED);
 fixture(path,title,publisher,0);assert(plz_stream_probe(d,0,&c)==PLZ_STREAM_CANDIDATE);assert(c.bytes==128+56+0x4000);
 assert(plz_stream_prepare(d,&c,false,&h)==PLZ_STREAM_DECLINED&&!*h.path&&!*h.argv);
 assert(plz_stream_prepare(d,&c,true,&h)==PLZ_STREAM_READY&&!strcmp(h.path,"sdmc:/switch/moonlight-nx2/moonlight-nx2.nro")&&!strcmp(h.argv,"\"sdmc:/switch/moonlight-nx2/moonlight-nx2.nro\""));
 fixture(path,title,publisher,1);assert(plz_stream_prepare(d,&c,true,&h)==PLZ_STREAM_CHANGED&&!*h.path);
 assert(!unlink(path));assert(!symlink("../other.nro",path));fixture("switch/other.nro",title,publisher,0);assert(plz_stream_probe(d,0,&c)==PLZ_STREAM_INVALID);
 assert(!unlink(path));assert(!unlink("switch/other.nro"));assert(!rmdir("switch/moonlight-nx2"));assert(!rmdir("switch"));assert(!chdir("/tmp"));assert(!rmdir(d));
 puts("PASS documented-path NRO/NACP probe, explicit SHA-bound consent, changed-file + symlink rejection, normal argv");
}
