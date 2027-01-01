#define _POSIX_C_SOURCE 200809L
#include "../src/audio/mixer.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>

static void u16(FILE*f,unsigned x) {
    fputc((int)(x&255u),f);fputc((int)((x>>8)&255u),f);
}
static void u32(FILE*f,uint32_t x) {
    for(unsigned i=0;i<4;++i) fputc((int)((x>>(8*i))&255u),f);
}
static void wav(const char *p,unsigned rate,unsigned channels,
                const int16_t *samples,size_t frames,bool odd_junk,unsigned format,unsigned bits) {
    unsigned bytes=(unsigned)(frames*channels*2u);
    FILE*f=fopen(p,"wb");assert(f);
    fwrite("RIFF",1,4,f);u32(f,36+bytes+(odd_junk?10u:0u));fwrite("WAVE",1,4,f);
    if(odd_junk) {fwrite("JUNK",1,4,f);u32(f,1);fputc(77,f);fputc(0,f);}
    fwrite("fmt ",1,4,f);u32(f,16);u16(f,format);u16(f,channels);
    u32(f,rate);u32(f,rate*channels*2);u16(f,channels*2);u16(f,bits);
    fwrite("data",1,4,f);u32(f,bytes);
    for(size_t i=0;i<frames*channels;++i)u16(f,(uint16_t)samples[i]);
    assert(!fclose(f));
}
static void expectSample(const int16_t *a,unsigned i,int l,int r) {
    if(a[2*i]!=l||a[2*i+1]!=r) fprintf(stderr,"frame %u got (%d,%d), expected (%d,%d)\n",i,a[2*i],a[2*i+1],l,r);
    assert(a[2*i]==l&&a[2*i+1]==r);
}
static void render(PlazaAudioMixer*m,int16_t*out,unsigned n) {
    assert(plazaAudioRender(m,out,n)==PLAZA_AUDIO_OK);
}
int main(void) {
    char dir[]="/tmp/plaza-audio-test-XXXXXX";
    assert(mkdtemp(dir));assert(!chdir(dir));
    int16_t stereo[]={100,-200, 300,-400, 500,-600};
    int16_t mono[]={1000,2000,-1000};
    int16_t a[]={16000},b[]={-16000},c[]={30000};
    int16_t large[513]; for(unsigned i=0;i<513;++i)large[i]=(int16_t)(i-256);
    int16_t rate[441]; for(unsigned i=0;i<441;++i)rate[i]=(int16_t)(i*50);
    wav("stereo.wav",48000,2,stereo,3,true,1,16);wav("mono.wav",48000,1,mono,3,false,1,16);
    wav("a.wav",48000,1,a,1,false,1,16);wav("b.wav",48000,1,b,1,false,1,16);
    wav("c.wav",48000,1,c,1,false,1,16);wav("large.wav",48000,1,large,513,false,1,16);
    wav("rate.wav",44100,1,rate,441,false,1,16);wav("bad-rate.wav",96000,1,a,1,false,1,16);
    wav("float.wav",48000,1,a,1,false,3,32);wav("cut.wav",48000,1,a,1,false,1,16);
    assert(!truncate("cut.wav",30));
    FILE*f=fopen("sample.opus","wb");assert(f);fwrite("OggS no audio",1,13,f);assert(!fclose(f));
    int16_t out[PLAZA_AUDIO_MAX_FRAMES*2]; PlazaAudioMixer*m=plazaAudioCreate();assert(m);
    render(m,out,8);for(unsigned i=0;i<8;++i)expectSample(out,i,0,0);
    assert(plazaAudioPlayMusic(m,"stereo.wav",0)==PLAZA_AUDIO_OK);
    render(m,out,7);for(unsigned i=0;i<7;++i)expectSample(out,i,stereo[(i%3)*2],stereo[(i%3)*2+1]);
    assert(plazaAudioStats(m).music_active);
    assert(plazaAudioPlayMusic(m,"large.wav",0)==PLAZA_AUDIO_OK);
    render(m,out,1030);for(unsigned i=0;i<1030;i++)expectSample(out,i,large[i%513],large[i%513]);
    puts("PASS stereo, odd chunk padding, silence, buffer boundaries, seamless loop");
    assert(plazaAudioStopMusic(m,0)==PLAZA_AUDIO_OK);
    assert(plazaAudioPlaySfx(m,"mono.wav")==PLAZA_AUDIO_OK);
    render(m,out,4);for(unsigned i=0;i<3;i++)expectSample(out,i,mono[i],mono[i]);expectSample(out,3,0,0);
    assert(plazaAudioStats(m).sfx_active==0);
    assert(plazaAudioPlayMusic(m,"a.wav",0)==PLAZA_AUDIO_OK);
    assert(plazaAudioSetGains(m,50,25)==PLAZA_AUDIO_OK);
    assert(plazaAudioPlaySfx(m,"mono.wav")==PLAZA_AUDIO_OK);
    render(m,out,4);for(unsigned i=0;i<3;i++)expectSample(out,i,8000+mono[i]/4,8000+mono[i]/4);expectSample(out,3,8000,8000);
    assert(plazaAudioSetGains(m,100,100)==PLAZA_AUDIO_OK);
    assert(plazaAudioPlayMusic(m,"c.wav",0)==PLAZA_AUDIO_OK);
    for(unsigned i=0;i<PLAZA_AUDIO_SFX_VOICES;i++)assert(plazaAudioPlaySfx(m,"c.wav")==PLAZA_AUDIO_OK);
    assert(plazaAudioPlaySfx(m,"c.wav")==PLAZA_AUDIO_BUSY);
    render(m,out,2);expectSample(out,0,32767,32767);expectSample(out,1,30000,30000);
    assert(plazaAudioStats(m).clipped_samples==2);
    puts("PASS mono SFX one-shot, independent gain, bounded overlap, saturating mixer");
    /* Cached click survives removal without touching SD, explicit reload clears it. */
    assert(!unlink("mono.wav"));
    assert(plazaAudioStopMusic(m,0)==PLAZA_AUDIO_OK);
    assert(plazaAudioPlaySfx(m,"mono.wav")==PLAZA_AUDIO_OK);
    render(m,out,4);for(unsigned i=0;i<3;i++)expectSample(out,i,mono[i],mono[i]);expectSample(out,3,0,0);
    plazaAudioClearSfxCache(m);assert(plazaAudioPlaySfx(m,"mono.wav")==PLAZA_AUDIO_IO_ERROR);
    wav("mono.wav",48000,1,mono,3,false,1,16);
    assert(plazaAudioPlayMusic(m,"c.wav",0)==PLAZA_AUDIO_OK);
    puts("PASS cached PCM reuse after source removal, explicit reload invalidates");
    assert(plazaAudioPlayMusic(m,"a.wav",1)==PLAZA_AUDIO_OK);
    render(m,out,49);
    expectSample(out,0,30000,30000);expectSample(out,48,16000,16000);
    assert(plazaAudioPlayMusic(m,"b.wav",1)==PLAZA_AUDIO_OK);
    render(m,out,49);
    expectSample(out,0,16000,16000);expectSample(out,24,0,0);expectSample(out,48,-16000,-16000);
    assert(plazaAudioStopMusic(m,1)==PLAZA_AUDIO_OK);
    render(m,out,49);
    expectSample(out,0,-16000,-16000);expectSample(out,24,-8000,-8000);expectSample(out,48,0,0);
    assert(!plazaAudioStats(m).music_active);
    puts("PASS crossfade and stop fade");
    assert(plazaAudioPlaySfx(m,"rate.wav")==PLAZA_AUDIO_OK);render(m,out,481);
    for(unsigned i=0;i<480;i++) {
        unsigned phase=i*44100u; unsigned p=phase/48000u; unsigned fpart=phase%48000u;
        int expected=rate[p]; if(p+1<441)expected+=(int)((int64_t)(rate[p+1]-rate[p])*fpart/48000u);
        expectSample(out,i,expected,expected);
    }
    expectSample(out,480,0,0);
    assert(!plazaAudioStats(m).sfx_active);
    assert(plazaAudioPlayMusic(m,"rate.wav",0)==PLAZA_AUDIO_OK);
    render(m,out,960);
    for(unsigned i=0;i<480;i++){assert(out[i*2]==out[(i+480)*2]);assert(out[i*2+1]==out[(i+480)*2+1]);}
    assert(out[479*2]<rate[440]); /* interpolation crosses loop seam */
    puts("PASS 44.1k→48k rational resampling, exact period and boundary");
    assert(plazaAudioPlayMusic(m,"stereo.wav",0)==PLAZA_AUDIO_OK);
    render(m,out,1);expectSample(out,0,100,-200);
    assert(plazaAudioPlayMusic(m,"cut.wav",100)==PLAZA_AUDIO_MALFORMED_WAV);
    assert(plazaAudioPlayMusic(m,"bad-rate.wav",0)==PLAZA_AUDIO_UNSUPPORTED_WAV);
    assert(plazaAudioPlayMusic(m,"float.wav",0)==PLAZA_AUDIO_UNSUPPORTED_WAV);
    assert(plazaAudioPlayMusic(m,"sample.opus",0)==PLAZA_AUDIO_UNSUPPORTED_WAV);
    assert(plazaAudioPlayMusic(m,"missing.wav",0)==PLAZA_AUDIO_IO_ERROR);
    assert(!mkfifo("fifo.wav",0600));
    assert(plazaAudioPlayMusic(m,"fifo.wav",0)==PLAZA_AUDIO_UNSUPPORTED_WAV);
    assert(plazaAudioPlayMusic(m,".",0)==PLAZA_AUDIO_UNSUPPORTED_WAV);
    assert(!unlink("fifo.wav"));
    assert(plazaAudioPlayMusic(m,"a.wav",10001)==PLAZA_AUDIO_INVALID_ARGUMENT);
    assert(plazaAudioSetGains(m,101,0)==PLAZA_AUDIO_INVALID_ARGUMENT);
    assert(plazaAudioRender(m,out,PLAZA_AUDIO_MAX_FRAMES+1)==PLAZA_AUDIO_INVALID_ARGUMENT);
    render(m,out,2);expectSample(out,0,300,-400);expectSample(out,1,500,-600);
    assert(plazaAudioStats(m).stream_errors==0);
    plazaAudioDestroy(m);
    puts("PASS malformed/unsupported/Opus/missing/invalid changes preserve existing stream");
    const char*names[]={"stereo.wav","mono.wav","a.wav","b.wav","c.wav","large.wav","rate.wav","bad-rate.wav","float.wav","cut.wav","sample.opus"};
    for(unsigned i=0;i<sizeof names/sizeof names[0];++i)assert(!unlink(names[i]));
    assert(!chdir("/tmp"));assert(!rmdir(dir));
    puts("RESULT 5 groups passed");
    return 0;
}
