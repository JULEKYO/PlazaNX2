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
 const char*names[]={"Background music","Music volume","Sound effects volume"};const char*values[]={pref.enabled?"On":"Off",m,s};
 for(unsigned i=0;i<3;i++){int y=115+125*(int)i;rect(p,65,y,1150,112,16,i==selected?accent:surface);rect(p,69,y+4,1142,104,13,surface);txt(p,90,y+11,550,80,26,text,names[i]);txt(p,650,y+11,540,80,24,text,values[i]);}
 const char*state=status.state==PLZ_DEVICE_READY?(status.music_active?"Audio output ready - local music playing":"Audio output ready - no active music"):status.state==PLZ_DEVICE_STARTING?"Starting audio output":status.state==PLZ_DEVICE_ERROR?"Audio output error":"Audio output unavailable";
 txt(p,65,508,1150,42,18,text,state);
 txt(p,65,562,1150,35,18,text,"Local music.wav, theme override and independent WAV effects. No bundled tracks.");
 txt(p,65,644,1150,42,18,text,"Up / Down  Select   Left / Right  Adjust   X  Reload music   A  Save   B  Back");
}
