#define _POSIX_C_SOURCE 200809L
#include "../src/audio/local_player.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
static void u16(FILE*f,unsigned x){fputc(x&255,f);fputc((x>>8)&255,f);}
static void u32(FILE*f,unsigned x){u16(f,x);u16(f,x>>16);}
static void wav(const char *p,unsigned rate,const int16_t *samples,size_t frames){
 FILE*f=fopen(p,"wb");assert(f);fwrite("RIFF",1,4,f);u32(f,36+(unsigned)frames*2);fwrite("WAVEfmt ",1,8,f);u32(f,16);u16(f,1);u16(f,1);u32(f,rate);u32(f,rate*2);u16(f,2);u16(f,16);fwrite("data",1,4,f);u32(f,(unsigned)frames*2);
 for(size_t i=0;i<frames;i++)u16(f,(uint16_t)samples[i]);
 assert(!fclose(f));
}
static void tags(const char *p){
 FILE*f=fopen(p,"r+b");assert(f);assert(!fseek(f,0,SEEK_END));long end=ftell(f);assert(end>12);
 fwrite("LIST",1,4,f);u32(f,4+12+14+12);fwrite("INFO",1,4,f);
 fwrite("INAM",1,4,f);u32(f,4);fwrite("Tag",1,4,f);
 fwrite("IART",1,4,f);u32(f,5);fwrite("Test",1,5,f);fputc(0,f);
 fwrite("IPRD",1,4,f);u32(f,4);fwrite("Set",1,4,f);
 long total=ftell(f);assert(total>end);assert(!fseek(f,4,SEEK_SET));u32(f,(unsigned)total-8);assert(!fclose(f));
}
static void txt(const char*p,const char*s){FILE*f=fopen(p,"wb");assert(f);fputs(s,f);assert(!fclose(f));}
static void samples(int16_t *out,const int16_t *expected,size_t n){for(size_t i=0;i<n;i++){assert(out[i*2]==expected[i]);assert(out[i*2+1]==expected[i]);}}
int main(void){
 char dir[]="/tmp/plz-local-music-XXXXXX";assert(mkdtemp(dir));assert(!chdir(dir));assert(!mkdir("sub",0700));
 int16_t a[]={1,2,3},b[]={100,200,300,400},rate[441];for(unsigned i=0;i<441;i++)rate[i]=(int16_t)(i*50);
 wav("a.wav",48000,a,3);wav("sub/b.WAV",48000,b,4);wav("rate.wav",44100,rate,441);tags("rate.wav");txt("bad.wav","NOT A WAV");
 assert(!symlink("a.wav","link.wav"));assert(!symlink("sub","alias"));
 PlazaAudioMixer *m=plazaAudioCreate();assert(m);PlzLocalPlayer*p=plz_local_create(m,dir);assert(p);
 assert(plz_local_add(p,"a.wav")==PLZ_LOCAL_OK);assert(plz_local_add(p,"a.wav")==PLZ_LOCAL_OK);assert(plz_local_count(p)==1);
 assert(plz_local_add(p,"../a.wav")==PLZ_LOCAL_INVALID);assert(plz_local_add(p,"/a.wav")==PLZ_LOCAL_INVALID);assert(plz_local_add(p,"https://a.wav")==PLZ_LOCAL_INVALID);
 assert(plz_local_add(p,"link.wav")==PLZ_LOCAL_IO);assert(plz_local_add(p,"alias/b.WAV")==PLZ_LOCAL_IO);assert(plz_local_add(p,"bad.wav")==PLZ_LOCAL_UNSUPPORTED);assert(plz_local_add(p,"something.mp3")==PLZ_LOCAL_UNSUPPORTED);
 txt("bad.m3u","sub/b.WAV\n../a.wav\n");assert(plz_local_import(p,"bad.m3u")==PLZ_LOCAL_INVALID);assert(plz_local_count(p)==1);
 txt("ok.m3u","#EXTM3U\r\n# local tracks\r\na.wav\r\nsub/b.WAV\n");assert(plz_local_import(p,"ok.m3u")==PLZ_LOCAL_OK);assert(plz_local_count(p)==2);
 assert(!strcmp(plz_local_track(p,1)->title,"b"));assert(plz_local_track(p,1)->duration==4);
 int16_t out[PLAZA_AUDIO_MAX_FRAMES*2];assert(plz_local_play(p,0)==PLZ_LOCAL_OK);
 assert(plz_local_render(p,out,9)==PLZ_LOCAL_END);samples(out,(int16_t[]){1,2,3,100,200,300,400,0,0},9);
 assert(plz_local_current(p)==SIZE_MAX);
 puts("PASS safe paths, duplicate, transactional M3U, metadata duration, decoder validation, gapless auto next and stop");
 assert(plz_local_play(p,1)==PLZ_LOCAL_OK);assert(plz_local_render(p,out,1)==PLZ_LOCAL_OK);samples(out,b,1);
 assert(plz_local_pause(p,true)==PLZ_LOCAL_OK);assert(plz_local_render(p,out,3)==PLZ_LOCAL_OK);samples(out,(int16_t[]){0,0,0},3);
 assert(plazaAudioTransport(m).position==1);assert(plz_local_seek(p,2)==PLZ_LOCAL_OK);assert(plz_local_pause(p,false)==PLZ_LOCAL_OK);
 assert(plz_local_render(p,out,3)==PLZ_LOCAL_END);samples(out,(int16_t[]){300,400,0},3);
 assert(plz_local_play(p,0)==PLZ_LOCAL_OK);assert(plz_local_seek(p,3)==PLZ_LOCAL_INVALID);plz_local_repeat(p,PLZ_LOCAL_REPEAT_ONE);
 assert(plz_local_render(p,out,8)==PLZ_LOCAL_OK);samples(out,(int16_t[]){1,2,3,1,2,3,1,2},8);
 plz_local_repeat(p,PLZ_LOCAL_REPEAT_ALL);assert(plz_local_play(p,1)==PLZ_LOCAL_OK);assert(plz_local_render(p,out,5)==PLZ_LOCAL_OK);samples(out,(int16_t[]){100,200,300,400,1},5);
 plz_local_shuffle(p,true,12345);assert(plz_local_play(p,1)==PLZ_LOCAL_OK);assert(plz_local_next(p)==PLZ_LOCAL_OK);assert(plz_local_current(p)==0);
 puts("PASS pause/resume, seek, repeat-one/all, shuffle order");
 assert(plz_local_add(p,"rate.wav")==PLZ_LOCAL_OK);assert(!strcmp(plz_local_track(p,2)->title,"Tag"));assert(!strcmp(plz_local_track(p,2)->artist,"Test"));assert(!strcmp(plz_local_track(p,2)->album,"Set"));assert(plz_local_play(p,2)==PLZ_LOCAL_OK);
 assert(plz_local_seek(p,100)==PLZ_LOCAL_OK);assert(plz_local_render(p,out,1)==PLZ_LOCAL_OK);
 unsigned phase=100*44100u, pos=phase/48000u;int expected=rate[pos]+(int)((int64_t)(rate[pos+1]-rate[pos])*(phase%48000u)/48000u);assert(out[0]==expected);
 assert(!unlink("a.wav"));assert(plz_local_play(p,0)==PLZ_LOCAL_IO);assert(plz_local_current(p)==2);
 puts("PASS rational resampling seek, missing replacement retains current playback");
 assert(plz_local_stop(p)==PLZ_LOCAL_END);plz_local_destroy(p);plazaAudioDestroy(m);
 unlink("link.wav");unlink("alias");unlink("sub/b.WAV");rmdir("sub");unlink("rate.wav");unlink("bad.wav");unlink("bad.m3u");unlink("ok.m3u");assert(!chdir("/tmp"));assert(!rmdir(dir));
}
