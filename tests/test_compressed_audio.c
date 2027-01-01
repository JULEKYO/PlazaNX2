/* SPDX-License-Identifier: ISC */
#include "mixer.h"
#include "local_player.h"
#include "local_catalog.h"
#include "music_source.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static void path(char*out,const char*root,const char*rel){assert(snprintf(out,1024,"%s/%s",root,rel)>0);}
static void render(PlazaAudioMixer*m,int16_t*out,size_t n){assert(plazaAudioRender(m,out,n)==PLAZA_AUDIO_OK);}
static long energy(const int16_t*p,size_t n){long e=0;for(size_t i=0;i<n;i++)e+=abs(p[i]);return e;}
static int16_t*full(PlazaAudioMixer*m,uint64_t duration){int16_t*p=malloc((size_t)duration*4);assert(p);for(uint64_t a=0;a<duration;){size_t n=duration-a>1024?1024:(size_t)(duration-a);render(m,p+a*2,n);a+=n;}return p;}
int main(int argc,char**argv){
 assert(argc==2);const char*root=argv[1];char mp3[1024],flac[1024],mono[1024],bad[1024],trunc[1024],wav[1024];
 path(mp3,root,"Music/Tone.mp3");path(flac,root,"Music/Tone.flac");path(mono,root,"Music/Mono.MP3");path(bad,root,"Music/Bad.mp3");path(trunc,root,"Music/Trunc.flac");path(wav,root,"reference.raw");
 PlazaAudioMixer*m=plazaAudioCreate();assert(m);uint64_t duration=0;
 assert(plazaAudioProbeMusic(flac,&duration)==PLAZA_AUDIO_OK&&duration==48000);
 assert(plazaAudioPlayMusicMode(m,flac,0,false)==PLAZA_AUDIO_OK);
 int16_t*decoded=full(m,duration),*ref=malloc((size_t)duration*4);assert(ref);
 FILE*f=fopen(wav,"rb");assert(f&&fread(ref,4,(size_t)duration,f)==duration&&!fclose(f));
 assert(!memcmp(ref,decoded,(size_t)duration*4));assert(!plazaAudioTransport(m).active);assert(energy(decoded,96000)>100000);
 assert(plazaAudioPlayMusic(m,flac,0)==PLAZA_AUDIO_OK);assert(plazaAudioSeekMusic(m,12345)==PLAZA_AUDIO_OK);
 int16_t b[2048];render(m,b,1024);assert(!memcmp(b,decoded+12345*2,sizeof b));
 assert(plazaAudioSeekMusic(m,47990)==PLAZA_AUDIO_OK);render(m,b,20);assert(!memcmp(b,decoded+47990*2,40)&&!memcmp(b+20,decoded,40));
 free(decoded);free(ref);
 assert(plazaAudioProbeMusic(mp3,&duration)==PLAZA_AUDIO_OK&&duration>=47999&&duration<=48001);
 assert(plazaAudioPlayMusicMode(m,mp3,0,false)==PLAZA_AUDIO_OK);decoded=full(m,duration);assert(energy(decoded,(size_t)duration*2)>100000&&plazaAudioStats(m).stream_errors==0);
 assert(plazaAudioPlayMusic(m,mp3,0)==PLAZA_AUDIO_OK);assert(plazaAudioSeekMusic(m,24000)==PLAZA_AUDIO_OK);render(m,b,1024);
 long err=0;for(size_t i=0;i<2048;i++)err+=abs((int)b[i]-decoded[24000*2+i]);assert(err<2048*16);
 assert(plazaAudioSeekMusic(m,duration-10)==PLAZA_AUDIO_OK);render(m,b,20);
 assert(energy(b,40)>100);free(decoded);
 assert(plazaAudioProbeMusic(mono,&duration)==PLAZA_AUDIO_OK&&duration>=23999&&duration<=24001);
 assert(plazaAudioPlayMusic(m,mono,0)==PLAZA_AUDIO_OK);render(m,b,1024);
 for(size_t i=0;i<1024;i++){assert(b[i*2]==b[i*2+1]);}assert(energy(b,2048)>10000);
 uint64_t before=plazaAudioTransport(m).position;assert(plazaAudioPlayMusic(m,bad,0)!=PLAZA_AUDIO_OK);assert(plazaAudioTransport(m).position==before);
 assert(plazaAudioPauseMusic(m,true)==PLAZA_AUDIO_OK);render(m,b,1024);assert(!energy(b,2048));assert(plazaAudioPauseMusic(m,false)==PLAZA_AUDIO_OK);
 /* A late-truncated FLAC may open based on valid STREAMINFO; stop at real
    decoder EOF/error rather than emitting manufactured content. */
 if(plazaAudioPlayMusicMode(m,trunc,0,false)==PLAZA_AUDIO_OK){for(unsigned i=0;i<60&&plazaAudioTransport(m).active;i++)render(m,b,1024);assert(!plazaAudioTransport(m).active&&plazaAudioStats(m).stream_errors>0);}
 PlzLocalCatalog*c=plz_local_catalog_open(root);assert(c);PlzCatalogStatus st={0};do{st=plz_local_catalog_step(c,16);}while(st.state==PLZ_CATALOG_SCANNING);assert(st.count>=3);
 PlzLocalPlayer*p=plz_local_create(m,root);assert(p);assert(plz_local_add(p,"Music/Tone.mp3")==PLZ_LOCAL_OK&&plz_local_add(p,"Music/Tone.flac")==PLZ_LOCAL_OK&&plz_local_add(p,"Music/Mono.MP3")==PLZ_LOCAL_OK);
 assert(plz_local_add(p,"Music/Bad.mp3")==PLZ_LOCAL_UNSUPPORTED);
 assert(plz_local_play(p,0)==PLZ_LOCAL_OK);assert(plz_local_next(p)==PLZ_LOCAL_OK&&plz_local_current(p)==1);
 assert(plz_local_render(p,b,1024)==PLZ_LOCAL_OK&&energy(b,2048)>10000);plz_local_destroy(p);plz_local_catalog_close(c);
 PlzMusicResult menu=plz_music_load(m,root,NULL,NULL,true);assert(menu.state==PLZ_MUSIC_LOADED&&strstr(menu.path,"music.flac"));
 assert(plazaAudioPlayMusic(m,mp3,100)==PLAZA_AUDIO_OK);render(m,b,1024);assert(energy(b,2048)>10000);
 plazaAudioDestroy(m);puts("PASS MP3/FLAC streaming, exact lossless PCM, 44.1k/32k conversion, seek, loop, pause, crossfade, corrupt refusal and real catalog/player/menu selection");
}
