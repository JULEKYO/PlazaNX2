/* SPDX-License-Identifier: ISC
 * Optional SD-provided audio, runtime source switching and PCM click mixer. */
#include <switch.h>
#include <malloc.h>
#include <stdint.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include <strings.h>
#include <opus/opusfile.h>
#include "../common/plaza.h"
#include "../common/plaza_media.h"
#ifdef ENABLE_AUDIO
#define BUF_COUNT 4
#define BUF_BYTES 4096
static OggOpusFile *track;
static PlazaWavStream *wav_track;
static AudioOutBuffer buffers[BUF_COUNT];
static bool used[BUF_COUNT], active, attempted, have_focus;
static unsigned music_gen=~0u, sfx_gen=~0u;
static int16_t *click_pcm;
static size_t click_frames,click_pos;
static bool pending;
static void stop_output(void){
 if(active){audoutStopAudioOut();bool flushed=false;audoutFlushAudioOutBuffers(&flushed);audoutExit();}
 active=false;for(int i=0;i<BUF_COUNT;i++){free(buffers[i].buffer);buffers[i].buffer=NULL;used[i]=false;}
}
static void close_track(void){if(track){op_free(track);track=NULL;}plazaWavClose(wav_track);wav_track=NULL;}
void audio_exit(void){stop_output();close_track();free(click_pcm);click_pcm=NULL;click_frames=click_pos=0;pending=false;attempted=false;music_gen=sfx_gen=~0u;have_focus=false;}
static bool start_output(void){if(active)return true;if(attempted)return false;attempted=true;if(R_FAILED(audoutInitialize()))return false;
 if(audoutGetChannelCount()!=2||audoutGetSampleRate()!=48000||R_FAILED(audoutStartAudioOut())){audoutExit();return false;}active=true;
 for(int i=0;i<BUF_COUNT;i++){memset(&buffers[i],0,sizeof buffers[i]);buffers[i].buffer=memalign(4096,BUF_BYTES);buffers[i].buffer_size=BUF_BYTES;if(!buffers[i].buffer){stop_output();return false;}}return true;}
static void default_click(void){
    const size_t n=2400;click_pcm=malloc(n*2*sizeof *click_pcm);if(!click_pcm)return;
    for(size_t i=0;i<n;i++){double t=(double)i/48000.0;double e=exp(-80.0*t)*(1.0-exp(-900.0*t));int16_t v=(int16_t)(2800.0*e*(sin(2.0*3.141592653589793*880.0*t)+0.4*sin(2.0*3.141592653589793*1320.0*t)));click_pcm[2*i]=click_pcm[2*i+1]=v;}
    click_frames=n;
}
static void load_sources(void){char path[PLAZA_MEDIA_PATH_MAX];unsigned mg=plazaMediaGeneration(PLAZA_MEDIA_MUSIC),sg=plazaMediaGeneration(PLAZA_MEDIA_SFX);
 if(music_gen!=mg){music_gen=mg;stop_output();close_track();attempted=false;if(plazaMediaPath(PLAZA_MEDIA_MUSIC,path,sizeof path)){int error=0;const char *ext=strrchr(path,'.');if(ext&&!strcasecmp(ext,".wav"))wav_track=plazaWavOpen(path);else if(ext&&!strcasecmp(ext,".opus"))track=op_open_file(path,&error);
 if(!wav_track&&!track&&!strcmp(plazaMediaName(PLAZA_MEDIA_MUSIC),"Default")&&plazaMediaLegacyMusicPath(path,sizeof path))track=op_open_file(path,&error);}}
 if(sfx_gen!=sg){sfx_gen=sg;free(click_pcm);click_pcm=NULL;click_frames=click_pos=0;pending=false;if(plazaMediaPath(PLAZA_MEDIA_SFX,path,sizeof path))plazaMediaReadClick(path,&click_pcm,&click_frames);else if(!strcmp(plazaMediaName(PLAZA_MEDIA_SFX),"Default"))default_click();click_pos=click_frames;}}
void audio_initialize(void){load_sources();}
void audio_click(void){pending=true;}
static int16_t clamp16(int32_t n){return (int16_t)(n>32767?32767:n< -32768?-32768:n);}
void audio_update(void){
 if(appletGetFocusState()!=AppletFocusState_InFocus){if(have_focus){audio_exit();}return;}have_focus=true;load_sources();
 if(pending){pending=false;if(click_pcm){click_pos=0; if(!active)attempted=false;}}
 bool music=(track||wav_track)&&plazaPrefs.volume;bool click=click_pcm&&click_pos<click_frames;
 if(!music&&!click&&!active)return;
 if(music||click){if(!start_output())return;}
 AudioOutBuffer *released=NULL;u32 count=0;if(R_SUCCEEDED(audoutGetReleasedAudioOutBuffer(&released,&count))&&count){for(int i=0;i<BUF_COUNT;i++)if(used[i]){bool has=true;if(R_SUCCEEDED(audoutContainsAudioOutBuffer(&buffers[i],&has))&&!has)used[i]=false;}}
 unsigned queued=0;for(int i=0;i<BUF_COUNT;i++)queued+=used[i];if(!music&&!click&&!queued){stop_output();attempted=false;return;}
 for(int i=0;i<BUF_COUNT&&queued<2;i++)if(!used[i]){
  int16_t *pcm=buffers[i].buffer;int total=0;unsigned faults=0;
  if(music&&wav_track){total=(int)plazaWavReadLoop(wav_track,pcm,BUF_BYTES/4);if(total<BUF_BYTES/4){close_track();music=false;}}
  else if(music){while(total<BUF_BYTES/4){int n=op_read_stereo(track,pcm+2*total,(BUF_BYTES/2)-2*total);if(n>0){total+=n;faults=0;}else if(n==0){if(++faults>2||op_pcm_seek(track,0)!=0)break;}else if(n!=OP_HOLE||++faults>2)break;}if(!total){close_track();music=false;}}
  for(int j=0;j<2*total;j++)pcm[j]=(int16_t)((int32_t)pcm[j]*plazaPrefs.volume/100);
  if(click_pcm&&click_pos<click_frames){size_t n=click_frames-click_pos;if(n>BUF_BYTES/4)n=BUF_BYTES/4;if((size_t)total<n){memset(pcm+2*total,0,(n-total)*4);total=(int)n;}
   for(size_t j=0;j<n*2;j++)pcm[j]=clamp16((int32_t)pcm[j]+(int32_t)click_pcm[2*click_pos+j]*70/100);
   click_pos+=n;}
  if(!total)break;
  buffers[i].data_size=(size_t)total*4;buffers[i].data_offset=0;used[i]=R_SUCCEEDED(audoutAppendAudioOutBuffer(&buffers[i]));if(!used[i]){stop_output();return;}queued++;
 }
}
#endif
