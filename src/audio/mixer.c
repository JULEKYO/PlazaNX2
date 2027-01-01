/* Original Plaza-NX2 portable PCM WAV streaming mixer. No audio assets included. */
#include "mixer.h"
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#ifdef PLZ_HAVE_OPUSFILE
#include <opus/opusfile.h>
#endif

#define BLOCK_FRAMES 256u
#define RIFF_CHUNK_LIMIT 512u
#define Q16 65536u

typedef struct {
    FILE *file;
#ifdef PLZ_HAVE_OPUSFILE
    OggOpusFile *opus;
    opus_int16 opus_pcm[BLOCK_FRAMES * 2u];
#endif
    long data_offset;
    uint64_t total_frames;
    uint64_t unread_frames;
    unsigned rate, channels;
    unsigned char buffer[BLOCK_FRAMES * 4u];
    unsigned cursor, loaded;
    unsigned phase;
    int16_t cur[2], next[2];
    bool loop, next_valid;
    unsigned gain, fade_from, fade_to, fade_total, fade_done;
} Voice;

struct PlazaAudioMixer {
    Voice music, retiring, sfx[PLAZA_AUDIO_SFX_VOICES];
    unsigned music_gain, sfx_gain;
    uint64_t rendered, clipped, errors;
};

static uint16_t le16(const unsigned char *p) {
    return (uint16_t)p[0] | ((uint16_t)p[1]<<8);
}
static uint32_t le32(const unsigned char *p) {
    return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);
}
static int16_t sample16(const unsigned char *p) {
    uint16_t u=le16(p);
    int32_t x=u;
    if(u>=32768u) x-=65536;
    return (int16_t)x;
}
static bool voiceActive(const Voice *v) {
#ifdef PLZ_HAVE_OPUSFILE
    if(v->opus) return true;
#endif
    return v->file!=NULL;
}
bool plazaAudioOpusAvailable(void) {
#ifdef PLZ_HAVE_OPUSFILE
    return true;
#else
    return false;
#endif
}
static void closeVoice(Voice *v) {
#ifdef PLZ_HAVE_OPUSFILE
    if(v->opus) op_free(v->opus);
#endif
    if(v->file) fclose(v->file);
    memset(v,0,sizeof *v);
}
static bool seekU64(FILE *f,uint64_t p) {
    return p<=(uint64_t)LONG_MAX && fseek(f,(long)p,SEEK_SET)==0;
}
static void countAdd(uint64_t *value,uint64_t n) {
    *value=n>UINT64_MAX-*value?UINT64_MAX:*value+n;
}

/* Return 1 frame, 0 end of one-shot, -1 I/O failure. */
static int sourceFrame(Voice *v,int16_t out[2]) {
#ifdef PLZ_HAVE_OPUSFILE
    if(v->opus) {
        if(v->cursor==v->loaded) {
            int n=op_read_stereo(v->opus,v->opus_pcm,(int)(BLOCK_FRAMES*2u));
            if(n==0 && v->loop) {
                /* A single bounded retry after seek; never spin on an empty
                   or corrupt file. libopusfile handles pre-skip and end trim. */
                if(op_pcm_seek(v->opus,0)!=0) return -1;
                n=op_read_stereo(v->opus,v->opus_pcm,(int)(BLOCK_FRAMES*2u));
                if(n<=0) return -1;
            }
            if(n<=0) return n==0?0:-1;
            if((unsigned)n>BLOCK_FRAMES) return -1;
            v->loaded=(unsigned)n;
            v->cursor=0;
        }
        out[0]=v->opus_pcm[v->cursor*2u];
        out[1]=v->opus_pcm[v->cursor*2u+1u];
        ++v->cursor;
        return 1;
    }
#endif
    if(v->cursor==v->loaded) {
        if(!v->unread_frames) {
            if(!v->loop) return 0;
            if(fseek(v->file,v->data_offset,SEEK_SET)) return -1;
            v->unread_frames=v->total_frames;
        }
        unsigned n=v->unread_frames>BLOCK_FRAMES?BLOCK_FRAMES:(unsigned)v->unread_frames;
        unsigned bytes=n*v->channels*2u;
        if(fread(v->buffer,1,bytes,v->file)!=bytes) return -1;
        v->loaded=n;
        v->cursor=0;
        v->unread_frames-=n;
    }
    const unsigned char *p=v->buffer+v->cursor*v->channels*2u;
    out[0]=sample16(p);
    out[1]=v->channels==1?out[0]:sample16(p+2);
    ++v->cursor;
    return 1;
}

