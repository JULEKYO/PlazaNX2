/* SPDX-License-Identifier: ISC */
#include "mixer.h"
#include "local_catalog.h"
#include "local_player.h"
#include "music_source.h"
#include "vorbis_source.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static void path(char*out,const char*r,const char*leaf){assert(snprintf(out,1024,"%s/%s",r,leaf)>0);}
static long energy(const int16_t*p,size_t n){long e=0;for(size_t i=0;i<n;i++)e+=abs(p[i]);return e;}
static void render(PlazaAudioMixer*m,int16_t*out,size_t n){assert(plazaAudioRender(m,out,n)==PLAZA_AUDIO_OK);}
static PlzOggKind kind(const char*p){FILE*f=fopen(p,"rb");assert(f&&!fseek(f,0,SEEK_END));long n=ftell(f);PlzOggKind k=plz_ogg_identify(f,n);assert(!fclose(f));return k;}
int main(int argc,char**argv){
 assert(argc==2);char stereo[1024],mono[1024],opus[1024],p[1024],refpath[1024];const char*root=argv[1];
 path(stereo,root,"Music/Tone.ogg");path(mono,root,"Music/Mono.OGG");path(opus,root,"Music/Opus-as-ogg.ogg");path(refpath,root,"reference.raw");
 assert(kind(stereo)==PLZ_OGG_VORBIS&&kind(mono)==PLZ_OGG_VORBIS&&kind(opus)==PLZ_OGG_OPUS);
 PlazaAudioMixer*m=plazaAudioCreate();assert(m);
 uint64_t dur=0;assert(plazaAudioProbeMusic(stereo,&dur)==PLAZA_AUDIO_OK&&dur==96000);
 assert(plazaAudioPlayMusicMode(m,stereo,0,false)==PLAZA_AUDIO_OK);
 int16_t*pcm=malloc((size_t)dur*4),*ref=malloc((size_t)dur*4);assert(pcm&&ref);
 for(size_t i=0;i<dur;){size_t n=dur-i>1024?1024:(size_t)dur-i;render(m,pcm+2*i,n);i+=n;}
 assert(!plazaAudioTransport(m).active&&plazaAudioStats(m).stream_errors==0);
 FILE*f=fopen(refpath,"rb");assert(f);size_t rn=fread(ref,4,(size_t)dur,f);assert(!fclose(f)&&rn>dur-1024);
 long err=0;for(size_t i=1024;i<2*(rn-1024);i++)err+=abs((int)pcm[i]-ref[i]);assert(err<(long)rn*4);
 assert(energy(pcm,(size_t)dur*2)>100000);
 assert(plazaAudioPlayMusic(m,stereo,0)==PLAZA_AUDIO_OK);int16_t b[2048];
 assert(plazaAudioSeekMusic(m,24567)==PLAZA_AUDIO_OK);render(m,b,1024);assert(!memcmp(b,pcm+24567*2,sizeof b));
 assert(plazaAudioSeekMusic(m,dur-10)==PLAZA_AUDIO_OK);render(m,b,20);assert(!memcmp(b,pcm+(dur-10)*2,40)&&!memcmp(b+20,pcm,40));
 free(pcm);free(ref);
 assert(plazaAudioProbeMusic(mono,&dur)==PLAZA_AUDIO_OK&&dur==48000);
 assert(plazaAudioPlayMusic(m,mono,0)==PLAZA_AUDIO_OK);render(m,b,1024);
 for(size_t i=0;i<1024;i++){assert(b[2*i]==b[2*i+1]);}assert(energy(b,2048)>10000);
 uint64_t prior=plazaAudioTransport(m).position;
 const char*bad[]={"Music/CRC.ogg","Music/Truncated.ogg","Music/Chain.ogg","Music/Unknown.ogg","Music/Surround.ogg","Music/HiRate.ogg","Music/BigGranule.ogg","Music/Sequence.ogg"};
 for(size_t i=0;i<sizeof bad/sizeof*bad;i++){path(p,root,bad[i]);assert(plazaAudioPlayMusic(m,p,0)!=PLAZA_AUDIO_OK&&plazaAudioTransport(m).position==prior);}
 assert(plazaAudioPauseMusic(m,true)==PLAZA_AUDIO_OK);render(m,b,1024);assert(!energy(b,2048));assert(plazaAudioPauseMusic(m,false)==PLAZA_AUDIO_OK);
#ifdef PLZ_HAVE_OPUSFILE
 assert(plazaAudioProbeMusic(opus,&dur)==PLAZA_AUDIO_OK&&dur==48000);
 assert(plazaAudioPlayMusic(m,opus,100)==PLAZA_AUDIO_OK);render(m,b,1024);assert(energy(b,2048)>10000);
#else
 assert(plazaAudioProbeMusic(opus,&dur)!=PLAZA_AUDIO_OK);
#endif
 PlzLocalCatalog*c=plz_local_catalog_open(root);assert(c);PlzCatalogStatus st={0};do{st=plz_local_catalog_step(c,16);}while(st.state==PLZ_CATALOG_SCANNING);
#ifdef PLZ_HAVE_OPUSFILE
 assert(st.count==3);
#else
 assert(st.count==2);
#endif
 PlzLocalPlayer*pl=plz_local_create(m,root);assert(pl);assert(plz_local_add(pl,"Music/Tone.ogg")==PLZ_LOCAL_OK&&plz_local_add(pl,"Music/Mono.OGG")==PLZ_LOCAL_OK);
 assert(plz_local_add(pl,"Music/CRC.ogg")==PLZ_LOCAL_UNSUPPORTED);assert(plz_local_play(pl,0)==PLZ_LOCAL_OK);assert(plz_local_next(pl)==PLZ_LOCAL_OK);assert(plz_local_render(pl,b,1024)==PLZ_LOCAL_OK&&energy(b,2048)>10000);plz_local_destroy(pl);plz_local_catalog_close(c);
 PlzMusicResult menu=plz_music_load(m,root,NULL,NULL,true);assert(menu.state==PLZ_MUSIC_LOADED&&strstr(menu.path,"music.ogg"));plazaAudioDestroy(m);
 puts("PASS Vorbis real streaming PCM, Opus header routing, exact seek/loop, 44.1k mono conversion, CRC/chain/truncation/geometry guards, player/catalog/theme selection");
}
