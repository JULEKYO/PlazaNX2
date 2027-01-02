/* Original Plaza-NX2 portable PCM WAV streaming mixer. No audio assets included. */
#include "mixer.h"
#ifdef PLZ_HAVE_COMPRESSED
#include "compressed_source.h"
#include "vorbis_source.h"
#endif
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#ifdef PLZ_HAVE_OPUSFILE
#include <opus/opusfile.h>
#endif

#define BLOCK_FRAMES 1024u
#define SFX_CACHE_SLOTS 8u
#define SFX_CACHE_FRAMES 24000u
#define SFX_CACHE_PATH 192u
#define OPUS_MEMORY_LIMIT (8u*1024u*1024u)
typedef struct {char path[SFX_CACHE_PATH];int16_t *pcm;size_t frames;} CachedSfx;
#define RIFF_CHUNK_LIMIT 512u
#define Q16 65536u

typedef struct {
    FILE *file;
#ifdef PLZ_HAVE_COMPRESSED
    PlzCompressed *compressed;
    int16_t compressed_pcm[BLOCK_FRAMES * 2u];
#endif
    const CachedSfx *cached;size_t cache_cursor;
#ifdef PLZ_HAVE_OPUSFILE
    OggOpusFile *opus;
    unsigned char *opus_bytes;
    opus_int16 opus_pcm[BLOCK_FRAMES * 2u];
#endif
    long data_offset;
    uint64_t total_frames;
    uint64_t position,output_duration;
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
    CachedSfx cache[SFX_CACHE_SLOTS];unsigned cache_next;
    unsigned music_gain, sfx_gain;
    bool music_paused;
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
#ifdef PLZ_HAVE_COMPRESSED
    if(v->compressed)return true;
#endif
#ifdef PLZ_HAVE_OPUSFILE
    if(v->opus) return true;
#endif
    return v->file!=NULL || v->cached!=NULL;
}
bool plazaAudioOpusAvailable(void) {
#ifdef PLZ_HAVE_OPUSFILE
    return true;
#else
    return false;
#endif
}
static void closeVoice(Voice *v) {
#ifdef PLZ_HAVE_COMPRESSED
    plz_compressed_close(v->compressed);
#endif
#ifdef PLZ_HAVE_OPUSFILE
    if(v->opus) op_free(v->opus);
    free(v->opus_bytes);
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
    if(v->cached){
        if(v->cache_cursor>=v->cached->frames)return 0;
        out[0]=v->cached->pcm[v->cache_cursor*2u];out[1]=v->cached->pcm[v->cache_cursor*2u+1u];++v->cache_cursor;return 1;
    }
#ifdef PLZ_HAVE_COMPRESSED
    if(v->compressed) {
        if(v->cursor==v->loaded) {
            if(!v->unread_frames) {
                if(!v->loop)return 0;
                if(!plz_compressed_seek(v->compressed,0))return -1;
                v->unread_frames=v->total_frames;
            }
            size_t n=v->unread_frames>BLOCK_FRAMES?BLOCK_FRAMES:(size_t)v->unread_frames;
            if(plz_compressed_read(v->compressed,v->compressed_pcm,n)!=n)return -1;
            v->unread_frames-=n;v->loaded=(unsigned)n;v->cursor=0;
        }
        out[0]=v->compressed_pcm[v->cursor*v->channels];
        out[1]=v->channels==1?out[0]:v->compressed_pcm[v->cursor*v->channels+1];
        ++v->cursor;return 1;
    }
#endif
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
static PlazaAudioResult openOpus(Voice *v,const char *path,bool loop,size_t size) {
    /* Keep small compressed user files in RAM, not decoded PCM: streaming
       decoding and loop seeking avoid ongoing contention with SD scanning.
       Eight MiB per voice is a hard cap; larger files still use file I/O. */
    if(size<=(loop?OPUS_MEMORY_LIMIT:256u*1024u)){
        v->opus_bytes=malloc(size);
        if(v->opus_bytes&&(fseek(v->file,0,SEEK_SET)||fread(v->opus_bytes,1,size,v->file)!=size)){
            free(v->opus_bytes);v->opus_bytes=NULL;
        }
    }
    fclose(v->file);v->file=NULL;
    int err=0;
    v->opus=v->opus_bytes?op_open_memory(v->opus_bytes,size,&err):op_open_file(path,&err);
    if(!v->opus) {
        closeVoice(v);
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
    opus_int64 total=op_pcm_total(v->opus,0);
    if(total<=0) {
        closeVoice(v);return PLAZA_AUDIO_MALFORMED_WAV;
    }
    v->total_frames=(uint64_t)total;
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

#ifdef PLZ_HAVE_COMPRESSED
static PlazaAudioResult openCompressed(Voice*v,long bytes,PlzCompressedKind kind,bool loop){
    v->compressed=plz_compressed_open(v->file,bytes,kind,&v->rate,&v->channels,&v->total_frames);
    if(!v->compressed){closeVoice(v);return PLAZA_AUDIO_UNSUPPORTED_WAV;}
    v->file=NULL;v->unread_frames=v->total_frames;v->loop=loop;v->gain=Q16;
    if(sourceFrame(v,v->cur)!=1){closeVoice(v);return PLAZA_AUDIO_IO_ERROR;}
    int next=sourceFrame(v,v->next);
    if(next<0){closeVoice(v);return PLAZA_AUDIO_IO_ERROR;}
    v->next_valid=next==1;if(!v->next_valid)memcpy(v->next,v->cur,sizeof v->cur);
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
#ifdef PLZ_HAVE_COMPRESSED
    if(!memcmp(h,"fLaC",4))return openCompressed(v,actual,PLZ_COMPRESSED_FLAC,loop);
    if(!memcmp(h,"ID3",3)||(h[0]==0xff&&(h[1]&0xe0)==0xe0))return openCompressed(v,actual,PLZ_COMPRESSED_MP3,loop);
#endif
    if(!memcmp(h,"OggS",4)){
#ifdef PLZ_HAVE_COMPRESSED
        PlzOggKind kind=plz_ogg_identify(f,actual);
        if(kind==PLZ_OGG_VORBIS)return openCompressed(v,actual,PLZ_COMPRESSED_VORBIS,loop);
#ifdef PLZ_HAVE_OPUSFILE
        if(kind==PLZ_OGG_OPUS&&(uint64_t)actual<=256u*1024u*1024u)return openOpus(v,path,loop,(size_t)actual);
#endif
#else
#ifdef PLZ_HAVE_OPUSFILE
        if((uint64_t)actual<=256u*1024u*1024u)return openOpus(v,path,loop,(size_t)actual);
#endif
#endif
        err=PLAZA_AUDIO_UNSUPPORTED_WAV;goto fail;
    }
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

static uint64_t outputDuration(const Voice *v) {
    if(!v->rate || v->total_frames>UINT64_MAX/PLAZA_AUDIO_RATE-1u)return 0;
    return (v->total_frames*PLAZA_AUDIO_RATE+v->rate-1u)/v->rate;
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
    ++v->position;
    if(v->loop&&v->output_duration&&v->position>=v->output_duration)v->position=0;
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
    for(unsigned i=0;i<SFX_CACHE_SLOTS;i++)free(m->cache[i].pcm);
    free(m);
}
PlazaAudioResult plazaAudioPlayMusic(PlazaAudioMixer *m,const char *path,unsigned ms) {
    return plazaAudioPlayMusicMode(m,path,ms,true);
}
PlazaAudioResult plazaAudioPlayMusicMode(PlazaAudioMixer *m,const char *path,unsigned ms,bool loop) {
    if(!m || ms>PLAZA_AUDIO_MAX_FADE_MS) return PLAZA_AUDIO_INVALID_ARGUMENT;
    Voice new_voice;
    PlazaAudioResult r=openVoice(&new_voice,path,loop);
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
    new_voice.output_duration=outputDuration(&new_voice);
    m->music=new_voice;
    m->music_paused=false;
    if(frames) {m->music.gain=0;setFade(&m->music,Q16,frames);}
    return PLAZA_AUDIO_OK;
}
PlazaAudioResult plazaAudioStopMusic(PlazaAudioMixer *m,unsigned ms) {
    if(!m || ms>PLAZA_AUDIO_MAX_FADE_MS) return PLAZA_AUDIO_INVALID_ARGUMENT;
    if(m->music_paused)ms=0;
    m->music_paused=false;
    unsigned frames=fadeFrames(ms);
    Voice *v[2]={&m->music,&m->retiring};
    for(unsigned i=0;i<2;++i) if(voiceActive(v[i])) {
        if(!frames) closeVoice(v[i]); else setFade(v[i],0,frames);
    }
    return PLAZA_AUDIO_OK;
}
static void playCached(Voice *v,const CachedSfx *c) {
    memset(v,0,sizeof *v);v->cached=c;v->channels=2;v->rate=PLAZA_AUDIO_RATE;v->gain=Q16;
    (void)sourceFrame(v,v->cur);v->next_valid=sourceFrame(v,v->next)==1;
    if(!v->next_valid)memcpy(v->next,v->cur,sizeof v->cur);
}
static bool cacheInUse(PlazaAudioMixer *m,const CachedSfx *c){
    for(unsigned i=0;i<PLAZA_AUDIO_SFX_VOICES;i++)if(m->sfx[i].cached==c)return true;
    return false;
}
/* Decode short effects once, then replay entirely from bounded RAM. Long user
 * effects remain streamed; never evict a clip while an active voice uses it. */
static PlazaAudioResult openSfx(PlazaAudioMixer *m,Voice *v,const char *path){
    for(unsigned i=0;i<SFX_CACHE_SLOTS;i++)if(m->cache[i].pcm&&!strcmp(m->cache[i].path,path)){
        playCached(v,&m->cache[i]);return PLAZA_AUDIO_OK;
    }
    PlazaAudioResult r=openVoice(v,path,false);if(r!=PLAZA_AUDIO_OK)return r;
    if(strlen(path)>=SFX_CACHE_PATH||v->total_frames>(uint64_t)SFX_CACHE_FRAMES*v->rate/PLAZA_AUDIO_RATE)return r;
    CachedSfx *c=NULL;
    for(unsigned j=0;j<SFX_CACHE_SLOTS;j++){unsigned i=(m->cache_next+j)%SFX_CACHE_SLOTS;if(!cacheInUse(m,&m->cache[i])){c=&m->cache[i];m->cache_next=(i+1)%SFX_CACHE_SLOTS;break;}}
    if(!c)return r;
    size_t frames=(size_t)((v->total_frames*PLAZA_AUDIO_RATE+v->rate-1)/v->rate);
    if(!frames||frames>SFX_CACHE_FRAMES)return r;
    int16_t *pcm=malloc(frames*2u*sizeof *pcm);if(!pcm)return r;
    uint64_t errors=m->errors;size_t n=0;
    while(n<frames&&voiceActive(v)){int32_t mix[2]={0,0};renderVoice(m,v,100,mix);pcm[n*2u]=(int16_t)mix[0];pcm[n*2u+1u]=(int16_t)mix[1];++n;}
    closeVoice(v);
    if(m->errors!=errors||!n){free(pcm);return PLAZA_AUDIO_IO_ERROR;}
    free(c->pcm);c->pcm=pcm;c->frames=n;strcpy(c->path,path);playCached(v,c);return PLAZA_AUDIO_OK;
}
void plazaAudioClearSfxCache(PlazaAudioMixer *m){
    if(!m)return;
    plazaAudioStopSfx(m);
    for(unsigned i=0;i<SFX_CACHE_SLOTS;i++){free(m->cache[i].pcm);memset(&m->cache[i],0,sizeof m->cache[i]);}
    m->cache_next=0;
}
PlazaAudioResult plazaAudioPlaySfx(PlazaAudioMixer *m,const char *path) {
    if(!m || !path || !*path) return PLAZA_AUDIO_INVALID_ARGUMENT;
    for(unsigned i=0;i<PLAZA_AUDIO_SFX_VOICES;++i)
        if(!voiceActive(&m->sfx[i])) return openSfx(m,&m->sfx[i],path);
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
        if(!m->music_paused){
            renderVoice(m,&m->music,m->music_gain,mix);
            renderVoice(m,&m->retiring,m->music_gain,mix);
        }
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

static void copyTag(char dst[128],const char *src,size_t len){
    if(!src||!len)return;
    size_t i=0,n=0;
    while(i<len&&src[i]&&n<127){
        unsigned char c=(unsigned char)src[i];
        if(c<128){dst[n++]=(c<32||c==127)?' ':(char)c;++i;continue;}
        size_t bytes=c>=0xc2&&c<=0xdf?2u:c>=0xe0&&c<=0xef?3u:c>=0xf0&&c<=0xf4?4u:0u;
        bool valid=bytes&&bytes<=len-i;
        for(size_t j=1;valid&&j<bytes;j++){
            unsigned char b=(unsigned char)src[i+j];
            if((b&0xc0u)!=0x80u||(j==1&&((c==0xe0&&b<0xa0)||(c==0xed&&b>=0xa0)||(c==0xf0&&b<0x90)||(c==0xf4&&b>=0x90))))valid=false;
        }
        if(!valid){dst[n++]='?';++i;continue;}
        if(n+bytes>=128)break;
        memcpy(dst+n,src+i,bytes);n+=bytes;i+=bytes;
    }
    while(n&&dst[n-1]==' ')--n;
    dst[n]=0;
}
static void wavTags(Voice*v,PlazaAudioMusicInfo *info){
    unsigned char h[12];
    FILE*f=v->file;if(!f||!seekU64(f,0)||fread(h,1,12,f)!=12)return;
    uint64_t end=(uint64_t)le32(h+4)+8u,p=12;
    unsigned chunks=0;
    while(p+8<=end&&++chunks<=RIFF_CHUNK_LIMIT){
        if(!seekU64(f,p)||fread(h,1,8,f)!=8)break;
        uint64_t n=le32(h+4),start=p+8;
        if(n>end-start||n+(n&1u)>end-start)break;
        if(!memcmp(h,"LIST",4)&&n>=4&&fread(h,1,4,f)==4&&!memcmp(h,"INFO",4)){
            uint64_t q=start+4,limit=start+n;
            while(q+8<=limit&&++chunks<=RIFF_CHUNK_LIMIT){
                if(!seekU64(f,q)||fread(h,1,8,f)!=8)break;
                uint64_t m=le32(h+4),body=q+8;
                if(m>limit-body||m+(m&1u)>limit-body)break;
                char*dest=!memcmp(h,"INAM",4)?info->title:!memcmp(h,"IART",4)?info->artist:!memcmp(h,"IPRD",4)?info->album:NULL;
                if(dest&&!*dest&&m){
                    char text[128];size_t read=m>sizeof text?sizeof text:(size_t)m;
                    if(fread(text,1,read,f)==read)copyTag(dest,text,read);
                }
                q=body+m+(m&1u);
            }
        }
        p=start+n+(n&1u);
    }
}
PlazaAudioResult plazaAudioProbeInfo(const char*path,PlazaAudioMusicInfo *out){
    if(!out)return PLAZA_AUDIO_INVALID_ARGUMENT;
    Voice v;
    PlazaAudioResult r=openVoice(&v,path,false);
    if(r!=PLAZA_AUDIO_OK)return r;
    PlazaAudioMusicInfo info={.duration=outputDuration(&v)};
#ifdef PLZ_HAVE_OPUSFILE
    if(v.opus){
        const OpusTags*t=op_tags(v.opus,0);
        if(t){
            const char *names[]={"TITLE","ARTIST","ALBUM"};
            char *outputs[]={info.title,info.artist,info.album};
            for(unsigned i=0;i<3;i++){const char*tag=opus_tags_query(t,names[i],0);if(tag){size_t n=0;while(n<4096u&&tag[n])n++;if(n<4096u)copyTag(outputs[i],tag,n);}}
        }
    }else
#endif
#ifdef PLZ_HAVE_COMPRESSED
    if(v.compressed){
        PlzTrackTags tags={0};if(plz_compressed_tags(v.compressed,&tags)){
            memcpy(info.title,tags.title,sizeof info.title);
            memcpy(info.artist,tags.artist,sizeof info.artist);
            memcpy(info.album,tags.album,sizeof info.album);
        }
    }else
#endif
    wavTags(&v,&info);
    closeVoice(&v);*out=info;return PLAZA_AUDIO_OK;
}
PlazaAudioResult plazaAudioProbeMusic(const char *path,uint64_t *duration){
    if(!duration)return PLAZA_AUDIO_INVALID_ARGUMENT;
    Voice v;
    PlazaAudioResult r=openVoice(&v,path,false);
    if(r==PLAZA_AUDIO_OK){*duration=outputDuration(&v);closeVoice(&v);}
    return r;
}
PlazaAudioTransport plazaAudioTransport(const PlazaAudioMixer *m){
    if(!m||!voiceActive(&m->music))return (PlazaAudioTransport){0};
    return (PlazaAudioTransport){.position=m->music.position,.duration=outputDuration(&m->music),.active=true,.paused=m->music_paused};
}
PlazaAudioResult plazaAudioPauseMusic(PlazaAudioMixer *m,bool paused){
    if(!m||!voiceActive(&m->music))return PLAZA_AUDIO_INVALID_ARGUMENT;
    m->music_paused=paused;
    return PLAZA_AUDIO_OK;
}
PlazaAudioResult plazaAudioSeekMusic(PlazaAudioMixer *m,uint64_t output_frame){
    if(!m||!voiceActive(&m->music))return PLAZA_AUDIO_INVALID_ARGUMENT;
    Voice *v=&m->music;
    uint64_t duration=outputDuration(v);
    if(output_frame>=duration || output_frame>UINT64_MAX/v->rate)return PLAZA_AUDIO_INVALID_ARGUMENT;
    uint64_t phase=output_frame*v->rate;
    uint64_t source=phase/PLAZA_AUDIO_RATE;
    bool ok=false;
#ifdef PLZ_HAVE_OPUSFILE
    if(v->opus)ok=op_pcm_seek(v->opus,(opus_int64)source)==0;
    else
#endif
#ifdef PLZ_HAVE_COMPRESSED
    if(v->compressed)ok=plz_compressed_seek(v->compressed,source);
    else
#endif
    if(v->file && v->data_offset>=0 && source<=(UINT64_MAX-(uint64_t)v->data_offset)/(v->channels*2u))
        ok=seekU64(v->file,(uint64_t)v->data_offset+source*v->channels*2u);
    if(!ok){closeVoice(v);countAdd(&m->errors,1);return PLAZA_AUDIO_IO_ERROR;}
    v->unread_frames=v->total_frames-source;v->cursor=v->loaded=0;
    if(sourceFrame(v,v->cur)!=1){closeVoice(v);countAdd(&m->errors,1);return PLAZA_AUDIO_IO_ERROR;}
    int next=sourceFrame(v,v->next);
    if(next<0){closeVoice(v);countAdd(&m->errors,1);return PLAZA_AUDIO_IO_ERROR;}
    v->next_valid=next==1;
    if(!v->next_valid)memcpy(v->next,v->cur,sizeof v->cur);
    v->phase=(unsigned)(phase%PLAZA_AUDIO_RATE);v->position=output_frame;
    closeVoice(&m->retiring);
    return PLAZA_AUDIO_OK;
}
