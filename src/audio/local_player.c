#define _POSIX_C_SOURCE 200809L
/* SPDX-License-Identifier: ISC */
#include "local_player.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <ctype.h>
struct PlzLocalPlayer {
 PlazaAudioMixer *m; char root[PLZ_LOCAL_PATH_LIMIT]; 
 PlzLocalTrack tracks[PLZ_LOCAL_TRACK_LIMIT]; 
 size_t count,current,order_cursor,order[PLZ_LOCAL_TRACK_LIMIT];bool shuffle;
 uint32_t rng;PlzLocalRepeat repeat;PlzLocalResult status;
};
static bool valid_relative(const char *p){
 if(!p||!*p||strlen(p)>=PLZ_LOCAL_PATH_LIMIT||*p=='/')return false;
 const char *component=p;
 for(const unsigned char *c=(const unsigned char*)p;;++c){
  if(*c&&(*c<32||*c==127||*c=='\\'||*c==':'||*c=='?'||*c=='*'||*c=='|'||*c=='"'||*c=='<'||*c=='>'))return false;
  if(!*c||*c=='/'){
   size_t n=(const char*)c-component;
   if(!n||(n==1&&component[0]=='.')||(n==2&&component[0]=='.'&&component[1]=='.')||component[n-1]=='.'||component[n-1]==' ')return false;
   if(!*c)return true;
   component=(const char*)c+1;
  }
 }
}
static bool safe_root_path(const char*root,const char*relative,char full[PLZ_LOCAL_PATH_LIMIT]){
 if(!root||!*root||!valid_relative(relative))return false;
 int n=snprintf(full,PLZ_LOCAL_PATH_LIMIT,"%s/%s",root,relative);
 if(n<0||(size_t)n>=PLZ_LOCAL_PATH_LIMIT)return false;
 struct stat st;
 if(lstat(root,&st)||!S_ISDIR(st.st_mode))return false;
 for(char *s=full+strlen(root)+1;*s;s++)if(*s=='/'){
  *s=0;bool ok=!lstat(full,&st)&&S_ISDIR(st.st_mode);*s='/';if(!ok)return false;
 }
 return !lstat(full,&st)&&S_ISREG(st.st_mode);
}
static bool safe_path(const PlzLocalPlayer*p,const char*relative,char full[PLZ_LOCAL_PATH_LIMIT]){return p&&safe_root_path(p->root,relative,full); }
static uint32_t random32(PlzLocalPlayer *p){uint32_t x=p->rng?p->rng:UINT32_C(0x9e3779b9);x^=x<<13;x^=x>>17;x^=x<<5;return p->rng=x;}
static void reorder(PlzLocalPlayer *p){
 for(size_t i=0;i<p->count;i++)p->order[i]=i;
 if(p->shuffle)for(size_t i=p->count;i>1;--i){size_t j=random32(p)%i;size_t tmp=p->order[i-1];p->order[i-1]=p->order[j];p->order[j]=tmp;}
 p->order_cursor=0;for(size_t i=0;i<p->count;i++)if(p->order[i]==p->current){p->order_cursor=i;break;}
}
PlzLocalPlayer *plz_local_create(PlazaAudioMixer *m,const char *root){
 if(!m||!root||!*root||strlen(root)>=PLZ_LOCAL_PATH_LIMIT)return NULL;
 struct stat st;if(lstat(root,&st)||!S_ISDIR(st.st_mode))return NULL;
 PlzLocalPlayer *p=calloc(1,sizeof *p);if(!p)return NULL;
 p->m=m;strcpy(p->root,root);p->current=SIZE_MAX;p->status=PLZ_LOCAL_END;return p;
}
void plz_local_destroy(PlzLocalPlayer *p){if(p){if(p->current!=SIZE_MAX)(void)plazaAudioStopMusic(p->m,0);free(p);}}
static bool same_ext(const char *path,const char *ext){const char *dot=strrchr(path,'.');if(!dot)return false;while(*dot&&*ext){if(tolower((unsigned char)*dot++)!=tolower((unsigned char)*ext++))return false;}return !*dot&&!*ext;}
static bool supported_ext(const char *p){
 if(same_ext(p,".wav")||same_ext(p,".opus")||same_ext(p,".ogg"))return true;
#ifdef PLZ_HAVE_COMPRESSED
 return same_ext(p,".mp3")||same_ext(p,".flac");
#else
 return false;
#endif
}
PlzLocalResult plz_local_probe_identity(const char*root,const char*relative){
 if(!valid_relative(relative))return PLZ_LOCAL_INVALID;
 if(!supported_ext(relative))return PLZ_LOCAL_UNSUPPORTED;
 char full[PLZ_LOCAL_PATH_LIMIT];PlazaAudioMusicInfo info={0};
 if(!safe_root_path(root,relative,full))return PLZ_LOCAL_IO;
 PlazaAudioResult r=plazaAudioProbeInfo(full,&info);
 return r==PLAZA_AUDIO_OK&&info.duration?PLZ_LOCAL_OK:r==PLAZA_AUDIO_IO_ERROR?PLZ_LOCAL_IO:PLZ_LOCAL_UNSUPPORTED;
}
static PlzLocalResult add(PlzLocalPlayer *p,const char *relative){
 if(!p||!valid_relative(relative))return PLZ_LOCAL_INVALID;
 if(!supported_ext(relative))return PLZ_LOCAL_UNSUPPORTED;
 for(size_t i=0;i<p->count;i++)if(!strcmp(p->tracks[i].relative,relative))return PLZ_LOCAL_OK;
 if(p->count>=PLZ_LOCAL_TRACK_LIMIT)return PLZ_LOCAL_FULL;
 char full[PLZ_LOCAL_PATH_LIMIT];PlazaAudioMusicInfo info={0};
 if(!safe_path(p,relative,full))return PLZ_LOCAL_IO;
 PlazaAudioResult r=plazaAudioProbeInfo(full,&info);
 if(r!=PLAZA_AUDIO_OK||!info.duration)return r==PLAZA_AUDIO_IO_ERROR?PLZ_LOCAL_IO:PLZ_LOCAL_UNSUPPORTED;
 PlzLocalTrack *t=&p->tracks[p->count++];strcpy(t->relative,relative);t->duration=info.duration;
 strcpy(t->artist,info.artist);strcpy(t->album,info.album);
 if(*info.title){strcpy(t->title,info.title);return PLZ_LOCAL_OK;}
 const char *name=strrchr(relative,'/');name=name?name+1:relative;size_t len=(size_t)(strrchr(name,'.')-name);
 if(len>=sizeof t->title)len=sizeof t->title-1;
 /* Avoid splitting a multibyte UTF-8 sequence at the display cap. */
 while(len && ((unsigned char)name[len]&0xc0u)==0x80u)--len;
 memcpy(t->title,name,len);t->title[len]=0;
 return PLZ_LOCAL_OK;
}
PlzLocalResult plz_local_add(PlzLocalPlayer*p,const char *relative){PlzLocalResult r=add(p,relative);if(r==PLZ_LOCAL_OK)reorder(p);return r;}
PlzLocalResult plz_local_adopt(PlzLocalPlayer*p,const PlzLocalTrack*t,size_t n){
 if(!p||p->current!=SIZE_MAX||(!t&&n)||n>PLZ_LOCAL_TRACK_LIMIT)return PLZ_LOCAL_INVALID;
 for(size_t i=0;i<n;i++){
  if(!memchr(t[i].relative,0,sizeof t[i].relative)||!valid_relative(t[i].relative)||!t[i].duration||
     !memchr(t[i].title,0,sizeof t[i].title)||!memchr(t[i].artist,0,sizeof t[i].artist)||!memchr(t[i].album,0,sizeof t[i].album))return PLZ_LOCAL_INVALID;
  if(!supported_ext(t[i].relative))return PLZ_LOCAL_UNSUPPORTED;
  for(size_t j=0;j<i;j++)if(!strcmp(t[j].relative,t[i].relative))return PLZ_LOCAL_INVALID;
 }
 if(n)memcpy(p->tracks,t,n*sizeof *t);
 p->count=n;reorder(p);return PLZ_LOCAL_OK;
}
size_t plz_local_count(const PlzLocalPlayer *p){return p?p->count:0;}
const PlzLocalTrack *plz_local_track(const PlzLocalPlayer *p,size_t n){return p&&n<p->count?&p->tracks[n]:NULL;}
size_t plz_local_current(const PlzLocalPlayer *p){return p?p->current:SIZE_MAX;}
PlzLocalResult plz_local_status(const PlzLocalPlayer *p){return p?p->status:PLZ_LOCAL_INVALID;}
PlzLocalResult plz_local_play(PlzLocalPlayer *p,size_t i){
 if(!p||i>=p->count)return PLZ_LOCAL_INVALID;
 char full[PLZ_LOCAL_PATH_LIMIT];if(!safe_path(p,p->tracks[i].relative,full))return PLZ_LOCAL_IO;
 if(plazaAudioPlayMusicMode(p->m,full,0,false)!=PLAZA_AUDIO_OK)return PLZ_LOCAL_UNSUPPORTED;
 PlazaAudioTransport t=plazaAudioTransport(p->m);p->tracks[i].duration=t.duration;
 p->current=i;for(size_t j=0;j<p->count;j++)if(p->order[j]==i)p->order_cursor=j;
 return p->status=PLZ_LOCAL_OK;
}
PlzLocalResult plz_local_stop(PlzLocalPlayer *p){
 if(!p)return PLZ_LOCAL_INVALID;
 if(p->current!=SIZE_MAX)(void)plazaAudioStopMusic(p->m,0);
 p->current=SIZE_MAX;return p->status=PLZ_LOCAL_END;
}
static PlzLocalResult next(PlzLocalPlayer *p,bool automatic){
 if(!p||!p->count)return PLZ_LOCAL_INVALID;
 if(p->current==SIZE_MAX)return plz_local_play(p,p->order[0]);
 if(automatic&&p->repeat==PLZ_LOCAL_REPEAT_ONE)return plz_local_play(p,p->current);
 if(p->order_cursor+1<p->count)return plz_local_play(p,p->order[p->order_cursor+1]);
 if(p->repeat==PLZ_LOCAL_REPEAT_ALL)return plz_local_play(p,p->order[0]);
 return plz_local_stop(p);
}
PlzLocalResult plz_local_next(PlzLocalPlayer *p){return next(p,false);}
PlzLocalResult plz_local_previous(PlzLocalPlayer *p){
 if(!p||!p->count)return PLZ_LOCAL_INVALID;
 if(p->current==SIZE_MAX||p->order_cursor==0)return plz_local_play(p,p->order[0]);
 return plz_local_play(p,p->order[p->order_cursor-1]);
}
void plz_local_repeat(PlzLocalPlayer *p,PlzLocalRepeat r){if(p&&(unsigned)r<=PLZ_LOCAL_REPEAT_ONE)p->repeat=r;}
void plz_local_shuffle(PlzLocalPlayer *p,bool enabled,uint32_t seed){if(p){p->shuffle=enabled;p->rng=seed;reorder(p);}}
PlzLocalResult plz_local_pause(PlzLocalPlayer *p,bool pause){return p&&p->current!=SIZE_MAX&&plazaAudioPauseMusic(p->m,pause)==PLAZA_AUDIO_OK?PLZ_LOCAL_OK:PLZ_LOCAL_INVALID;}
PlzLocalResult plz_local_seek(PlzLocalPlayer *p,uint64_t f){
 if(!p||p->current==SIZE_MAX)return PLZ_LOCAL_INVALID;
 PlazaAudioResult r=plazaAudioSeekMusic(p->m,f);
 if(r==PLAZA_AUDIO_OK)return PLZ_LOCAL_OK;
 if(r==PLAZA_AUDIO_IO_ERROR){(void)plz_local_stop(p);return p->status=PLZ_LOCAL_IO;}
 return PLZ_LOCAL_INVALID;
}
PlzLocalResult plz_local_render(PlzLocalPlayer *p,int16_t *out,size_t frames){
 if(!p||(frames&&!out)||frames>PLAZA_AUDIO_MAX_FRAMES)return PLZ_LOCAL_INVALID;
 /* Split only at exact source end, and bound filesystem transitions. A track
    shorter than 256 frames is valid but cannot cause unbounded SD opens. */
 unsigned transitions=0;
 while(frames){
  PlazaAudioTransport t=plazaAudioTransport(p->m);
  if(p->current!=SIZE_MAX&&!t.active){
   if(transitions++>=16){(void)plz_local_stop(p);p->status=PLZ_LOCAL_IO;}
   else{PlzLocalResult r=next(p,true);if(r!=PLZ_LOCAL_OK&&r!=PLZ_LOCAL_END){(void)plz_local_stop(p);p->status=r;}}
   t=plazaAudioTransport(p->m);
  }
  size_t chunk=frames;
  if(p->current!=SIZE_MAX&&t.active&&!t.paused&&t.duration>t.position&&t.duration-t.position<chunk)chunk=(size_t)(t.duration-t.position);
  uint64_t errors=plazaAudioStats(p->m).stream_errors;
  if(plazaAudioRender(p->m,out,chunk)!=PLAZA_AUDIO_OK)return PLZ_LOCAL_INVALID;
  if(plazaAudioStats(p->m).stream_errors!=errors&&p->current!=SIZE_MAX&&!plazaAudioTransport(p->m).active){(void)plz_local_stop(p);p->status=PLZ_LOCAL_IO;}
  frames-=chunk;out+=2*chunk;
 }
 return p->status;
}
static bool m3u_same(const struct stat*a,const struct stat*b){return S_ISREG(b->st_mode)&&a->st_dev==b->st_dev&&a->st_ino==b->st_ino&&a->st_size==b->st_size&&a->st_mtime==b->st_mtime&&a->st_ctime==b->st_ctime;}
PlzLocalResult plz_local_m3u_read(const char*root,const char*relative,PlzM3uVisit visit,void*ctx){
 if(!visit||!valid_relative(relative)||(!same_ext(relative,".m3u")&&!same_ext(relative,".m3u8")))return PLZ_LOCAL_INVALID;
 char full[PLZ_LOCAL_PATH_LIMIT];struct stat before,opened,after;
 if(!safe_root_path(root,relative,full)||lstat(full,&before)||before.st_size<0)return PLZ_LOCAL_IO;
 if((uint64_t)before.st_size>256u*1024u)return PLZ_LOCAL_FULL;
 int flags=O_RDONLY;
#ifndef __SWITCH__
 flags|=O_NOFOLLOW;
#endif
 int fd=open(full,flags);if(fd<0)return PLZ_LOCAL_IO;
 if(fstat(fd,&opened)||!m3u_same(&before,&opened)){close(fd);return PLZ_LOCAL_IO;}
 FILE*f=fdopen(fd,"rb");if(!f){close(fd);return PLZ_LOCAL_IO;}
 size_t bytes=0,n=0;bool first=true;PlzLocalResult r=PLZ_LOCAL_OK;char line[PLZ_LOCAL_PATH_LIMIT];
 for(;;){
  int c=fgetc(f);if(c!=EOF&&++bytes>256u*1024u){r=PLZ_LOCAL_FULL;break;}
  if(c==EOF||c=='\n'){
   if(n&&line[n-1]=='\r')--n;
   line[n]=0;const char*entry=line;
   if(first&&n>=3&&(unsigned char)line[0]==0xef&&(unsigned char)line[1]==0xbb&&(unsigned char)line[2]==0xbf)entry+=3;
   first=false;
   if(*entry&&*entry!='#'){if(!valid_relative(entry)){r=PLZ_LOCAL_INVALID;break;}r=visit(ctx,entry);if(r!=PLZ_LOCAL_OK)break;}
   n=0;if(c==EOF)break;
  }else if(c==0||n+1>=sizeof line){r=PLZ_LOCAL_INVALID;break;}else line[n++]=(char)c;
 }
 if(ferror(f)||fstat(fileno(f),&after)||!m3u_same(&before,&after))r=PLZ_LOCAL_IO;
 if(fclose(f)||lstat(full,&after)||!m3u_same(&before,&after))r=PLZ_LOCAL_IO;
 return r;
}
static PlzLocalResult import_add(void*ctx,const char*entry){return add(ctx,entry);}
PlzLocalResult plz_local_import(PlzLocalPlayer*p,const char*relative){
 if(!p)return PLZ_LOCAL_INVALID;
 size_t initial=p->count;
 PlzLocalResult r=plz_local_m3u_read(p->root,relative,import_add,p);
 if(r!=PLZ_LOCAL_OK){p->count=initial;return r;}reorder(p);return PLZ_LOCAL_OK;
}
