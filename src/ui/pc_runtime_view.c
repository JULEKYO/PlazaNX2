/* SPDX-License-Identifier: ISC */
#include "pc_runtime_view.h"
#include "../ui/showcase/runtime.inc"
#include "../ui/showcase/paint.h"
#include "official_login_qr.h"
#include <stdio.h>
#include <string.h>
#define SHOW_COUNT PLZ_RUNTIME_USER_PORT
#define CENTER_STREAM ((unsigned)SHOW_COUNT)
#define CENTER_DESKTOP (CENTER_STREAM+1u)
#define CENTER_ACCOUNT_HELP (CENTER_DESKTOP+1u)
#define CENTER_COUNT (CENTER_ACCOUNT_HELP+1u)
#define CENTER_PAGE 6u
void plz_runtime_view_open(PlzRuntimeView*v){if(v){memset(v,0,sizeof*v);v->stage=PLZ_RTV_LIST;}}
void plz_runtime_view_open_catalog(PlzRuntimeView*v){plz_runtime_view_open(v);if(v)v->catalog_only=true;}
bool plz_runtime_view_desktop_info(const PlzRuntimeView*v){return v&&v->catalog_only&&v->catalog_index==CENTER_DESKTOP&&v->stage==PLZ_RTV_DETAIL;}
static const char*state(const PlzRuntimeDescriptor*d){return d->evidence==PLZ_RT_UPSTREAM_ARTIFACT?"Upstream Switch 2 build":d->evidence==PLZ_RT_PORT_CANDIDATE?"Research candidate":"Native runtime unavailable";}
void plz_runtime_view_failure(PlzRuntimeView*v,const char*notice){if(v){v->stage=PLZ_RTV_ERROR;snprintf(v->notice,sizeof v->notice,"%s",notice?notice:"Open failed");}}
void plz_runtime_catalog_command(PlzRuntimeView*v,PlzRuntimeWorker*w,int dx,int dy,int page,bool accept,bool back){
 if(!v||!v->catalog_only||v->stage==PLZ_RTV_CLOSED)return;
 if(back){plz_runtime_worker_cancel(w);v->notice[0]=0;if(v->stage==PLZ_RTV_LIST)v->stage=PLZ_RTV_CLOSED;else if(v->stage==PLZ_RTV_DETAIL)v->stage=PLZ_RTV_LIST;else v->stage=PLZ_RTV_DETAIL;return;}
 if(v->stage==PLZ_RTV_LIST){
  int i=(int)v->catalog_index;if(page)i+=page*(int)CENTER_PAGE;else if(dy)i+=dy*3;else i+=dx;
  if(i<0)i=0;
  if(i>=(int)CENTER_COUNT)i=CENTER_COUNT-1;
  v->catalog_index=(unsigned)i;
  if(accept){if(v->catalog_index<SHOW_COUNT)v->selected=(PlzRuntimeKind)v->catalog_index;v->stage=PLZ_RTV_DETAIL;}
  return;
 }
 if(!accept||v->catalog_index>=SHOW_COUNT||(v->stage!=PLZ_RTV_DETAIL&&v->stage!=PLZ_RTV_ERROR))return;
 const PlzRuntimeDescriptor*d=plz_runtime_descriptor(v->selected);
 if(!d||d->evidence!=PLZ_RT_UPSTREAM_ARTIFACT)return;
 if(!plz_runtime_worker_review(w,v->selected)){plz_runtime_view_failure(v,"Local review worker unavailable");return;}
 v->generation=plz_runtime_worker_status(w).generation;v->stage=PLZ_RTV_REVIEWING;v->notice[0]=0;
}
void plz_runtime_view_command(PlzRuntimeView*v,PlzRuntimeWorker*w,int dy,bool accept,bool back){if(!v||v->stage==PLZ_RTV_CLOSED)return;if(v->catalog_only){plz_runtime_catalog_command(v,w,dy,0,0,accept,back);return;}if(back){plz_runtime_worker_cancel(w);v->notice[0]=0;if(v->stage==PLZ_RTV_LIST)v->stage=PLZ_RTV_CLOSED;else if(v->stage==PLZ_RTV_DETAIL)v->stage=PLZ_RTV_LIST;else v->stage=PLZ_RTV_DETAIL;return;}if(v->stage==PLZ_RTV_LIST){if(dy<0&&v->selected>0)v->selected--;if(dy>0&&(unsigned)v->selected+1<SHOW_COUNT)v->selected++;if(accept)v->stage=PLZ_RTV_DETAIL;return;}if(!accept)return;const PlzRuntimeDescriptor*d=plz_runtime_descriptor(v->selected);if(v->stage==PLZ_RTV_DETAIL||v->stage==PLZ_RTV_ERROR){if(!d||d->evidence!=PLZ_RT_UPSTREAM_ARTIFACT)return;if(!plz_runtime_worker_review(w,v->selected)){plz_runtime_view_failure(v,"Local review worker unavailable");return;}v->generation=plz_runtime_worker_status(w).generation;v->stage=PLZ_RTV_REVIEWING;v->notice[0]=0;}else if(v->stage==PLZ_RTV_REVIEWED){if(!plz_runtime_worker_confirm(w,&v->reviewed)){plz_runtime_view_failure(v,"Review expired; inspect local files again");return;}v->generation=plz_runtime_worker_status(w).generation;v->stage=PLZ_RTV_RECHECKING;}}
bool plz_runtime_view_tick(PlzRuntimeView*v,PlzRuntimeWorker*w,PlzRuntimeReview*out){if(!v||!out||(v->stage!=PLZ_RTV_REVIEWING&&v->stage!=PLZ_RTV_RECHECKING)||(v->catalog_only&&v->stage!=PLZ_RTV_REVIEWING))return false;PlzRuntimeWorkerStatus s=plz_runtime_worker_status(w);if(s.generation!=v->generation)return false;if(s.state==PLZ_RTW_FAILED){v->result=s.result;plz_runtime_view_failure(v,plz_runtime_result_text(s.result));return false;}if(v->stage==PLZ_RTV_REVIEWING&&s.state==PLZ_RTW_REVIEW_READY){v->reviewed=s.review;v->stage=PLZ_RTV_REVIEWED;}else if(v->stage==PLZ_RTV_RECHECKING&&s.state==PLZ_RTW_OPEN_READY){if(!plz_runtime_review_matches(&v->reviewed,&s.review)){plz_runtime_view_failure(v,"Reviewed files changed; inspect again");return false;}*out=s.review;v->stage=PLZ_RTV_HANDOFF;plz_runtime_worker_cancel(w);return true;}return false;}
static PlzRect center_card(unsigned i){return (PlzRect){56+(int)(i%3)*393,145+(int)(i/3)*221,380,208};}
static PlzRect center_prev(void){return (PlzRect){56,596,180,48};}
static PlzRect center_next(void){return (PlzRect){1044,596,180,48};}
static PlzRect center_back(void){return (PlzRect){1054,661,170,44};}
static PlzRect center_review(void){return (PlzRect){56,596,760,48};}
static PlzRect legacy_center(void){return (PlzRect){65,661,780,42};}
static PlzRect row(unsigned i){return(PlzRect){65,92+(int)i*56,1150,50};}
static PlzRect action(void){return(PlzRect){65,570,900,60};}
static PlzRect backbox(void){return(PlzRect){985,570,230,60};}
static bool inside(PlzRect r,int x,int y){return x>=r.x&&y>=r.y&&x<r.x+r.w&&y<r.y+r.h;}
void plz_runtime_view_touch(PlzRuntimeView*v,PlzRuntimeWorker*w,int x,int y){if(!v)return;
 if(v->catalog_only){
  if(inside(center_back(),x,y)){plz_runtime_catalog_command(v,w,0,0,0,false,true);return;}
  if(v->stage==PLZ_RTV_LIST){unsigned start=v->catalog_index/CENTER_PAGE*CENTER_PAGE;
   if(inside(center_prev(),x,y)){plz_runtime_catalog_command(v,w,0,0,-1,false,false);return;}
   if(inside(center_next(),x,y)){plz_runtime_catalog_command(v,w,0,0,1,false,false);return;}
   for(unsigned i=0;i<CENTER_PAGE&&start+i<CENTER_COUNT;i++)if(inside(center_card(i),x,y)){v->catalog_index=start+i;plz_runtime_catalog_command(v,w,0,0,0,true,false);return;}
  }else if(inside(center_review(),x,y)){if(plz_runtime_view_desktop_info(v))v->steam_requested=true;else plz_runtime_catalog_command(v,w,0,0,0,true,false);}
  return;
 }
 if(v->stage==PLZ_RTV_LIST&&inside(legacy_center(),x,y)){plz_runtime_view_open_catalog(v);return;}
 if(v->stage==PLZ_RTV_LIST){for(unsigned i=0;i<SHOW_COUNT;i++)if(inside(row(i),x,y)){v->selected=(PlzRuntimeKind)i;plz_runtime_view_command(v,w,0,true,false);return;}if(inside((PlzRect){985,650,230,50},x,y))plz_runtime_view_command(v,w,0,false,true);}else if(inside(backbox(),x,y))plz_runtime_view_command(v,w,0,false,true);else if(inside(action(),x,y))plz_runtime_view_command(v,w,0,true,false);}
