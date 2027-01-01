/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "preferences.h"
#include "../core/config_replace.h"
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
 struct stat s;if(plz_config_stat(d,&s)||!S_ISDIR(s.st_mode))return false;
 int len=snprintf(out,2048,"%s/%s",d,n);return len>0&&len<2048;}
static PlzAudioPrefResult read_pref(const char*p,PlzAudioPreferences*out){
 struct stat s;if(plz_config_stat(p,&s))return errno==ENOENT?PLZ_AUDIO_PREF_MISSING:PLZ_AUDIO_PREF_IO;
 if(!S_ISREG(s.st_mode)||s.st_size!=16)return PLZ_AUDIO_PREF_INVALID;
 FILE*f=fopen(p,"rb");if(!f)return PLZ_AUDIO_PREF_IO;unsigned char b[16];bool ok=fread(b,1,sizeof b,f)==sizeof b&&fgetc(f)==EOF&&!ferror(f);if(fclose(f))ok=false;
 if(!ok||memcmp(b,"PLZAUD01",8)||b[8]>100||b[9]>100||b[10]>1||b[11]>1)return PLZ_AUDIO_PREF_INVALID;
 uint32_t sum=0;for(unsigned i=0;i<4;i++)sum|=(uint32_t)b[12+i]<<(8*i);if(sum!=crc(b,12))return PLZ_AUDIO_PREF_INVALID;
 *out=(PlzAudioPreferences){b[8],b[9],b[10]!=0,b[11]!=0};return PLZ_AUDIO_PREF_OK;
}
PlzAudioPrefResult plz_audio_pref_load(const char*d,PlzAudioPreferences*out){
 char p[2048],bak[2048],tmp[2048];if(!out||!path(p,d,file)||!path(bak,d,"audio.v1.bak")||!path(tmp,d,"audio.v1.tmp"))return PLZ_AUDIO_PREF_IO;
 PlzAudioPrefResult r=read_pref(p,out);if(r!=PLZ_AUDIO_PREF_MISSING&&r!=PLZ_AUDIO_PREF_INVALID)return r;
 PlzAudioPrefResult b=read_pref(bak,out);if(b==PLZ_AUDIO_PREF_OK)return b;
 if(r==PLZ_AUDIO_PREF_MISSING&&b==PLZ_AUDIO_PREF_MISSING&&read_pref(tmp,out)==PLZ_AUDIO_PREF_OK)return PLZ_AUDIO_PREF_OK;
 return b==PLZ_AUDIO_PREF_MISSING?r:b;
}
static PlzReplaceState audio_validate_generation(const char*p){
 PlzAudioPreferences x;PlzAudioPrefResult r=read_pref(p,&x);
 return r==PLZ_AUDIO_PREF_OK?PLZ_REPLACE_VALID:r==PLZ_AUDIO_PREF_MISSING?PLZ_REPLACE_MISSING:r==PLZ_AUDIO_PREF_INVALID?PLZ_REPLACE_INVALID:PLZ_REPLACE_IO;
}
PlzAudioPrefResult plz_audio_pref_save(const char*d,PlzAudioPreferences v){
 char p[2048],bak[2048],tmp[2048],quarantine[2048];if(v.music>100||v.sfx>100||!path(p,d,file)||!path(bak,d,"audio.v1.bak")||
    !path(tmp,d,"audio.v1.tmp")||!path(quarantine,d,"audio.v1.corrupt"))return PLZ_AUDIO_PREF_IO;
 PlzReplaceState prepared=plz_config_prepare(d,p,bak,tmp,quarantine,audio_validate_generation);
 if(prepared!=PLZ_REPLACE_VALID)return prepared==PLZ_REPLACE_INVALID?PLZ_AUDIO_PREF_INVALID:PLZ_AUDIO_PREF_IO;
 unsigned char b[16]={0};memcpy(b,"PLZAUD01",8);b[8]=(unsigned char)v.music;b[9]=(unsigned char)v.sfx;b[10]=v.enabled;b[11]=v.homebrew_channel;uint32_t sum=crc(b,12);for(unsigned i=0;i<4;i++)b[12+i]=(unsigned char)(sum>>(8*i));
 FILE*f=fopen(tmp,"wbx");if(!f)return PLZ_AUDIO_PREF_IO;
 bool ok=fwrite(b,1,sizeof b,f)==sizeof b&&fflush(f)==0;
 if(ok&&fsync(fileno(f)))ok=false;
 if(fclose(f))ok=false;
 if(!ok){remove(tmp);return PLZ_AUDIO_PREF_IO;}
 return plz_config_commit(d,p,bak,tmp,quarantine,audio_validate_generation)?PLZ_AUDIO_PREF_OK:PLZ_AUDIO_PREF_IO;
}
