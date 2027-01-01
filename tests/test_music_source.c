#define _POSIX_C_SOURCE 200809L
#include "music_source.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
static void copy(const char*from,const char*to){
 FILE*in=fopen(from,"rb"),*out=fopen(to,"wb");assert(in&&out);unsigned char b[4096];size_t n;
 while((n=fread(b,1,sizeof b,in))!=0)assert(fwrite(b,1,n,out)==n);
 assert(!ferror(in)&&!fclose(in)&&!fclose(out));
}
static void wav(const char*p){
 static const unsigned char b[]={'R','I','F','F',38,0,0,0,'W','A','V','E','f','m','t',' ',16,0,0,0,1,0,1,0,0x80,0xbb,0,0,0,0x77,1,0,2,0,16,0,'d','a','t','a',2,0,0,0,0x10,0x27};
 FILE*f=fopen(p,"wb");assert(f&&fwrite(b,1,sizeof b,f)==sizeof b&&!fclose(f));
}
int main(int argc,char**argv){
 char d[]="/tmp/plaza-music-source-XXXXXX";assert(mkdtemp(d));
 char root[80],legacy[80],theme[160],global_wav[200],theme_wav[200],legacy_wav[200],legacy_opus[200],global_opus[200],themes[200];
 snprintf(root,sizeof root,"%s/new",d);snprintf(legacy,sizeof legacy,"%s/old",d);
 snprintf(themes,sizeof themes,"%s/themes",root);snprintf(theme,sizeof theme,"%s/themes/WiiU",root);
 assert(!mkdir(root,0700)&&!mkdir(legacy,0700)&&!mkdir(themes,0700)&&!mkdir(theme,0700));
 snprintf(global_wav,sizeof global_wav,"%s/music.wav",root);snprintf(theme_wav,sizeof theme_wav,"%s/music.wav",theme);
 snprintf(legacy_wav,sizeof legacy_wav,"%s/menu.wav",legacy);snprintf(legacy_opus,sizeof legacy_opus,"%s/menu.opus",legacy);
 snprintf(global_opus,sizeof global_opus,"%s/menu.opus",root);
 PlazaAudioMixer*m=plazaAudioCreate();assert(m);
 PlzMusicResult r=plz_music_load(m,root,legacy,"WiiU",true);assert(r.state==PLZ_MUSIC_MISSING);
 if(argc==2){copy(argv[1],legacy_opus);r=plz_music_load(m,root,legacy,"WiiU",true);if(plazaAudioOpusAvailable()){assert(r.state==PLZ_MUSIC_LOADED&&!strcmp(r.path,legacy_opus));copy(argv[1],global_opus);r=plz_music_load(m,root,legacy,"WiiU",true);assert(r.state==PLZ_MUSIC_LOADED&&!strcmp(r.path,global_opus));assert(!unlink(global_opus));}else assert(r.state==PLZ_MUSIC_NO_OPUS_DECODER);}
 wav(legacy_wav);r=plz_music_load(m,root,legacy,"WiiU",true);assert(r.state==PLZ_MUSIC_LOADED&&!strcmp(r.path,legacy_wav));
 wav(global_wav);r=plz_music_load(m,root,legacy,"WiiU",true);assert(r.state==PLZ_MUSIC_LOADED&&!strcmp(r.path,global_wav));
 FILE*f=fopen(theme_wav,"wb");assert(f&&fputs("bad",f)>=0&&!fclose(f));r=plz_music_load(m,root,legacy,"WiiU",true);assert(r.state==PLZ_MUSIC_LOADED&&!strcmp(r.path,global_wav));
 wav(theme_wav);r=plz_music_load(m,root,legacy,"WiiU",true);assert(r.state==PLZ_MUSIC_LOADED&&!strcmp(r.path,theme_wav));
 char hbc[200];snprintf(hbc,sizeof hbc,"%s/homebrew-channel.wav",root);
 r=plz_music_load_hbc(m,root,legacy,true);assert(r.state==PLZ_MUSIC_MISSING);
 wav(hbc);r=plz_music_load_hbc(m,root,legacy,true);assert(r.state==PLZ_MUSIC_LOADED&&!strcmp(r.path,hbc));
 assert(!unlink(hbc));
 r=plz_music_load(m,root,legacy,"WiiU",true);assert(r.state==PLZ_MUSIC_LOADED&&!strcmp(r.path,theme_wav));
 assert(!unlink(theme_wav)&&!unlink(global_wav)&&!unlink(legacy_wav));
 if(argc==2)assert(!unlink(legacy_opus));
 r=plz_music_load(m,root,legacy,"WiiU",true);assert(r.state==PLZ_MUSIC_MISSING&&plazaAudioStats(m).music_active);
 r=plz_music_load(m,root,legacy,"WiiU",false);assert(r.state==PLZ_MUSIC_OFF);
 plazaAudioDestroy(m);
 assert(!rmdir(theme)&&!rmdir(themes)&&!rmdir(root)&&!rmdir(legacy)&&!rmdir(d));
 puts("PASS missing, legacy/current menu.opus, WAV fallback, theme priority, invalid override, failed reload preservation and off");
}