static void r(const PlzPaint*p,PlzRect q,int radius,uint32_t c){p->rect(p->ctx,q,radius,c);}
static void t(const PlzPaint*p,PlzRect q,int sz,uint32_t c,PlzTextAlign a,const char*s){p->text(p->ctx,q,sz,c,a,s);}
static void center_button(const PlzPaint*p,PlzRect q,uint32_t card,uint32_t fg,const char*s){r(p,q,9,card);t(p,q,21,fg,PLZ_TEXT_CENTER,s);}
static const char*center_name(unsigned i){const PlzRuntimeDescriptor*d=i<SHOW_COUNT?plz_runtime_descriptor((PlzRuntimeKind)i):NULL;
 return d?d->label:i==CENTER_STREAM?"PC streaming":i==CENTER_DESKTOP?"Desktop Steam library":"Official sign-in pages";}
static const char*center_short(unsigned i){return i==PLZ_RUNTIME_BUTTERSCOTCH?"Butterscotch":i==PLZ_RUNTIME_DOOM?"Chocolate Doom":center_name(i);}
static const char*center_group(unsigned i){return i<CENTER_STREAM?"Native port evidence":i==CENTER_STREAM?"Separate streaming backend":i==CENTER_DESKTOP?"Desktop-only companion":"Official browser links";}
static const char*center_status(unsigned i){if(i==CENTER_STREAM)return "External client and host required";if(i==CENTER_DESKTOP)return "Desktop manifests only";if(i==CENTER_ACCOUNT_HELP)return "No account linked";
 const PlzRuntimeDescriptor*d=plz_runtime_descriptor((PlzRuntimeKind)i);return d->evidence==PLZ_RT_UPSTREAM_ARTIFACT?"Local file review available":d->evidence==PLZ_RT_PORT_CANDIDATE?"Research only":"Native runtime unavailable";}
