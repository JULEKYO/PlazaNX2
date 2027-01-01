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
int main(int argc,char**argv){
 assert(argc==2);assert(plazaAudioOpusAvailable());
 char root[]="/tmp/plaza-original-music-XXXXXX";assert(mkdtemp(root));char builtin[128],music[160],user[160],hbc[160];
 snprintf(builtin,sizeof builtin,"%s/builtin",root);assert(!mkdir(builtin,0700));
 snprintf(music,sizeof music,"%s/quiet-orbit.opus",builtin);copy(argv[1],music);
 snprintf(user,sizeof user,"%s/music.opus",root);
 snprintf(hbc,sizeof hbc,"%s/homebrew-channel.opus",root);
 PlazaAudioMixer*m=plazaAudioCreate();assert(m);
 PlzMusicResult r=plz_music_load(m,root,NULL,"Switch2",true);assert(r.state==PLZ_MUSIC_ORIGINAL&&!strcmp(r.path,music));
 PlazaAudioTransport t=plazaAudioTransport(m);assert(t.duration==1920000);
 int16_t pcm[1024*2];uint64_t nonzero=0;int max_step=0,previous=0;
 for(unsigned i=0;i<3800;i++){assert(plazaAudioRender(m,pcm,1024)==PLAZA_AUDIO_OK);
  for(unsigned j=0;j<1024;j++){int n=pcm[j*2];if(n)nonzero++;int delta=abs(n-previous);if(delta>max_step)max_step=delta;previous=n;}}
 assert(nonzero>1000000&&max_step<5000&&plazaAudioStats(m).stream_errors==0);
 assert(plazaAudioStats(m).music_active);
 copy(argv[1],user);r=plz_music_load(m,root,NULL,"Switch2",true);assert(r.state==PLZ_MUSIC_LOADED&&!strcmp(r.path,user));
 FILE*f=fopen(user,"wb");assert(f&&fputs("bad",f)>=0&&!fclose(f));
 r=plz_music_load(m,root,NULL,"Switch2",true);assert(r.state==PLZ_MUSIC_BAD_FILE&&!strcmp(r.path,user));
 assert(!unlink(user));
 r=plz_music_load_hbc(m,root,NULL,true);assert(r.state==PLZ_MUSIC_MISSING);
 copy(argv[1],hbc);r=plz_music_load_hbc(m,root,NULL,true);assert(r.state==PLZ_MUSIC_LOADED&&!strcmp(r.path,hbc));
 r=plz_music_load(m,root,NULL,"Switch2",false);assert(r.state==PLZ_MUSIC_OFF);
 plazaAudioDestroy(m);assert(!unlink(hbc)&&!unlink(music)&&!rmdir(builtin)&&!rmdir(root));
 printf("PASS original fallback priority, no HBC fallback, bad user preserved; %llu active frames, two loops, max step %d\n",(unsigned long long)nonzero,max_step);
}
