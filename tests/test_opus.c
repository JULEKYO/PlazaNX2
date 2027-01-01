/* Host regression linked to genuine libopusfile; caller supplies a synthetic
 * locally encoded non-musical fixture. No copyrighted audio in source. */
#include "mixer.h"
#include <opus/opusfile.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
int main(int argc,char**argv){
 assert(argc==2&&plazaAudioOpusAvailable());int err=0;
 OggOpusFile*ref=op_open_file(argv[1],&err);assert(ref);op_set_dither_enabled(ref,0);
 ogg_int64_t count=op_pcm_total(ref,0);assert(count>256&&count<=PLAZA_AUDIO_MAX_FRAMES);
 unsigned frames=(unsigned)count;
 int16_t expected[PLAZA_AUDIO_MAX_FRAMES*2],out[PLAZA_AUDIO_MAX_FRAMES*2];
 unsigned done=0;long sum=0;
 while(done<frames){int n=op_read_stereo(ref,expected+2*done,(int)((frames-done)*2));assert(n>0);done+=(unsigned)n;}
 op_free(ref);
 for(unsigned i=0;i<frames*2;i++)sum+=abs((int)expected[i]);
 assert(sum>10000);
 PlazaAudioMixer*m=plazaAudioCreate();assert(m);
 assert(plazaAudioPlayMusic(m,argv[1],0)==PLAZA_AUDIO_OK);
 for(unsigned loop=0;loop<2;loop++){
  assert(plazaAudioRender(m,out,frames)==PLAZA_AUDIO_OK);
  for(unsigned i=0;i<frames*2;i++)if(abs((int)out[i]-(int)expected[i])>2){fprintf(stderr,"Loop %u sample %u: %d != %d\n",loop,i,out[i],expected[i]);assert(0);}
 }
 assert(plazaAudioStats(m).music_active&&plazaAudioStats(m).stream_errors==0);
 assert(plazaAudioStopMusic(m,0)==PLAZA_AUDIO_OK);
 assert(plazaAudioPlaySfx(m,argv[1])==PLAZA_AUDIO_OK);
 assert(plazaAudioRender(m,out,frames)==PLAZA_AUDIO_OK);
 for(unsigned i=0;i<frames*2;i++)assert(abs((int)out[i]-(int)expected[i])<=2);
 assert(plazaAudioRender(m,out,1)==PLAZA_AUDIO_OK&&out[0]==0&&out[1]==0&&!plazaAudioStats(m).sfx_active);
 plazaAudioDestroy(m);
 printf("PASS real libopusfile synthetic fixture: %u frames, reference PCM match, two exact-length loops, one-shot EOF\n",frames);
}