static void paint_center(const PlzRuntimeView*v,const PlzPaint*p,uint32_t bg,uint32_t card,uint32_t fg,uint32_t ac,uint32_t muted){
 r(p,(PlzRect){0,0,1280,720},0,bg);symbol(p,ART_DEVICES_PC,54,23,71,ac);
 t(p,(PlzRect){144,12,1070,54},34,fg,PLZ_TEXT_LEFT,"PC Gaming Center");
 t(p,(PlzRect){144,68,1070,45},22,fg,PLZ_TEXT_LEFT,"Compatibility evidence | Local inspection | Official account help");
 if(v->stage==PLZ_RTV_LIST){unsigned first=v->catalog_index/CENTER_PAGE*CENTER_PAGE;
  for(unsigned j=0;j<CENTER_PAGE&&first+j<CENTER_COUNT;j++){unsigned i=first+j;PlzRect q=center_card(j);bool sel=v->catalog_index==i;
   r(p,q,14,sel?ac:card);if(sel)r(p,(PlzRect){q.x+3,q.y+3,q.w-6,q.h-6},11,card);
   if(sel)r(p,(PlzRect){q.x+21,q.y+4,q.w-42,4},2,ac);
   if(p->image&&i<SHOW_COUNT)symbol(p,ART_PACKAGE,q.x+19,q.y+16,50,sel?ac:muted);
   else plz_system_icon_paint(p,i==CENTER_STREAM?PLZ_SYS_MONITOR:i==CENTER_DESKTOP?PLZ_SYS_LIBRARY:i==CENTER_ACCOUNT_HELP?PLZ_SYS_HELP:PLZ_SYS_GAMES,(PlzRect){q.x+16,q.y+13,60,60},ac,card,PLZ_SYS_NORMAL);
   t(p,(PlzRect){q.x+92,q.y+19,q.w-108,42},18,fg,PLZ_TEXT_LEFT,center_group(i));
   t(p,(PlzRect){q.x+16,q.y+80,q.w-32,59},22,fg,PLZ_TEXT_LEFT,center_short(i));
   r(p,(PlzRect){q.x+14,q.y+145,q.w-28,48},8,bg);
   t(p,(PlzRect){q.x+22,q.y+149,q.w-44,40},17,fg,PLZ_TEXT_LEFT,center_status(i));
  }
  center_button(p,center_prev(),card,fg,"L Previous");center_button(p,center_next(),card,fg,"R Next");
  char b[80];snprintf(b,sizeof b,"Page %u of %u  |  %u evidence records",first/CENTER_PAGE+1,(CENTER_COUNT+CENTER_PAGE-1)/CENTER_PAGE,CENTER_COUNT);
  t(p,(PlzRect){254,596,772,48},21,fg,PLZ_TEXT_CENTER,b);
 }else{
  unsigned i=v->catalog_index;const PlzRuntimeDescriptor*d=i<SHOW_COUNT?plz_runtime_descriptor((PlzRuntimeKind)i):NULL;
  r(p,(PlzRect){56,135,1168,450},14,card);
  t(p,(PlzRect){80,152,1120,48},30,fg,PLZ_TEXT_LEFT,center_name(i));
  t(p,(PlzRect){80,202,1120,40},22,ac,PLZ_TEXT_LEFT,center_status(i));
  if(d){
   t(p,(PlzRect){80,245,1120,43},19,fg,PLZ_TEXT_LEFT,d->note);
   t(p,(PlzRect){80,292,1120,36},18,fg,PLZ_TEXT_LEFT,d->upstream?d->upstream:"No verified source");
   if(d->native_nro){t(p,(PlzRect){80,330,1120,34},19,fg,PLZ_TEXT_LEFT,d->native_nro);t(p,(PlzRect){80,365,1120,34},19,fg,PLZ_TEXT_LEFT,d->required_marker);
    if(v->stage==PLZ_RTV_REVIEWED){char digest[65],b[120];for(unsigned j=0;j<32;j++)snprintf(digest+j*2,3,"%02x",v->reviewed.nro_digest[j]);snprintf(b,sizeof b,"Observed NRO: %llu bytes | marker: %llu bytes",(unsigned long long)v->reviewed.nro_size,(unsigned long long)v->reviewed.marker_size);
     t(p,(PlzRect){80,400,1120,36},20,fg,PLZ_TEXT_LEFT,b);t(p,(PlzRect){80,437,1120,35},18,fg,PLZ_TEXT_LEFT,digest);t(p,(PlzRect){80,477,1120,32},20,fg,PLZ_TEXT_LEFT,"Local review completed. No gameplay or ownership validation.");
    }else if(v->stage==PLZ_RTV_REVIEWING)t(p,(PlzRect){80,410,1120,45},23,fg,PLZ_TEXT_LEFT,"Checking selected local files in background...");
    else if(v->stage==PLZ_RTV_ERROR)t(p,(PlzRect){80,405,1120,52},23,fg,PLZ_TEXT_LEFT,v->notice);
    else if(i==PLZ_RUNTIME_DOOM)t(p,(PlzRect){80,405,1120,42},20,fg,PLZ_TEXT_LEFT,"Requires both local config files; no game data is bundled.");
    if(v->stage==PLZ_RTV_DETAIL||v->stage==PLZ_RTV_ERROR)center_button(p,center_review(),card,fg,"A Inspect local files (read-only)");
   }else t(p,(PlzRect){80,361,1120,44},21,fg,PLZ_TEXT_LEFT,"No review or launch offered for this profile.");
   t(p,(PlzRect){80,530,1120,38},19,muted,PLZ_TEXT_LEFT,"Evidence is not Switch 2 hardware compatibility or FPS.");
  }else if(i==CENTER_ACCOUNT_HELP){
   t(p,(PlzRect){80,245,1120,38},22,fg,PLZ_TEXT_CENTER,"Scan with your phone camera. Website links, not account pairing codes; no account data received.");
   t(p,(PlzRect){80,285,540,36},23,fg,PLZ_TEXT_CENTER,"Steam Support sign-in");
   t(p,(PlzRect){660,285,540,36},23,fg,PLZ_TEXT_CENTER,"Spotify account sign-in");
   t(p,(PlzRect){80,321,540,30},18,fg,PLZ_TEXT_CENTER,PLZ_LOGIN_QR_STEAM_URL);
   t(p,(PlzRect){660,321,540,30},18,fg,PLZ_TEXT_CENTER,PLZ_LOGIN_QR_SPOTIFY_URL);
   plz_login_qr_paint(p,239,357,6,plz_login_steam_rows);
   plz_login_qr_paint(p,819,357,6,plz_login_spotify_rows);
   t(p,(PlzRect){80,596,1120,29},18,fg,PLZ_TEXT_CENTER,"Verify the exact domain before signing in. The Steam QR shown here is NOT a Steam Guard challenge.");
   t(p,(PlzRect){80,627,1120,29},18,fg,PLZ_TEXT_CENTER,"Plaza never reads your password. Sign-in is handled by the official provider.");
  }else{
   const char*lines[4];
   if(i==CENTER_STREAM){lines[0]="Separate optional Super Moonlight NX2 client with compatible PC host.";lines[1]="No client, pairing, credentials, connection or stream is started here.";lines[2]="Host renders the game; console receiving performance is unverified.";lines[3]="Not native PC execution or official Steam Remote Play on Switch 2.";}
   else{lines[0]="Desktop companion reads a user-selected Steam library on their PC.";lines[1]="Its local manifests are not a Steam account, ownership or compatibility check.";lines[2]="Imported snapshots are separate and supplied explicitly by the user.";lines[3]="No account sign-in, QR, PC executable, remote control or stream.";}
   for(unsigned j=0;j<4;j++)t(p,(PlzRect){80,262+(int)j*62,1120,48},22,fg,PLZ_TEXT_LEFT,lines[j]);
   if(i==CENTER_DESKTOP)center_button(p,center_review(),card,fg,"X View imported desktop metadata");
  }
 }
 t(p,(PlzRect){56,661,980,44},19,fg,PLZ_TEXT_LEFT,v->stage==PLZ_RTV_LIST?"D-pad Select | A Details | Touch Tile":"Read-only review | B Return");
 center_button(p,center_back(),card,fg,"B Back");
}
void plz_runtime_view_paint(const PlzRuntimeView*v,const PlzPaint*p,PlzStyle st,const PlzCustomColors*pal){if(!v||!p||!p->rect||!p->text||v->stage==PLZ_RTV_CLOSED)return;uint32_t bg=plz_theme_color(st,pal,PLZ_BG),card=plz_theme_color(st,pal,PLZ_SURFACE),txt=plz_theme_color(st,pal,PLZ_TEXT),accent=plz_theme_color(st,pal,PLZ_ACCENT),muted=plz_theme_color(st,pal,PLZ_MUTED);if(v->catalog_only){
 if(!pal||!pal->mask){bg=0x10101b;card=0x242338;txt=0xf8f8ff;accent=0xb7f27b;muted=0xc6c5de;}
 paint_center(v,p,bg,card,txt,accent,muted);return;}r(p,(PlzRect){0,0,1280,720},0,bg);t(p,(PlzRect){65,22,1150,50},32,txt,PLZ_TEXT_LEFT,"Plaza-NX2 / Local PC runtimes");if(v->stage==PLZ_RTV_LIST){for(unsigned i=0;i<SHOW_COUNT;i++){const PlzRuntimeDescriptor*d=plz_runtime_descriptor((PlzRuntimeKind)i);PlzRect q=row(i);r(p,q,9,i==(unsigned)v->selected?accent:card);r(p,(PlzRect){q.x+3,q.y+3,q.w-6,q.h-6},7,card);plz_system_icon_paint(p,PLZ_SYS_OPEN,(PlzRect){q.x+13,q.y+5,40,40},i==(unsigned)v->selected?accent:muted,card,PLZ_SYS_NORMAL);t(p,(PlzRect){q.x+63,q.y+4,590,q.h-8},23,txt,PLZ_TEXT_LEFT,d->label);t(p,(PlzRect){q.x+670,q.y+4,q.w-690,q.h-8},18,muted,PLZ_TEXT_RIGHT,state(d));}t(p,(PlzRect){65,625,900,35},17,muted,PLZ_TEXT_LEFT,"Details only. No PC executable or game is downloaded or run here.");center_button(p,legacy_center(),card,txt,"X PC Gaming Center (read-only)");r(p,(PlzRect){985,650,230,50},8,card);t(p,(PlzRect){985,650,230,50},20,txt,PLZ_TEXT_CENTER,"B Back");return;}
 const PlzRuntimeDescriptor*d=plz_runtime_descriptor(v->selected);if(!d)return;t(p,(PlzRect){65,85,1150,52},28,txt,PLZ_TEXT_LEFT,d->label);t(p,(PlzRect){65,142,1150,36},20,accent,PLZ_TEXT_LEFT,state(d));t(p,(PlzRect){65,184,1150,42},18,muted,PLZ_TEXT_LEFT,d->upstream?d->upstream:"No verified source");t(p,(PlzRect){65,230,1150,45},18,txt,PLZ_TEXT_LEFT,d->note);
 if(d->native_nro){t(p,(PlzRect){65,280,1150,33},18,txt,PLZ_TEXT_LEFT,d->native_nro);t(p,(PlzRect){65,320,1150,33},18,txt,PLZ_TEXT_LEFT,d->required_marker);t(p,(PlzRect){65,358,1150,40},18,muted,PLZ_TEXT_LEFT,v->selected==PLZ_RUNTIME_DOOM?"Also needs default.cfg and chocolate-doom.cfg beside the NRO.":"Install official runner separately. Supply only game files you own.");}
 if(v->stage==PLZ_RTV_REVIEWING||v->stage==PLZ_RTV_RECHECKING)t(p,(PlzRect){65,414,1150,45},23,accent,PLZ_TEXT_LEFT,v->stage==PLZ_RTV_REVIEWING?"Checking selected files locally...":"Rechecking reviewed executable and marker...");
 if(v->stage==PLZ_RTV_REVIEWED){char digest[65],size[110];for(unsigned i=0;i<32;i++)snprintf(digest+i*2,3,"%02x",v->reviewed.nro_digest[i]);snprintf(size,sizeof size,"NRO: %llu bytes  |  Asset marker: %llu bytes (%s)",(unsigned long long)v->reviewed.nro_size,(unsigned long long)v->reviewed.marker_size,v->selected==PLZ_RUNTIME_DOOM?"IWAD metadata":"stat only");t(p,(PlzRect){65,405,1150,32},18,txt,PLZ_TEXT_LEFT,size);t(p,(PlzRect){65,439,1150,32},17,txt,PLZ_TEXT_LEFT,digest);t(p,(PlzRect){65,480,1150,40},19,muted,PLZ_TEXT_LEFT,"Review is not a game compatibility or ownership check.");}
 if(v->stage==PLZ_RTV_ERROR)t(p,(PlzRect){65,420,1150,60},23,txt,PLZ_TEXT_LEFT,v->notice);
 const char*a=v->stage==PLZ_RTV_REVIEWED?"A  I own these files — Open existing NRO":v->stage==PLZ_RTV_REVIEWING||v->stage==PLZ_RTV_RECHECKING?"Checking — B Cancel":d->native_nro?"A  Review local files":"Research only — no verified native runtime";r(p,action(),8,v->stage==PLZ_RTV_REVIEWED?accent:card);t(p,action(),23,v->stage==PLZ_RTV_REVIEWED?card:txt,PLZ_TEXT_CENTER,a);r(p,backbox(),8,card);t(p,backbox(),21,txt,PLZ_TEXT_CENTER,"B Back / Cancel");t(p,(PlzRect){65,650,1150,35},17,muted,PLZ_TEXT_LEFT,"No game or save changes; ordinary homebrew loader only. Hardware playback unverified.");}
