/* SPDX-License-Identifier: ISC — native views only; no provider credentials or transport. */
#ifndef PLZ_SERVICE_VIEW_H
#define PLZ_SERVICE_VIEW_H
#include "official_login_qr.h"

typedef enum { PLZ_SERVICE_CLOSED, PLZ_SERVICE_SPOTIFY, PLZ_SERVICE_DISCORD, PLZ_SERVICE_TRANSFER } PlzServiceKind;
typedef struct {PlzServiceKind kind; unsigned tab; bool official_page;} PlzServiceView;
static inline void plz_service_open(PlzServiceView*v,PlzServiceKind kind){if(v)*v=(PlzServiceView){.kind=kind};}
static inline unsigned plz_service_tabs(PlzServiceKind k){return k==PLZ_SERVICE_TRANSFER?1u:5u;}
static inline PlzRect plz_service_tab_rect(PlzServiceKind k,unsigned i){return k==PLZ_SERVICE_DISCORD?(PlzRect){42,146+(int)i*70,238,58}:(PlzRect){42+(int)i*194,98,182,52};}
static inline PlzRect plz_service_back_rect(void){return (PlzRect){1030,651,210,48};}
static inline PlzRect plz_service_account_rect(void){return (PlzRect){360,493,400,58};}
static inline bool plz_service_hit(PlzRect r,int x,int y){return x>=r.x&&y>=r.y&&x<r.x+r.w&&y<r.y+r.h;}
static inline void plz_service_command(PlzServiceView*v,int direction,bool accept,bool back){
 if(!v||v->kind==PLZ_SERVICE_CLOSED)return;
 if(back){if(v->official_page)v->official_page=false;else v->kind=PLZ_SERVICE_CLOSED;return;}
 if(v->official_page)return;
 unsigned n=plz_service_tabs(v->kind);
 if(direction)v->tab=(v->tab+n+(direction<0?-1:1))%n;
 if(accept&&v->kind==PLZ_SERVICE_SPOTIFY){if(v->tab==4)v->official_page=true;else v->tab=4;}
 else if(accept&&v->kind==PLZ_SERVICE_DISCORD)v->tab=4;
}
static inline void plz_service_touch(PlzServiceView*v,int x,int y){
 if(!v||v->kind==PLZ_SERVICE_CLOSED)return;
 if(v->official_page){if(plz_login_page_hit_back(x,y))v->official_page=false;return;}
 if(plz_service_hit(plz_service_back_rect(),x,y)){v->kind=PLZ_SERVICE_CLOSED;return;}
 for(unsigned i=0;v->kind!=PLZ_SERVICE_TRANSFER&&i<plz_service_tabs(v->kind);i++)if(plz_service_hit(plz_service_tab_rect(v->kind,i),x,y)){v->tab=i;return;}
 if(v->kind!=PLZ_SERVICE_TRANSFER&&plz_service_hit(plz_service_account_rect(),x,y))plz_service_command(v,0,true,false);
}
static inline void plz_svc_text(const PlzPaint*p,int x,int y,int w,int h,int sz,uint32_t color,const char*s){p->text(p->ctx,(PlzRect){x,y,w,h},sz,color,PLZ_TEXT_LEFT,s);}
static inline void plz_svc_rect(const PlzPaint*p,int x,int y,int w,int h,int rad,uint32_t color){p->rect(p->ctx,(PlzRect){x,y,w,h},rad,color);}
static inline void plz_service_paint(const PlzServiceView*v,const PlzPaint*p,PlzStyle st,const PlzCustomColors*pal){
 if(!v||!p||!p->text||!p->rect||v->kind==PLZ_SERVICE_CLOSED)return;
 
 const bool spotify=v->kind==PLZ_SERVICE_SPOTIFY,discord=v->kind==PLZ_SERVICE_DISCORD;
 uint32_t bg=spotify?0x101914:discord?0x171b28:0x101f2a,card=spotify?0x1d2c23:discord?0x232b3e:0x203847,fg=0xf5f8fa,muted=0xbec9cb,accent=spotify?0x64e49a:discord?0xa9b8ff:0x78dbc6;
 if(pal&&pal->mask){bg=plz_theme_color(st,pal,PLZ_BG);card=plz_theme_color(st,pal,PLZ_SURFACE);fg=plz_theme_color(st,pal,PLZ_TEXT);muted=fg;accent=plz_theme_color(st,pal,PLZ_ACCENT);}
 plz_svc_rect(p,0,0,1280,720,0,bg);
 if(v->official_page){
  plz_svc_text(p,42,24,1198,60,37,fg,"Spotify  /  Official account page");
  plz_svc_rect(p,42,112,1198,486,22,card);plz_login_qr_paint(p,82,169,10,plz_login_spotify_rows);
  plz_svc_text(p,488,154,718,56,30,fg,"Open Spotify on your phone");
  plz_svc_text(p,488,229,718,40,21,muted,"Scan this link and verify the exact official address:");
  plz_svc_text(p,488,277,718,44,22,accent,PLZ_LOGIN_QR_SPOTIFY_URL);
  plz_svc_text(p,488,353,718,42,23,fg,"Website shortcut only - not console authorization.");
  plz_svc_text(p,488,407,718,42,20,muted,"Signing in does not link Plaza or authorize playback.");
  plz_svc_text(p,488,461,718,42,20,muted,"An approved callback and session service are required.");
  plz_svc_text(p,42,651,950,48,20,muted,"Plaza never reads your Spotify password.");
  PlzRect b=plz_login_page_back();p->rect(p->ctx,b,11,card);p->text(p->ctx,b,21,fg,PLZ_TEXT_CENTER,"B  Back");return;
 }

 plz_svc_text(p,42,24,700,58,40,fg,spotify?"Spotify":discord?"Discord":"FTP & USB");
 plz_svc_rect(p,984,35,256,39,19,card);plz_svc_text(p,1001,36,225,37,18,muted, "Not connected");
 static const char*const music_tabs[]={"Home","Search","Your Library","Now Playing","Account"};
 static const char*const chat_tabs[]={"Servers","Friends / DMs","Voice","Notifications","Account"};
 for(unsigned i=0;i<plz_service_tabs(v->kind)&&spotify;i++){
  PlzRect r=plz_service_tab_rect(v->kind,i);bool selected=i==v->tab;
  p->rect(p->ctx,r,12,selected?accent:card);
  if(selected)p->rect(p->ctx,(PlzRect){r.x+3,r.y+3,r.w-6,r.h-6},9,bg);
  p->text(p->ctx,r,21,selected?accent:muted,PLZ_TEXT_CENTER,spotify?music_tabs[i]:chat_tabs[i]);
 }
 if(spotify){
  static const char*const headings[]={"Your listening space","Find music","Your saved music","Nothing playing","Connect your account"};
  static const char*const details[]={"Recently played, playlists and recommendations need a linked account.","Search requires an authorized Spotify connection.","Playlists, albums, artists and favorites will appear when linked.","No eligible Spotify Connect device is connected.","Official sign-in is available. It does not pair this console yet."};
  plz_svc_rect(p,42,177,278,400,22,card);
  /* Original compact record illustration: never a fake album cover. */
  plz_svc_rect(p,99,215,164,164,82,0x0b1610);plz_svc_rect(p,132,248,98,98,49,0x426b50);plz_svc_rect(p,166,282,30,30,15,accent);
  plz_svc_text(p,74,398,220,38,23,fg,"Spotify Connect");plz_svc_text(p,74,444,220,34,17,muted,"No linked device");
  plz_svc_rect(p,344,177,896,400,22,card);plz_svc_text(p,370,208,840,56,36,fg,headings[v->tab]);
  plz_svc_text(p,370,282,840,52,22,muted,details[v->tab]);
  if(v->tab==3){plz_svc_text(p,370,355,840,37,18,muted,"Playback, volume, queue, shuffle and repeat unavailable");plz_svc_rect(p,370,405,820,5,2,0x65746d);}
  else if(v->tab==4){plz_svc_text(p,370,355,840,50,21,muted,"Native authorization and session transport are not installed.");plz_svc_text(p,370,411,840,34,18,muted,"Plaza never asks for your password.");}
  else plz_svc_text(p,370,365,840,50,21,muted,"Account and playback data are unavailable offline.");
  PlzRect a=plz_service_account_rect();p->rect(p->ctx,a,29,accent);p->text(p->ctx,a,20,bg,PLZ_TEXT_CENTER,v->tab==4?"A  Official sign-in page":"A  Account information");
 }else if(discord){
  static const char*const headings[]={"Your communities","Friends and direct messages","Voice rooms","Notifications","Account connection"};
  static const char*const details[]={"Server and channel metadata are not available.","Friends and messaging require an approved integration.","Voice, mute, deafen and speaking state are unavailable.","No authorized notification feed is connected.","Use the approved Discord desktop identity companion."};
  plz_svc_rect(p,42,111,238,478,16,card);
  /* Sidebar is navigation (not a fabricated list of servers/channels). */
  for(unsigned i=0;i<5;i++){PlzRect r=plz_service_tab_rect(v->kind,i);p->rect(p->ctx,r,10,i==v->tab?accent:card);if(i==v->tab)p->rect(p->ctx,(PlzRect){r.x+3,r.y+3,r.w-6,r.h-6},8,bg);p->text(p->ctx,r,20,i==v->tab?accent:muted,PLZ_TEXT_CENTER,chat_tabs[i]);}
  plz_svc_rect(p,304,111,936,478,18,card);
  plz_svc_text(p,344,145,856,52,34,fg,headings[v->tab]);
  plz_svc_rect(p,344,210,856,2,0,0x65748a);
  plz_svc_text(p,360,245,824,54,24,fg,details[v->tab]);
  plz_svc_text(p,360,323,824,46,20,muted,"No native account session or approved social API is connected.");
  if(v->tab==4){plz_svc_text(p,360,390,824,46,19,muted,"Discord authorization must happen through the official provider.");plz_svc_text(p,360,448,824,35,19,muted,"No passwords, user tokens or unofficial account automation.");}
  else {PlzRect a=plz_service_account_rect();p->rect(p->ctx,a,12,accent);p->text(p->ctx,a,20,bg,PLZ_TEXT_CENTER,"A  Account information");}
 }else{
  plz_svc_rect(p,42,123,1198,454,20,card);plz_svc_text(p,72,168,1136,58,36,fg,"Connection services unavailable");
  plz_svc_text(p,72,260,1136,42,24,muted,"This build has no native transfer runtime available.");
  plz_svc_text(p,72,330,1136,42,21,muted,"FTP and USB status are not measured; no transfer is active.");
 }
 plz_svc_rect(p,42,625,1198,2,0,card);
 plz_svc_text(p,42,651,950,48,20,muted,spotify?"Left / Right  Browse    A  Account / official page":discord?(v->tab==4?"Up / Down  Browse":"Up / Down  Browse    A  Account"):"No transfer action available");
 PlzRect b=plz_service_back_rect();p->rect(p->ctx,b,11,card);p->text(p->ctx,b,21,fg,PLZ_TEXT_CENTER,"B  Back");
}
#endif