#ifdef PLZ_HAVE_OPUSFILE
static PlazaAudioResult openOpus(Voice *v,const char *path,bool loop) {
    closeVoice(v);
    int err=0;
    v->opus=op_open_file(path,&err);
    if(!v->opus) {
        if(err==OP_EREAD) return PLAZA_AUDIO_IO_ERROR;
        if(err==OP_ENOTFORMAT || err==OP_EVERSION || err==OP_EIMPL) return PLAZA_AUDIO_UNSUPPORTED_WAV;
        return PLAZA_AUDIO_MALFORMED_WAV;
    }
    if(!op_seekable(v->opus) || op_link_count(v->opus)!=1) {
        closeVoice(v);return PLAZA_AUDIO_UNSUPPORTED_WAV;
    }
    int channels=op_channel_count(v->opus,0);
    if(channels<1 || channels>2) {
        closeVoice(v);return PLAZA_AUDIO_UNSUPPORTED_WAV;
    }
    if(op_pcm_total(v->opus,0)<=0) {
        closeVoice(v);return PLAZA_AUDIO_MALFORMED_WAV;
    }
    op_set_dither_enabled(v->opus,0); /* deterministic int16 loop/seek */
    v->channels=2;v->rate=PLAZA_AUDIO_RATE;v->loop=loop;v->gain=Q16;
    if(sourceFrame(v,v->cur)!=1) {closeVoice(v);return PLAZA_AUDIO_IO_ERROR;}
    int next=sourceFrame(v,v->next);
    if(next<0) {closeVoice(v);return PLAZA_AUDIO_IO_ERROR;}
    v->next_valid=next==1;
    if(!v->next_valid) memcpy(v->next,v->cur,sizeof v->cur);
    return PLAZA_AUDIO_OK;
}
#endif

/* Parse RIFF chunks in bounded space and cap count. Never extract or rewrite. */
static PlazaAudioResult openVoice(Voice *v,const char *path,bool loop) {
    memset(v,0,sizeof *v);
    if(!path||!*path) return PLAZA_AUDIO_INVALID_ARGUMENT;
    /* SD contains regular files; on hosts reject a directory/FIFO/device
       before attempting blocking stdio on a stable, user-selected path. */
    struct stat st;
    if(stat(path,&st)!=0) return PLAZA_AUDIO_IO_ERROR;
    if(!S_ISREG(st.st_mode)) return PLAZA_AUDIO_UNSUPPORTED_WAV;
    FILE *f=fopen(path,"rb");
    if(!f) return PLAZA_AUDIO_IO_ERROR;
    v->file=f;
    PlazaAudioResult err=PLAZA_AUDIO_MALFORMED_WAV;
    unsigned char h[16];
    if(fseek(f,0,SEEK_END)) {err=PLAZA_AUDIO_IO_ERROR;goto fail;}
    long actual=ftell(f);
    if(actual<0 || fseek(f,0,SEEK_SET)) {err=PLAZA_AUDIO_IO_ERROR;goto fail;}
    if(actual<12 || fread(h,1,12,f)!=12) goto fail;
    #ifdef PLZ_HAVE_OPUSFILE
    /* The library indexes seekable streams. Keep malformed/untrusted file
       scanning bounded by a conservative maximum input file size. */
    if(!memcmp(h,"OggS",4) && (uint64_t)actual<=256u*1024u*1024u)
        return openOpus(v,path,loop);
#endif
    if(memcmp(h,"RIFF",4)||memcmp(h+8,"WAVE",4)) {err=PLAZA_AUDIO_UNSUPPORTED_WAV;goto fail;}
    uint64_t end=(uint64_t)le32(h+4)+8u;
    if(end<12 || end>(uint64_t)actual) goto fail;
    bool fmt=false, data=false;
    uint64_t data_pos=0, data_bytes=0, pos=12;
    unsigned chunks=0;
    while(pos<end) {
        if(++chunks>RIFF_CHUNK_LIMIT) {err=PLAZA_AUDIO_UNSUPPORTED_WAV;goto fail;}
        if(end-pos<8) goto fail;
        if(!seekU64(f,pos) || fread(h,1,8,f)!=8) {err=PLAZA_AUDIO_IO_ERROR;goto fail;}
        uint64_t bytes=le32(h+4),start=pos+8u;
        if(bytes>end-start || (bytes&1u)>end-start-bytes) goto fail;
        if(!memcmp(h,"fmt ",4)) {
            if(fmt || bytes<16) goto fail;
            if(fread(h,1,16,f)!=16) {err=PLAZA_AUDIO_IO_ERROR;goto fail;}
            unsigned format=le16(h), chans=le16(h+2), rate=le32(h+4);
            unsigned byte_rate=le32(h+8),align=le16(h+12),bits=le16(h+14);
            if(format!=1 || (chans!=1&&chans!=2) || bits!=16 ||
               (rate!=44100u&&rate!=PLAZA_AUDIO_RATE)) {err=PLAZA_AUDIO_UNSUPPORTED_WAV;goto fail;}
            if(align!=chans*2u || byte_rate!=rate*align) goto fail;
            v->channels=chans;v->rate=rate;fmt=true;
        } else if(!memcmp(h,"data",4)) {
            if(data || !bytes) goto fail;
            data_pos=start;data_bytes=bytes;data=true;
        }
        pos=start+bytes+(bytes&1u);
    }
    if(!fmt||!data || data_bytes%(v->channels*2u)) goto fail;
    if(!seekU64(f,data_pos)) {err=PLAZA_AUDIO_IO_ERROR;goto fail;}
    v->data_offset=(long)data_pos;
    v->total_frames=data_bytes/(v->channels*2u);
    v->unread_frames=v->total_frames;
    v->loop=loop;v->gain=Q16;
    if(sourceFrame(v,v->cur)!=1) {err=PLAZA_AUDIO_IO_ERROR;goto fail;}
    int next=sourceFrame(v,v->next);
    if(next<0) {err=PLAZA_AUDIO_IO_ERROR;goto fail;}
    v->next_valid=next==1;
    if(!v->next_valid) memcpy(v->next,v->cur,sizeof v->cur);
    return PLAZA_AUDIO_OK;
fail:
    closeVoice(v);
    return err;
}

