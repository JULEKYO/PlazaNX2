/* SPDX-License-Identifier: ISC */
#include "audio_view.h"
#include <stdio.h>
static void rect(const PlzPaint*p,int x,int y,int w,int h,int r,uint32_t c){p->rect(p->ctx,(PlzRect){x,y,w,h},r,c);}
static void txt(const PlzPaint*p,int x,int y,int w,int h,int sz,uint32_t c,const char*s){p->text(p->ctx,(PlzRect){x,y,w,h},sz,c,PLZ_TEXT_LEFT,s);}
void plz_audio_paint(PlzAudioPreferences pref,PlzAudioDeviceStatus status,unsigned selected,const PlzPaint*p,PlzStyle st,const PlzCustomColors*pal){
 if(!p||!p->text||!p->rect)return;
 uint32_t bg=plz_theme_color(st,pal,PLZ_BG),surface=plz_theme_color(st,pal,PLZ_SURFACE),text=plz_theme_color(st,pal,PLZ_TEXT),accent=plz_theme_color(st,pal,PLZ_ACCENT);
 rect(p,0,0,1280,720,0,bg);txt(p,65,30,1150,52,32,text,"Plaza-NX2 / Audio");
 char m[40],s[40];snprintf(m,sizeof m,"%u%%",pref.music);snprintf(s,sizeof s,"%u%%",pref.sfx);
 const char*names[]={"Background music","Music volume","Sound effects volume","Music source"};const char*values[]={pref.enabled?"On":"Off",m,s,pref.homebrew_channel?"HBC-style / original":"Default / theme"};
 for(unsigned i=0;i<4;i++){int y=105+97*(int)i;rect(p,65,y,1150,88,16,i==selected?accent:surface);rect(p,69,y+4,1142,80,13,surface);txt(p,90,y+8,550,68,26,text,names[i]);txt(p,650,y+8,540,68,24,text,values[i]);}
 char state[192],detail[256];
 const char *failure_names[]={"","memory allocation","audout init","unsupported output format","audout start","buffer submit","buffer release","no buffer releases"};
 if(status.state==PLZ_DEVICE_ERROR){
  const char*reason=(unsigned)status.failure<sizeof failure_names/sizeof failure_names[0]?failure_names[status.failure]:"unknown";
  snprintf(state,sizeof state,"Audio output error: %s (0x%08lX)",reason,(unsigned long)status.native_result);
 }else if(status.state==PLZ_DEVICE_STARTING)snprintf(state,sizeof state,"Starting audio output - waiting for released buffer");
 else if(status.state==PLZ_DEVICE_UNAVAILABLE)snprintf(state,sizeof state,"Audio output unavailable");
 else if(status.music_active&&!pref.music)snprintf(state,sizeof state,"Audio output ready - music muted by volume");
 else if(status.music_active)snprintf(state,sizeof state,"Audio output ready - music stream active");
 else if(status.stream_errors)snprintf(state,sizeof state,"Audio output ready - music stream error (%u)",status.stream_errors);
 else snprintf(state,sizeof state,"Audio output ready - no active music");
 switch(status.music.state){
 case PLZ_MUSIC_OFF:snprintf(detail,sizeof detail,"Background music is off.");break;
 case PLZ_MUSIC_ORIGINAL:snprintf(detail,sizeof detail,"%s - Plaza-NX2 original fallback.",pref.homebrew_channel?"Cloud Lantern":"Quiet Orbit");break;
 case PLZ_MUSIC_LOADED:snprintf(detail,sizeof detail,"Local source: %s",status.music.path);break;
 case PLZ_MUSIC_MISSING:snprintf(detail,sizeof detail,pref.homebrew_channel?"Add your homebrew-channel.wav, .opus, .mp3, .flac or .ogg to /switch/Plaza-NX2.":"No local music found. Add music.wav, .opus, .mp3, .flac or .ogg to /switch/Plaza-NX2.");break;
 case PLZ_MUSIC_NO_OPUS_DECODER:snprintf(detail,sizeof detail,"Opus not linked. Convert your local file to PCM16 music.wav.");break;
 case PLZ_MUSIC_BAD_FILE:snprintf(detail,sizeof detail,"Music file unsupported/corrupt; reload after checking the local audio format.");break;
 case PLZ_MUSIC_IO_ERROR:snprintf(detail,sizeof detail,"Cannot read local music file. Check the SD card and reload.");break;
 default:snprintf(detail,sizeof detail,"Local theme, global and legacy music; optional original fallback.");break;
 }
 txt(p,65,508,1150,42,18,text,state);
 txt(p,65,562,1150,35,18,text,detail);
 txt(p,65,644,1150,42,18,text,"Up / Down Select   Left / Right Adjust   A Toggle   X Reload   B Back (auto-save)");
}
