/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "music_source.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <sys/stat.h>
#include <unistd.h>
static void copy(const char*from,const char*to){
 FILE*in=fopen(from,"rb"),*out=fopen(to,"wb");assert(in&&out);unsigned char b[4096];size_t n;
 while((n=fread(b,1,sizeof b,in))!=0)assert(fwrite(b,1,n,out)==n);
 assert(!ferror(in)&&!fclose(in)&&!fclose(out));
}
static void bad(const char*p){FILE*f=fopen(p,"wb");assert(f&&fputs("invalid",f)>=0&&!fclose(f));}
int main(int argc,char**argv){
 assert(argc==2);char dir[]="/tmp/plaza-cloud-lantern-XXXXXX";assert(mkdtemp(dir));
 char root[100],legacy[100],builtin[120],music[160],user[160],old[160];
 snprintf(root,sizeof root,"%s/new",dir);snprintf(legacy,sizeof legacy,"%s/old",dir);
 snprintf(builtin,sizeof builtin,"%s/builtin",root);assert(!mkdir(root,0700)&&!mkdir(legacy,0700)&&!mkdir(builtin,0700));
 snprintf(music,sizeof music,"%s/cloud-lantern.mp3",builtin);copy(argv[1],music);
 snprintf(user,sizeof user,"%s/homebrew-channel.mp3",root);snprintf(old,sizeof old,"%s/homebrew-channel.mp3",legacy);
 PlazaAudioMixer*m=plazaAudioCreate();assert(m);
 PlzMusicResult r=plz_music_load(m,root,legacy,NULL,true);assert(r.state==PLZ_MUSIC_MISSING); /* default must not use Cloud Lantern */
 r=plz_music_load_hbc(m,root,legacy,true);assert(r.state==PLZ_MUSIC_ORIGINAL&&!strcmp(r.path,music));
 PlazaAudioTransport t=plazaAudioTransport(m);assert(t.duration>=1536000&&t.duration<1540000);
 int16_t pcm[1024*2];uint64_t nonzero=0;int max_step=0,previous=0;unsigned wraps=0;uint64_t pos=0;
 for(unsigned i=0;i<3200;i++){
  assert(plazaAudioRender(m,pcm,1024)==PLAZA_AUDIO_OK);
  for(unsigned j=0;j<1024;j++){int n=pcm[j*2];if(n)nonzero++;int delta=abs(n-previous);if(delta>max_step)max_step=delta;previous=n;}
  t=plazaAudioTransport(m);if(t.position<pos)wraps++;pos=t.position;
 }
 assert(nonzero>2000000&&max_step<5000&&wraps>=2&&plazaAudioStats(m).stream_errors==0);
 copy(argv[1],old);r=plz_music_load_hbc(m,root,legacy,true);assert(r.state==PLZ_MUSIC_LOADED&&!strcmp(r.path,old));
 copy(argv[1],user);r=plz_music_load_hbc(m,root,legacy,true);assert(r.state==PLZ_MUSIC_LOADED&&!strcmp(r.path,user));
 assert(!unlink(old));bad(user);r=plz_music_load_hbc(m,root,legacy,true);assert(r.state==PLZ_MUSIC_BAD_FILE&&!strcmp(r.path,user));assert(!unlink(user));
 r=plz_music_load_hbc(m,root,legacy,false);assert(r.state==PLZ_MUSIC_OFF);
 plazaAudioDestroy(m);assert(!unlink(music)&&!rmdir(builtin)&&!rmdir(root)&&!rmdir(legacy)&&!rmdir(dir));
 printf("PASS Cloud Lantern actual MP3 mixer loop: %llu nonzero frames, %u wraps, max delta %d; mode separation and custom source precedence\n",(unsigned long long)nonzero,wraps,max_step);
}