static unsigned fadeFrames(unsigned ms) {
    return ms*(PLAZA_AUDIO_RATE/1000u);
}
static void setFade(Voice *v,unsigned target,unsigned frames) {
    v->fade_from=v->gain;
    v->fade_to=target;
    v->fade_total=frames;
    v->fade_done=0;
    if(!frames) v->gain=target;
}
static void advanceFade(Voice *v) {
    if(v->fade_done<v->fade_total) {
        ++v->fade_done;
        int64_t delta=(int64_t)v->fade_to-(int64_t)v->fade_from;
        v->gain=(unsigned)((int64_t)v->fade_from+delta*v->fade_done/v->fade_total);
    }
}
/* 44.1→48k linear interpolation; phase is rational, no cumulative float
 * drift. A loop's next sample may be the first frame across the boundary.
 * One-shot playback ends exactly when its source phase reaches the end. */
static void renderVoice(PlazaAudioMixer *m,Voice *v,unsigned volume,int32_t mix[2]) {
    if(!voiceActive(v)) return;
    if(!v->gain && v->fade_to==0 && v->fade_done==v->fade_total) {closeVoice(v);return;}
    for(unsigned c=0;c<2;++c) {
        int32_t delta=(int32_t)v->next[c]-(int32_t)v->cur[c];
        int32_t x=v->cur[c]+(int32_t)((int64_t)delta*v->phase/PLAZA_AUDIO_RATE);
        mix[c]+=(int32_t)((int64_t)x*v->gain*volume/(Q16*100u));
    }
    v->phase+=v->rate;
    if(v->phase>=PLAZA_AUDIO_RATE) {
        v->phase-=PLAZA_AUDIO_RATE;
        if(!v->next_valid) {closeVoice(v);return;}
        memcpy(v->cur,v->next,sizeof v->cur);
        int next=sourceFrame(v,v->next);
        if(next<0) {countAdd(&m->errors,1);closeVoice(v);return;}
        v->next_valid=next==1;
        if(!v->next_valid) memcpy(v->next,v->cur,sizeof v->cur);
    }
    advanceFade(v);
    if(!v->gain && v->fade_to==0 && v->fade_done==v->fade_total)
        closeVoice(v);
}

