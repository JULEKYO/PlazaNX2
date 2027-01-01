#define _POSIX_C_SOURCE 200809L
#include "preferences.h"
#include "audio_view.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
typedef struct {PlzRect boxes[32];size_t n;} Bounds;
static void r(void*c,PlzRect b,int rad,uint32_t col){(void)c;(void)rad;(void)col;assert(b.x>=0&&b.y>=0&&b.w>0&&b.h>0&&b.x+b.w<=1280&&b.y+b.h<=720);}
static void t(void*c,PlzRect b,int sz,uint32_t col,PlzTextAlign a,const char*s){(void)a;assert(sz>0&&s);r(c,b,0,col);Bounds*x=c;assert(x->n<32);for(size_t i=0;i<x->n;i++){PlzRect q=x->boxes[i];assert(b.x>=q.x+q.w||q.x>=b.x+b.w||b.y>=q.y+q.h||q.y>=b.y+b.h);}x->boxes[x->n++]=b;}
int main(void){
 char d[]="/tmp/plaza-audio-prefs-XXXXXX";assert(mkdtemp(d));char p[256],tmp[256];snprintf(p,sizeof p,"%s/audio.v1",d);snprintf(tmp,sizeof tmp,"%s/audio.v1.tmp",d);
 PlzAudioPreferences pref=plz_audio_pref_defaults();assert(pref.enabled&&pref.music==70&&pref.sfx==70);
 assert(plz_audio_pref_load(d,&pref)==PLZ_AUDIO_PREF_MISSING);
 pref=(PlzAudioPreferences){25,90,false,true};assert(plz_audio_pref_save(d,pref)==PLZ_AUDIO_PREF_OK);
 PlzAudioPreferences q={0};assert(plz_audio_pref_load(d,&q)==PLZ_AUDIO_PREF_OK&&!q.enabled&&q.music==25&&q.sfx==90&&q.homebrew_channel);
 FILE*f=fopen(tmp,"wb");assert(f&&!fclose(f));assert(plz_audio_pref_save(d,(PlzAudioPreferences){1,2,true,false})==PLZ_AUDIO_PREF_IO);unlink(tmp);
 f=fopen(p,"r+b");assert(f&&fseek(f,8,SEEK_SET)==0&&fputc(44,f)==44&&!fclose(f));
 assert(plz_audio_pref_load(d,&q)==PLZ_AUDIO_PREF_INVALID&&q.music==25);assert(plz_audio_pref_save(d,pref)==PLZ_AUDIO_PREF_INVALID);
 unlink(p);rmdir(d);Bounds b={0};PlzPaint paint={r,t,&b,NULL};for(unsigned st=0;st<PLZ_STYLE_COUNT;st++){b.n=0;plz_audio_paint(pref,(PlzAudioDeviceStatus){.state=PLZ_DEVICE_READY,.music_active=true},2,&paint,(PlzStyle)st,NULL);}
 puts("PASS audio defaults and persisted independent gains, corruption/temp guard, nonoverlapping audio views");
}
