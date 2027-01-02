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
#endif