PlazaAudioMixer *plazaAudioCreate(void) {
    PlazaAudioMixer *m=calloc(1,sizeof *m);
    if(m) {m->music_gain=100;m->sfx_gain=100;}
    return m;
}
void plazaAudioDestroy(PlazaAudioMixer *m) {
    if(!m) return;
    closeVoice(&m->music);closeVoice(&m->retiring);
    for(unsigned i=0;i<PLAZA_AUDIO_SFX_VOICES;++i) closeVoice(&m->sfx[i]);
    free(m);
}
PlazaAudioResult plazaAudioPlayMusic(PlazaAudioMixer *m,const char *path,unsigned ms) {
    if(!m || ms>PLAZA_AUDIO_MAX_FADE_MS) return PLAZA_AUDIO_INVALID_ARGUMENT;
    Voice new_voice;
    PlazaAudioResult r=openVoice(&new_voice,path,true);
    if(r!=PLAZA_AUDIO_OK) return r;
    unsigned frames=fadeFrames(ms);
    if(voiceActive(&m->music)) {
        /* Only one retiring track to bound memory and file descriptors.
           Preserve an in-progress retiring track if no current track exists. */
        closeVoice(&m->retiring);
        if(frames) {
            m->retiring=m->music;
            memset(&m->music,0,sizeof m->music);
            setFade(&m->retiring,0,frames);
        } else closeVoice(&m->music);
    }
    if(!frames) closeVoice(&m->retiring);
    m->music=new_voice;
    if(frames) {m->music.gain=0;setFade(&m->music,Q16,frames);}
    return PLAZA_AUDIO_OK;
}
PlazaAudioResult plazaAudioStopMusic(PlazaAudioMixer *m,unsigned ms) {
    if(!m || ms>PLAZA_AUDIO_MAX_FADE_MS) return PLAZA_AUDIO_INVALID_ARGUMENT;
    unsigned frames=fadeFrames(ms);
    Voice *v[2]={&m->music,&m->retiring};
    for(unsigned i=0;i<2;++i) if(voiceActive(v[i])) {
        if(!frames) closeVoice(v[i]); else setFade(v[i],0,frames);
    }
    return PLAZA_AUDIO_OK;
}
PlazaAudioResult plazaAudioPlaySfx(PlazaAudioMixer *m,const char *path) {
    if(!m || !path || !*path) return PLAZA_AUDIO_INVALID_ARGUMENT;
    for(unsigned i=0;i<PLAZA_AUDIO_SFX_VOICES;++i)
        if(!voiceActive(&m->sfx[i])) return openVoice(&m->sfx[i],path,false);
    return PLAZA_AUDIO_BUSY;
}
void plazaAudioStopSfx(PlazaAudioMixer *m) {
    if(m) for(unsigned i=0;i<PLAZA_AUDIO_SFX_VOICES;++i) closeVoice(&m->sfx[i]);
}
PlazaAudioResult plazaAudioSetGains(PlazaAudioMixer *m,unsigned music,unsigned sfx) {
    if(!m || music>100 || sfx>100) return PLAZA_AUDIO_INVALID_ARGUMENT;
    m->music_gain=music; m->sfx_gain=sfx; return PLAZA_AUDIO_OK;
}
PlazaAudioResult plazaAudioRender(PlazaAudioMixer *m,int16_t *out,size_t frames) {
    if(!m || (frames&&!out) || frames>PLAZA_AUDIO_MAX_FRAMES) return PLAZA_AUDIO_INVALID_ARGUMENT;
    for(size_t i=0;i<frames;++i) {
        int32_t mix[2]={0,0};
        renderVoice(m,&m->music,m->music_gain,mix);
        renderVoice(m,&m->retiring,m->music_gain,mix);
        for(unsigned j=0;j<PLAZA_AUDIO_SFX_VOICES;++j)
            renderVoice(m,&m->sfx[j],m->sfx_gain,mix);
        for(unsigned c=0;c<2;++c) {
            if(mix[c]>INT16_MAX) {mix[c]=INT16_MAX;countAdd(&m->clipped,1);}
            if(mix[c]<INT16_MIN) {mix[c]=INT16_MIN;countAdd(&m->clipped,1);}
            out[i*2u+c]=(int16_t)mix[c];
        }
    }
    countAdd(&m->rendered,frames);
    return PLAZA_AUDIO_OK;
}
PlazaAudioStats plazaAudioStats(const PlazaAudioMixer *m) {
    PlazaAudioStats s={0};
    if(m) {
        s.rendered_frames=m->rendered;s.clipped_samples=m->clipped;s.stream_errors=m->errors;
        s.music_active=voiceActive(&m->music)||voiceActive(&m->retiring);
        s.music_gain_percent=m->music_gain;s.sfx_gain_percent=m->sfx_gain;
        for(unsigned i=0;i<PLAZA_AUDIO_SFX_VOICES;++i) if(voiceActive(&m->sfx[i])) ++s.sfx_active;
    }
    return s;
}
