/* SPDX-License-Identifier: ISC — static, public web links; never login challenges. */
#ifndef PLZ_OFFICIAL_LOGIN_QR_H
#define PLZ_OFFICIAL_LOGIN_QR_H
#include "menu_view.h"
/* QR Model 2, version 3, error correction M, byte mode. Generated offline
 * with libqrencode 4.1.1 from these exact HTTPS pages. Bits are x=0 at LSB.
 * No query, session, token, account, challenge, or callback is encoded. */
#define PLZ_LOGIN_QR_STEAM_URL "https://help.steampowered.com/en/login"
#define PLZ_LOGIN_QR_SPOTIFY_URL "https://accounts.spotify.com/en/login"
#define PLZ_LOGIN_QR_SIZE 29
static const uint32_t plz_login_steam_rows[PLZ_LOGIN_QR_SIZE]={
 0x1fd9347fu,0x10579641u,0x17554b5du,0x1742f15du,0x175d395du,0x1051f941u,0x1fd5557fu,0x00191100u,0x07d2087du,0x117d3321u,0x0150ff6fu,0x0b7dbb21u,0x068e547bu,0x11df0e34u,0x07238d55u,0x08c54688u,0x0612037fu,0x15dc6f07u,0x0596fd7du,0x09b12511u,0x1dfa455du,0x1f171300u,0x075b9a7fu,0x1919d141u,0x05f2955du,0x1e0f515du,0x0fe1855du,0x0b110041u,0x040e3d7fu};
static const uint32_t plz_login_spotify_rows[PLZ_LOGIN_QR_SIZE]={
 0x1fc6547fu,0x10537941u,0x17448d5du,0x175bc15du,0x175b2a5du,0x10456441u,0x1fd5557fu,0x0011ab00u,0x0e76d341u,0x0daec237u,0x00939e68u,0x02bdc3a1u,0x10d16eecu,0x19ddeda2u,0x06c6f9ddu,0x15106782u,0x06125a45u,0x1dff8b09u,0x1248fe57u,0x0109d009u,0x1df21ac1u,0x031fa100u,0x0758f87fu,0x0919b241u,0x13fd3a5du,0x16378a5du,0x0fdbb85du,0x17c05441u,0x0542b17fu};
/* Draw contiguous runs of full-size, opaque black modules and four-module
 * white quiet zones. No interpolation or theme colors inside the symbol. */
static inline void plz_login_qr_paint(const PlzPaint*p,int x,int y,int scale,const uint32_t rows[PLZ_LOGIN_QR_SIZE]){
 if(scale<1||scale>12)return;
 p->rect(p->ctx,(PlzRect){x,y,(PLZ_LOGIN_QR_SIZE+8)*scale,(PLZ_LOGIN_QR_SIZE+8)*scale},0,0xffffffffu);
 for(unsigned row=0;row<PLZ_LOGIN_QR_SIZE;row++){
  unsigned col=0;while(col<PLZ_LOGIN_QR_SIZE){
   if(!(rows[row]&(UINT32_C(1)<<col))){col++;continue;}
   unsigned start=col++;while(col<PLZ_LOGIN_QR_SIZE&&(rows[row]&(UINT32_C(1)<<col)))col++;
   p->rect(p->ctx,(PlzRect){x+(4+(int)start)*scale,y+(4+(int)row)*scale,(int)(col-start)*scale,scale},0,0xff000000u);
  }
 }
}
/* Shared provider-specific destination help, no account connection action. */
static inline PlzRect plz_login_page_back(void){return(PlzRect){1000,650,230,54};}
static inline bool plz_login_page_hit_back(int x,int y){PlzRect q=plz_login_page_back();return x>=q.x&&x<q.x+q.w&&y>=q.y&&y<q.y+q.h;}
static inline void plz_login_page_paint(const PlzPaint*p,bool steam,PlzStyle st,const PlzCustomColors*pal){
 uint32_t bg=plz_theme_color(st,pal,PLZ_BG),fg=plz_theme_color(st,pal,PLZ_TEXT),surface=plz_theme_color(st,pal,PLZ_SURFACE),accent=plz_theme_color(st,pal,PLZ_ACCENT);
 p->rect(p->ctx,(PlzRect){0,0,1280,720},0,bg);
 p->text(p->ctx,(PlzRect){48,22,1180,50},34,fg,PLZ_TEXT_LEFT,steam?"Steam / Official sign-in page":"Spotify / Official sign-in page");
 p->text(p->ctx,(PlzRect){48,78,1180,36},23,accent,PLZ_TEXT_LEFT,"Not linked to Plaza-NX2");
 p->rect(p->ctx,(PlzRect){48,130,1184,500},18,surface);
 plz_login_qr_paint(p,88,176,10,steam?plz_login_steam_rows:plz_login_spotify_rows);
 p->text(p->ctx,(PlzRect){490,165,708,58},28,fg,PLZ_TEXT_LEFT,"Open the provider's website on your phone");
 p->text(p->ctx,(PlzRect){490,228,708,46},20,fg,PLZ_TEXT_LEFT,"Scan with your phone camera and verify this exact address:");
 p->text(p->ctx,(PlzRect){490,281,708,46},21,fg,PLZ_TEXT_LEFT,steam?PLZ_LOGIN_QR_STEAM_URL:PLZ_LOGIN_QR_SPOTIFY_URL);
 p->text(p->ctx,(PlzRect){490,352,708,42},21,fg,PLZ_TEXT_LEFT,steam?"This is NOT a Steam Guard challenge.":"This is a website link, not an authorization code.");
 p->text(p->ctx,(PlzRect){490,403,708,42},21,fg,PLZ_TEXT_LEFT,"Use only the official website's own sign-in options.");
 p->text(p->ctx,(PlzRect){490,454,708,42},21,fg,PLZ_TEXT_LEFT,"Signing in stays on that website; Plaza receives no data.");
 p->text(p->ctx,(PlzRect){490,511,708,42},19,fg,PLZ_TEXT_LEFT,steam?"Your imported library and selection are unchanged.":"Local music and playlist playback continue unchanged.");
 p->text(p->ctx,(PlzRect){490,562,708,42},18,fg,PLZ_TEXT_LEFT,"No account, credentials, or pairing are requested by Plaza.");
 p->text(p->ctx,(PlzRect){48,650,930,54},17,fg,PLZ_TEXT_LEFT,"Plaza never reads your password. Sign-in is handled by the official provider.");
 PlzRect q=plz_login_page_back();p->rect(p->ctx,q,9,surface);p->text(p->ctx,q,22,fg,PLZ_TEXT_CENTER,"B Back");
}
#endif
