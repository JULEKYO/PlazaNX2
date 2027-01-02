/* SPDX-License-Identifier: ISC */
#include "music_source.h"
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

static void first_error(PlzMusicResult*r,PlzMusicState state,const char*path){
 if(r->state!=PLZ_MUSIC_MISSING)return;
 r->state=state;(void)snprintf(r->path,sizeof r->path,"%s",path);
}
static bool try_file(PlazaAudioMixer*m,PlzMusicResult*r,const char*root,const char*theme,const char*name,bool opus){
 char path[sizeof r->path];
 int n=theme?snprintf(path,sizeof path,"%s/themes/%s/%s",root,theme,name):snprintf(path,sizeof path,"%s/%s",root,name);
 if(n<0||(size_t)n>=sizeof path){first_error(r,PLZ_MUSIC_IO_ERROR,"Path too long");return false;}
 struct stat st;
 if(stat(path,&st)!=0){
  if(errno!=ENOENT&&errno!=ENOTDIR)first_error(r,PLZ_MUSIC_IO_ERROR,path);
  return false;
 }
 if(!S_ISREG(st.st_mode)){first_error(r,PLZ_MUSIC_BAD_FILE,path);return false;}
 if(opus&&!plazaAudioOpusAvailable()){first_error(r,PLZ_MUSIC_NO_OPUS_DECODER,path);return false;}
 PlazaAudioResult a=plazaAudioPlayMusic(m,path,250);
 if(a!=PLAZA_AUDIO_OK){first_error(r,a==PLAZA_AUDIO_IO_ERROR?PLZ_MUSIC_IO_ERROR:PLZ_MUSIC_BAD_FILE,path);return false;}
 r->state=PLZ_MUSIC_LOADED;memcpy(r->path,path,(size_t)n+1);return true;
}
PlzMusicResult plz_music_load(PlazaAudioMixer*m,const char*root,const char*legacy,const char*theme,bool enabled){
 PlzMusicResult r={.state=PLZ_MUSIC_MISSING};
 if(!m||!root||!*root){r.state=PLZ_MUSIC_IO_ERROR;return r;}
 if(!enabled){r.state=PLZ_MUSIC_OFF;(void)plazaAudioStopMusic(m,180);return r;}
 static const char *names[]={"music.wav","menu.wav","music.opus","menu.opus","music.mp3","menu.mp3","music.flac","menu.flac","music.ogg","menu.ogg"};
 if(theme&&*theme)for(unsigned i=0;i<sizeof names/sizeof*names;i++)if(try_file(m,&r,root,theme,names[i],i==2||i==3))return r;
 for(unsigned i=0;i<sizeof names/sizeof*names;i++)if(try_file(m,&r,root,NULL,names[i],i==2||i==3))return r;
 if(legacy&&*legacy)for(unsigned i=0;i<sizeof names/sizeof*names;i++)if(try_file(m,&r,legacy,NULL,names[i],i==2||i==3))return r;
 /* Original asset is a last-resort source only when no user candidate exists.
    Invalid user files remain visible as errors; never mask them with fallback. */
 if(r.state==PLZ_MUSIC_MISSING&&try_file(m,&r,root,NULL,"builtin/quiet-orbit.opus",true))r.state=PLZ_MUSIC_ORIGINAL;
 return r;
}

PlzMusicResult plz_music_load_hbc(PlazaAudioMixer*m,const char*root,const char*legacy,bool enabled){
 PlzMusicResult r={.state=PLZ_MUSIC_MISSING};
 if(!m||!root||!*root){r.state=PLZ_MUSIC_IO_ERROR;return r;}
 if(!enabled){r.state=PLZ_MUSIC_OFF;(void)plazaAudioStopMusic(m,180);return r;}
 static const char *names[]={"homebrew-channel.wav","homebrew-channel.opus","homebrew-channel.mp3","homebrew-channel.flac","homebrew-channel.ogg"};
 for(unsigned i=0;i<sizeof names/sizeof*names;i++)if(try_file(m,&r,root,NULL,names[i],i==1))return r;
 if(legacy&&*legacy)for(unsigned i=0;i<sizeof names/sizeof*names;i++)if(try_file(m,&r,legacy,NULL,names[i],i==1))return r;
 /* Cloud Lantern is a separately composed local fallback, never the named
    third-party soundtrack. Invalid custom candidates remain visible as errors. */
 if(r.state==PLZ_MUSIC_MISSING&&try_file(m,&r,root,NULL,"builtin/cloud-lantern.mp3",false)){r.state=PLZ_MUSIC_ORIGINAL;return r;}
 (void)plazaAudioStopMusic(m,180);
 return r;
}
