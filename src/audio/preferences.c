/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "preferences.h"
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
static const char*file="audio.v1";
PlzAudioPreferences plz_audio_pref_defaults(void){return(PlzAudioPreferences){70,70,true,false};}
static uint32_t crc(const unsigned char*b,size_t n){uint32_t c=UINT32_MAX;for(size_t i=0;i<n;i++){c^=b[i];for(unsigned j=0;j<8;j++)c=(c>>1)^((0u-(c&1u))&0xedb88320u);}return c^UINT32_MAX;}
static bool path(char*out,const char*d,const char*n){if(!d||!*d)return false;
#ifdef __SWITCH__
 if(strcmp(d,"sdmc:/switch/Plaza-NX2/config"))return false;
#endif
 struct stat s;if(lstat(d,&s)||!S_ISDIR(s.st_mode))return false;
 int len=snprintf(out,2048,"%s/%s",d,n);return len>0&&len<2048;}
static PlzAudioPrefResult read_pref(const char*p,PlzAudioPreferences*out){
 struct stat s;if(lstat(p,&s))return errno==ENOENT?PLZ_AUDIO_PREF_MISSING:PLZ_AUDIO_PREF_IO;
 if(!S_ISREG(s.st_mode)||s.st_size!=16)return PLZ_AUDIO_PREF_INVALID;
 FILE*f=fopen(p,"rb");if(!f)return PLZ_AUDIO_PREF_IO;unsigned char b[16];bool ok=fread(b,1,sizeof b,f)==sizeof b&&fgetc(f)==EOF&&!ferror(f);if(fclose(f))ok=false;
 if(!ok||memcmp(b,"PLZAUD01",8)||b[8]>100||b[9]>100||b[10]>1||b[11]>1)return PLZ_AUDIO_PREF_INVALID;
 uint32_t sum=0;for(unsigned i=0;i<4;i++)sum|=(uint32_t)b[12+i]<<(8*i);if(sum!=crc(b,12))return PLZ_AUDIO_PREF_INVALID;
 *out=(PlzAudioPreferences){b[8],b[9],b[10]!=0,b[11]!=0};return PLZ_AUDIO_PREF_OK;
}
PlzAudioPrefResult plz_audio_pref_load(const char*d,PlzAudioPreferences*out){char p[2048];if(!out||!path(p,d,file))return PLZ_AUDIO_PREF_IO;return read_pref(p,out);}
PlzAudioPrefResult plz_audio_pref_save(const char*d,PlzAudioPreferences v){
 char p[2048],tmp[2048];if(v.music>100||v.sfx>100||!path(p,d,file)||!path(tmp,d,"audio.v1.tmp"))return PLZ_AUDIO_PREF_IO;
 PlzAudioPreferences prior;PlzAudioPrefResult old=read_pref(p,&prior);if(old!=PLZ_AUDIO_PREF_OK&&old!=PLZ_AUDIO_PREF_MISSING)return old;
 unsigned char b[16]={0};memcpy(b,"PLZAUD01",8);b[8]=(unsigned char)v.music;b[9]=(unsigned char)v.sfx;b[10]=v.enabled;b[11]=v.homebrew_channel;uint32_t sum=crc(b,12);for(unsigned i=0;i<4;i++)b[12+i]=(unsigned char)(sum>>(8*i));
 FILE*f=fopen(tmp,"wbx");if(!f)return PLZ_AUDIO_PREF_IO;
 bool ok=fwrite(b,1,sizeof b,f)==sizeof b&&fflush(f)==0;
#ifndef __SWITCH__
 if(ok&&fsync(fileno(f)))ok=false;
#endif
 if(fclose(f))ok=false;
 if(!ok){remove(tmp);return PLZ_AUDIO_PREF_IO;}
 if(rename(tmp,p)){remove(tmp);return PLZ_AUDIO_PREF_IO;}
 return PLZ_AUDIO_PREF_OK;
}
