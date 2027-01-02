/* SPDX-License-Identifier: ISC */
#include "transfer_view.h"
#include "../ui/showcase/transfer.inc"
#include "../ui/showcase/paint.h"
#include <stdio.h>
#include <inttypes.h>
#include <string.h>
static void text(const PlzPaint*p,int x,int y,int w,int h,int size,uint32_t color,const char*s){p->text(p->ctx,(PlzRect){x,y,w,h},size,color,PLZ_TEXT_LEFT,s);}
static void button(const PlzPaint*p,PlzRect r,uint32_t c,uint32_t fg,const char*s){p->rect(p->ctx,r,12,c);p->text(p->ctx,r,22,fg,PLZ_TEXT_CENTER,s);}
static bool inside(PlzRect r,int x,int y){return x>=r.x&&y>=r.y&&x<r.x+r.w&&y<r.y+r.h;}
static const PlzRect act={70,638,350,62},reveal_button={465,638,350,62},back={860,638,350,62};
PlzTransferViewAction plz_transfer_view_touch(int x,int y){return inside(act,x,y)?PLZ_TRANSFER_VIEW_ACT:inside(reveal_button,x,y)?PLZ_TRANSFER_VIEW_REVEAL:inside(back,x,y)?PLZ_TRANSFER_VIEW_BACK:PLZ_TRANSFER_VIEW_NONE;}
void plz_transfer_view_paint(const PlzPaint*p,PlzStyle style,const PlzCustomColors*pal,const PlzNativeTransferSnapshot*s,bool reveal,const char*notice){if(!p||!p->rect||!p->text||!s)return;uint32_t bg=plz_theme_color(style,pal,PLZ_BG),surface=plz_theme_color(style,pal,PLZ_SURFACE),fg=plz_theme_color(style,pal,PLZ_TEXT),accent=plz_theme_color(style,pal,PLZ_ACCENT);if(!pal||!pal->mask){bg=0x101922;surface=0x303038;fg=0xfaf8ef;accent=0xffc979;}
 p->rect(p->ctx,(PlzRect){0,0,1280,720},0,bg);symbol(p,ART_ARROWS_TRANSFER_UP_DOWN,68,29,49,accent);
 text(p,134,25,1060,58,34,fg,"Plaza Transfer / FTP (read-only)");p->rect(p->ctx,(PlzRect){70,91,1140,120},12,surface);fill(p,70,105,6,92,3,accent);text(p,90,100,1100,36,23,fg,"WARNING: FTP is unencrypted. Use only a trusted private LAN.");text(p,90,140,1100,32,19,fg,"Credentials and file contents can be intercepted. No uploads, saves or system access.");text(p,90,173,1100,30,17,fg,"Starts only after your explicit A confirmation. Stops when you leave.");
 const char*states[]={"Starting...","Active","Stopping...","Stopped","Transfer folder missing or inaccessible","Private LAN unavailable / network owner busy","Listener unavailable"};const char*state=(unsigned)s->state<sizeof states/sizeof*states?states[s->state]:"Unavailable";symbol(p,ART_SERVER,70,234,37,accent);
 text(p,122,232,1088,43,27,fg,state);text(p,70,286,1140,35,19,fg,"Folder: sdmc:/switch/Plaza-NX2/transfer");text(p,70,322,1140,35,19,fg,"Put permitted files in this existing folder on the SD card. FTP cannot create or modify files.");
 if(s->state==PLZ_TRANSFER_ACTIVE){char line[160];snprintf(line,sizeof line,"Address: %s : %u   |   Username: plaza",s->ipv4,(unsigned)s->progress.port);text(p,70,372,1140,38,25,fg,line);text(p,70,416,1140,38,23,fg,reveal&&s->password[0]?s->password:"Password hidden. Press X to reveal locally.");snprintf(line,sizeof line,"Download: %" PRIu64 " / %" PRIu64 " bytes   |   %.1f KiB/s",s->progress.bytes,s->progress.total,(double)s->progress.bytes_per_second/1024);text(p,70,462,1140,38,21,fg,line);unsigned permille=s->progress.total?(unsigned)(s->progress.bytes<=s->progress.total?s->progress.bytes*1000/s->progress.total:1000):0;p->rect(p->ctx,(PlzRect){70,510,1140,14},7,surface);if(permille)p->rect(p->ctx,(PlzRect){70,510,(int)(1140u*permille/1000u),14},7,accent);}
 if(notice&&*notice)text(p,70,550,1140,43,18,fg,notice);
 bool pending=s->state==PLZ_TRANSFER_STARTING||s->state==PLZ_TRANSFER_ACTIVE;button(p,act,accent,bg,s->state==PLZ_TRANSFER_STOPPING?"Stopping...":pending?"A Stop":"A Start read-only FTP");button(p,reveal_button,surface,fg,reveal?"X Hide password":"X Reveal password");button(p,back,surface,fg,"B Stop / Back");}
