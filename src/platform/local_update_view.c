/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "local_update_view.h"
#include "../ui/showcase/updates.inc"
#include "../ui/showcase/paint.h"
#include <switch.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
struct PlzLocalUpdateWorker {Thread thread;Mutex lock;bool done,stage,read_only;PlzLuResult current_result;PlzLuImage current_image;PlzLuProbe probe;PlzLuResult result;PlzLuPhase phase;};
static void run(void*arg){
 PlzLocalUpdateWorker*w=arg;
 const char*sd="sdmc:",*package=PLZ_LU_INBOX;
#ifdef PLZ_HOST_RECORDING
 char cwd[1024],sdbuf[1200],pkg[1400];
 if(!getcwd(cwd,sizeof cwd)){mutexLock(&w->lock);w->result=PLZ_LU_IO;w->current_result=PLZ_LU_IO;w->done=true;mutexUnlock(&w->lock);return;}
 snprintf(sdbuf,sizeof sdbuf,"%s/sdmc:",cwd);snprintf(pkg,sizeof pkg,"%s/switch/Plaza-NX2/update-inbox",sdbuf);sd=sdbuf;package=pkg;
#endif
 PlzLuProbe probe=w->probe;PlzLuResult result;PlzLuPhase phase=PLZ_LU_NONE;
 PlzLuImage current={0};PlzLuResult current_result=PLZ_LU_MISSING;
 if(w->read_only){
  current_result=plz_lu_current_image(sd,&current);
  result=plz_lu_probe(sd,package,&probe);
  if(result==PLZ_LU_OK||result==PLZ_LU_SAME_VERSION){current=probe.current;current_result=PLZ_LU_OK;}
 }else if(w->stage){
  result=plz_lu_stage(sd,package,&probe,true);
  if(result==PLZ_LU_OK){PlzLuStatus status;result=plz_lu_status(sd,probe.candidate.sha256,&status);phase=status.phase;}
 }else{
  result=plz_lu_probe(sd,package,&probe);
  if(result==PLZ_LU_OK||result==PLZ_LU_SAME_VERSION){PlzLuStatus status;if(plz_lu_status(sd,probe.candidate.sha256,&status)==PLZ_LU_OK)phase=status.phase;}
 }
 mutexLock(&w->lock);w->probe=probe;w->result=result;w->current_image=current;w->current_result=current_result;w->phase=phase;w->done=true;mutexUnlock(&w->lock);
}
static bool start(PlzLocalUpdateView*v,bool stage){
 if(v->read_only&&stage)return false;
 PlzLocalUpdateWorker*w=calloc(1,sizeof*w);if(!w)return false;
 w->stage=stage;w->read_only=v->read_only;w->probe=v->probe;mutexInit(&w->lock);
 if(R_FAILED(threadCreate(&w->thread,run,w,NULL,0x20000,0x2e,-2))){free(w);return false;}
 if(R_FAILED(threadStart(&w->thread))){threadClose(&w->thread);free(w);return false;}
 v->worker=w;v->stage=stage?PLZ_LUV_STAGING:PLZ_LUV_PROBING;return true;
}
static void finish(PlzLocalUpdateView*v){if(v->worker){threadWaitForExit(&v->worker->thread);threadClose(&v->worker->thread);free(v->worker);v->worker=NULL;}}
void plz_local_update_open(PlzLocalUpdateView*v){if(v&&v->stage==PLZ_LUV_CLOSED){memset(v,0,sizeof*v);v->stage=PLZ_LUV_INTRO;}}
void plz_local_update_open_readonly(PlzLocalUpdateView*v){if(v&&v->stage==PLZ_LUV_CLOSED){plz_local_update_open(v);v->read_only=true;v->current_result=PLZ_LU_MISSING;}}
void plz_local_update_close(PlzLocalUpdateView*v){if(v){finish(v);memset(v,0,sizeof*v);}}
void plz_local_update_poll(PlzLocalUpdateView*v){
 if(!v||!v->worker)return;
 PlzLocalUpdateWorker*w=v->worker;mutexLock(&w->lock);bool done=w->done;
 if(done){v->probe=w->probe;v->result=w->result;v->phase=w->phase;v->current_image=w->current_image;v->current_result=w->current_result;}mutexUnlock(&w->lock);
 if(!done)return;
 bool stage=w->stage;finish(v);
 if(v->cancelled){v->cancelled=false;v->stage=PLZ_LUV_INTRO;return;}
 v->stage=!v->read_only&&!stage&&v->result==PLZ_LU_OK&&v->phase==PLZ_LU_NONE?PLZ_LUV_REVIEW:PLZ_LUV_RESULT;
}
void plz_local_update_command(PlzLocalUpdateView*v,bool accept,bool back){
 if(!v)return;
 /* Poll happens separately before input, so an input during hashing cannot approve. */
 if(back){if(v->stage==PLZ_LUV_PROBING)v->cancelled=true;else if(v->stage==PLZ_LUV_REVIEW)v->stage=PLZ_LUV_INTRO;else if(v->stage==PLZ_LUV_INTRO||v->stage==PLZ_LUV_RESULT)plz_local_update_close(v);return;}
 if(!accept)return;
 if(v->read_only){
  if(v->stage==PLZ_LUV_INTRO||v->stage==PLZ_LUV_RESULT){
   memset(&v->probe,0,sizeof v->probe);memset(&v->current_image,0,sizeof v->current_image);v->current_result=PLZ_LU_MISSING;v->phase=PLZ_LU_NONE;
   if(!start(v,false)){v->result=PLZ_LU_IO;v->current_result=PLZ_LU_IO;v->stage=PLZ_LUV_RESULT;}
  }
  return;
 }
 if(v->stage==PLZ_LUV_INTRO||v->stage==PLZ_LUV_RESULT){memset(&v->probe,0,sizeof v->probe);v->phase=PLZ_LU_NONE;if(!start(v,false)){v->result=PLZ_LU_IO;v->stage=PLZ_LUV_RESULT;}}
 else if(v->stage==PLZ_LUV_REVIEW){if(!start(v,true)){v->result=PLZ_LU_IO;v->stage=PLZ_LUV_RESULT;}}
}
static void line(const PlzPaint*p,int y,int size,uint32_t color,const char*s){p->text(p->ctx,(PlzRect){68,y,1144,39},size,color,PLZ_TEXT_LEFT,s);}
static void button(const PlzPaint*p,int x,uint32_t bg,uint32_t fg,const char*s){PlzRect r={x,632,550,48};p->rect(p->ctx,r,12,bg);p->text(p->ctx,r,21,fg,PLZ_TEXT_CENTER,s);}
static const char*dashboard_result(PlzLuResult result){
 switch(result){
 case PLZ_LU_MISSING:return "Required local file not found";
 case PLZ_LU_INVALID:return "Invalid package, manifest or NRO identity";
 case PLZ_LU_IO:return "Local metadata could not be read";
 case PLZ_LU_CHANGED:return "Digest mismatch or package changed";
 default:return "Local metadata unavailable";
 }
}
static void dashboard(const PlzLocalUpdateView*v,const PlzPaint*p,PlzStyle st,const PlzCustomColors*pal){
 uint32_t bg=plz_theme_color(st,pal,PLZ_BG),fg=plz_theme_color(st,pal,PLZ_TEXT),surface=plz_theme_color(st,pal,PLZ_SURFACE),muted=plz_theme_color(st,pal,PLZ_MUTED),accent=plz_theme_color(st,pal,PLZ_ACCENT);
 if(!pal||!pal->mask){bg=0x0b1720;fg=0xf4fcfa;surface=0x152e39;muted=0xb6ccd4;accent=0x7be6bc;}
 fill(p,0,0,1280,720,0,bg);
 symbol(p,ART_CIRCLE_ARROW_UP,68,31,66,accent);
 p->text(p->ctx,(PlzRect){151,30,975,45},34,fg,PLZ_TEXT_LEFT,"Update Center");
 p->text(p->ctx,(PlzRect){151,80,1020,27},19,muted,PLZ_TEXT_LEFT,"Plaza-NX2 / Local package review");
 for(int k=0;k<2;k++)p->rect(p->ctx,(PlzRect){68,125+190*k,1144,174},16,surface);
 p->text(p->ctx,(PlzRect){88,136,1080,34},25,fg,PLZ_TEXT_LEFT,"Installed package on SD");
 p->text(p->ctx,(PlzRect){88,326,1080,34},25,fg,PLZ_TEXT_LEFT,"Local release manifest");
 char b[160];bool settled=v->stage==PLZ_LUV_RESULT;
 bool current=settled&&v->current_result==PLZ_LU_OK;
 bool candidate=settled&&(v->result==PLZ_LU_OK||v->result==PLZ_LU_SAME_VERSION);
 for(int i=0;i<2;i++){
  uint32_t tone=(i?candidate:current)?accent:muted;
  int y=125+190*i;
  fill(p,1106,y+14,78,48,14,shade(surface,tone,33));
  symbol(p,i?ART_DOWNLOAD:ART_DEVICE_SD_CARD,1127,y+20,36,tone);
  fill(p,68,y+22,5,130,2,tone);
 }
 if(current){
  snprintf(b,sizeof b,"Version %s   /   %llu bytes",v->current_image.version,(unsigned long long)v->current_image.size);
  p->text(p->ctx,(PlzRect){88,177,1080,32},23,accent,PLZ_TEXT_LEFT,b);
  p->text(p->ctx,(PlzRect){88,220,1080,25},19,fg,PLZ_TEXT_LEFT,v->current_image.sha256);
 }else{
  p->text(p->ctx,(PlzRect){88,177,1080,32},23,fg,PLZ_TEXT_LEFT,settled?dashboard_result(v->current_result):v->stage==PLZ_LUV_PROBING?"Reading package...":"Not reviewed yet");
  p->text(p->ctx,(PlzRect){88,220,1080,25},19,muted,PLZ_TEXT_LEFT,"Version unknown until local package metadata is read.");
 }
 p->text(p->ctx,(PlzRect){88,258,1080,23},16,muted,PLZ_TEXT_LEFT,"Ordinary Plaza-NX2.nro only; this does not prove the running version.");
 if(candidate){
  snprintf(b,sizeof b,"Manifest matches bytes   /   Version %s   /   %s",v->probe.candidate.version,v->result==PLZ_LU_SAME_VERSION?"Same bytes":"Different bytes");
  p->text(p->ctx,(PlzRect){88,367,1080,30},22,accent,PLZ_TEXT_LEFT,b);
  p->text(p->ctx,(PlzRect){88,405,1080,24},19,fg,PLZ_TEXT_LEFT,v->probe.candidate.sha256);
  snprintf(b,sizeof b,"Commit: %s",v->probe.commit);p->text(p->ctx,(PlzRect){88,441,1080,24},19,muted,PLZ_TEXT_LEFT,b);
 }else{
  p->text(p->ctx,(PlzRect){88,367,1080,30},22,fg,PLZ_TEXT_LEFT,settled?dashboard_result(v->result):v->stage==PLZ_LUV_PROBING?"Checking manifest and digest...":"Not reviewed yet");
  p->text(p->ctx,(PlzRect){88,405,1080,24},19,muted,PLZ_TEXT_LEFT,PLZ_LU_INBOX);
  p->text(p->ctx,(PlzRect){88,441,1080,24},19,muted,PLZ_TEXT_LEFT,"Extracted package + SHA256SUMS.txt + BUILD-COMMIT.txt");
 }
 p->text(p->ctx,(PlzRect){68,506,1144,26},19,fg,PLZ_TEXT_LEFT,"Network release check: unavailable in this read-only app");
 p->text(p->ctx,(PlzRect){68,541,1144,26},19,muted,PLZ_TEXT_LEFT,"A matching digest is not a publisher signature. No downloads or installation.");
 p->text(p->ctx,(PlzRect){68,576,1144,26},19,muted,PLZ_TEXT_LEFT,"Review the official public release page separately if necessary.");
 if(v->stage==PLZ_LUV_PROBING){
  button(p,68,surface,muted,"Background review active");button(p,664,surface,fg,v->cancelled?"Waiting for read to finish":"B  Cancel");
 }else{button(p,68,surface,fg,"A  Refresh local metadata");button(p,664,surface,fg,"B  Back");}
}
void plz_local_update_paint(const PlzLocalUpdateView*v,const PlzPaint*p,PlzStyle st,const PlzCustomColors*pal){
 if(!v||!p||!p->text||!p->rect)return;
 if(v->read_only){dashboard(v,p,st,pal);return;}
 uint32_t bg=plz_theme_color(st,pal,PLZ_BG),fg=plz_theme_color(st,pal,PLZ_TEXT),surface=plz_theme_color(st,pal,PLZ_SURFACE),muted=plz_theme_color(st,pal,PLZ_MUTED);
 p->rect(p->ctx,(PlzRect){0,0,1280,720},0,bg);line(p,38,33,fg,"Updates / Local Plaza package");
 if(v->stage==PLZ_LUV_INTRO){line(p,123,24,fg,"Review an extracted release artifact in this dedicated folder:");line(p,170,23,fg,PLZ_LU_INBOX);line(p,222,21,muted,"Keep SHA256SUMS.txt, BUILD-COMMIT.txt and the nested switch/ folder.");line(p,270,21,muted,"Only the separate Plaza-NX2.nro is eligible. No root hbmenu, system or saves.");line(p,318,21,muted,"Digest and commit identify bytes, not a publisher signature.");line(p,366,21,muted,"Compare the exact SHA-256 with a trusted artifact before approval.");line(p,414,21,fg,"Staging never replaces the running executable.");button(p,68,surface,fg,"A  Review package");button(p,664,surface,fg,"B  Back");}
 else if(v->stage==PLZ_LUV_PROBING||v->stage==PLZ_LUV_STAGING){line(p,170,28,fg,v->stage==PLZ_LUV_PROBING?(v->cancelled?"Cancel requested; waiting for read to finish":"Verifying manifest, NRO, SHA-256 and commit..."):"Staging explicitly approved bytes...");line(p,235,21,muted,"Background worker active. Live executable is not replaced.");if(v->stage==PLZ_LUV_PROBING)button(p,664,surface,fg,"B  Cancel review");}
 else if(v->stage==PLZ_LUV_REVIEW){char b[144];snprintf(b,sizeof b,"Current version %s    %llu bytes    SHA-256",v->probe.current.version,(unsigned long long)v->probe.current.size);line(p,108,23,fg,b);line(p,150,20,fg,v->probe.current.sha256);snprintf(b,sizeof b,"Candidate version %s    %llu bytes    SHA-256",v->probe.candidate.version,(unsigned long long)v->probe.candidate.size);line(p,204,23,fg,b);line(p,245,20,fg,v->probe.candidate.sha256);line(p,299,23,fg,"Source commit");line(p,340,20,fg,v->probe.commit);line(p,399,21,muted,"Check the full candidate hash against a trusted artifact.");line(p,444,21,muted,"A approves these exact bytes for staging only; B cancels without writing.");line(p,489,21,muted,"Offline SD helper is required to apply or roll back.");button(p,68,surface,fg,"A  Approve exact SHA & stage");button(p,664,surface,fg,"B  Cancel");}
 else if(v->stage==PLZ_LUV_RESULT){
 line(p,110,27,fg,v->phase!=PLZ_LU_NONE?plz_lu_phase_name(v->phase):plz_lu_result_name(v->result));
 if(v->phase!=PLZ_LU_NONE){line(p,159,20,fg,v->probe.candidate.sha256);line(p,211,21,fg,"Exit Plaza, power off console, remove SD and connect to computer.");line(p,255,21,muted,"Use tools/plaza_update.py from the source release (Python 3, no admin).");line(p,299,20,muted,"Run status, then apply with the full SHA above and explicit offline approval.");line(p,343,20,muted,"Use rollback for verified previous bytes; recover if live file is missing.");line(p,387,20,muted,"See docs/UPDATES-LOCAL.md for exact commands. No system or save writes.");}
 else {line(p,176,21,muted,"No update has been applied. Do not retry with unknown or changed bytes.");line(p,220,21,muted,"Check the dedicated inbox, matching manifest and trusted artifact digest.");}
 button(p,68,surface,fg,"A  Review again");button(p,664,surface,fg,"B  Back");
 }
}
