#define _POSIX_C_SOURCE 200809L
#include "../src/audio/local_player.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int argc,char **argv){
 assert(argc==2);assert(plazaAudioOpusAvailable());PlazaAudioMixer*m=plazaAudioCreate();assert(m);
 PlzLocalPlayer*p=plz_local_create(m,argv[1]);assert(p);assert(plz_local_add(p,"silence.opus")==PLZ_LOCAL_OK);
 assert(plz_local_track(p,0)->duration==4800);assert(!strcmp(plz_local_track(p,0)->title,"Fixture"));assert(!strcmp(plz_local_track(p,0)->artist,"Test Generator"));assert(plz_local_play(p,0)==PLZ_LOCAL_OK);
 int16_t out[512*2];assert(plz_local_render(p,out,512)==PLZ_LOCAL_OK);
 assert(plazaAudioTransport(m).position==512);
 assert(plz_local_seek(p,4600)==PLZ_LOCAL_OK);assert(plz_local_render(p,out,512)==PLZ_LOCAL_END);
 assert(plz_local_current(p)==SIZE_MAX);for(size_t i=0;i<512*2;i++)assert(abs(out[i])<=1);
 plz_local_destroy(p);plazaAudioDestroy(m);puts("PASS real opusfile local probe/decode/seek/end");
}
