/* SPDX-License-Identifier: ISC
 * Adapter for the documented kaiHEN 1.0.0 homebrew API. The service owns the
 * reload, not Plaza. See ouncebrew/kaihen libkaihen/include/kaihen.h (1.0.0).
 */
#include "hot_reload_switch2.h"
#include <switch.h>
#ifdef PLZ_HOST_RECORDING
#include <kaihen.h> /* host test double */
#else
/* Official v1.0.0 header-only API: SDK package still ships pre-reload header. */
#include "../../third_party/kaihen-1.0.0/include/kaihen.h"
#endif
#include <stdlib.h>
#include <string.h>
#define BEGIN_NS UINT64_C(15000000000)
#define DEADLINE_NS UINT64_C(120000000000)
#define POLL_NS 50000000
struct PlzHotReload {
 Thread worker;Mutex mutex;bool started,home_held,sleep_held,timedout;
 uint64_t start_ns;PlzHotReloadStatus status;
};
static uint64_t now_ns(void){return armTicksToNs(armGetSystemTick());}
static void report(PlzHotReload*r,PlzHotReloadState state,const HenReloadStatus*s,Result rc,bool new_hen){
 mutexLock(&r->mutex);
 if(r->status.state==PLZ_HOT_RUNNING){
  r->status.state=state;r->status.stage=s?s->stage:0;r->status.result=s?s->result:rc;
  r->status.plugins_started=s?s->plugins_started:0;r->status.plugins_failed=s?s->plugins_failed:0;r->status.new_hen=new_hen;
 }
 mutexUnlock(&r->mutex);
}
static void run(void*arg){
 PlzHotReload*r=arg;Service ro={0},old={0},next={0};HenStatus info={0};
 Result rc=kaihenGetRoSession(&ro);
 if(R_SUCCEEDED(rc))rc=kaihenOpenHomebrewSession(&ro,&old);
 if(R_SUCCEEDED(rc))rc=henGetStatus(&old,&info);
 if(R_FAILED(rc)||info.protocol_version<15||R_FAILED(info.initialization_result)){
  if(serviceIsActive(&old))serviceClose(&old);
  report(r,PLZ_HOT_UNAVAILABLE,NULL,R_FAILED(rc)?rc:info.initialization_result,false);return;
 }
 rc=henReloadFromApplication(&old,&next);
 if(R_FAILED(rc)){serviceClose(&old);report(r,PLZ_HOT_SAFE_FAILURE,NULL,rc,false);return;}
 uint64_t begin=now_ns();HenReloadStatus status={0};
 /* The old session stays open until handover. Cancel only while waiting,
    and only when HEN itself accepts cancellation. Never use RO afterwards. */
 for(;;){
  rc=henGetReloadStatus(&old,&status);
  if(R_FAILED(rc))break;
  if(status.phase==HenReloadPhase_None||status.phase==HenReloadPhase_Failed){
   svcCloseHandle(next.session);serviceClose(&old);report(r,PLZ_HOT_SAFE_FAILURE,&status,0,false);return;
  }
  if(status.phase==HenReloadPhase_Waiting&&now_ns()-begin>BEGIN_NS&&R_SUCCEEDED(henCancelReload(&old))){
   /* Cancellation is asynchronous: still wait for a terminal old-HEN result. */
   begin=now_ns();
  }
  report(r,PLZ_HOT_RUNNING,&status,0,false);svcSleepThread(POLL_NS);
 }
 /* Old sessions may have disappeared. Do not retry the reload, nor call RO
    or any stale service. Ask only the new HEN session for its final status. */
 svcCloseHandle(old.session);
 memset(&status,0,sizeof status);
 do{
  rc=henGetReloadStatus(&next,&status);
  if(R_FAILED(rc))break;
  if(status.phase==HenReloadPhase_Finished||status.phase==HenReloadPhase_Failed)break;
  report(r,PLZ_HOT_RUNNING,&status,0,true);svcSleepThread(POLL_NS);
 }while(true);
 svcCloseHandle(next.session);
 if(R_FAILED(rc))report(r,PLZ_HOT_RESTART_REQUIRED,NULL,rc,true);
 else if(status.phase!=HenReloadPhase_Finished||status.stage==HenReloadStage_ReplaceRo||R_FAILED(status.result))report(r,PLZ_HOT_RESTART_REQUIRED,&status,0,true);
 else report(r,PLZ_HOT_COMPLETE,&status,0,true);
}
PlzHotReload*plz_hot_reload_start(void){
 PlzHotReload*r=calloc(1,sizeof *r);if(!r)return NULL;
 mutexInit(&r->mutex);r->status.state=PLZ_HOT_RUNNING;r->start_ns=now_ns();
 r->home_held=R_SUCCEEDED(appletBeginBlockingHomeButtonShortAndLongPressed(0));
 r->sleep_held=R_SUCCEEDED(appletSetAutoSleepDisabled(true));
 Result rc=threadCreate(&r->worker,run,r,NULL,0x20000,0x2c,-2);
 if(R_SUCCEEDED(rc)){rc=threadStart(&r->worker);if(R_SUCCEEDED(rc)){r->started=true;return r;}threadClose(&r->worker);}
 r->status.state=PLZ_HOT_SAFE_FAILURE;r->status.result=rc;
 return r;
}
PlzHotReloadStatus plz_hot_reload_poll(PlzHotReload*r){
 if(!r)return (PlzHotReloadStatus){.state=PLZ_HOT_IDLE};
 mutexLock(&r->mutex);
 if(r->status.state==PLZ_HOT_RUNNING&&now_ns()-r->start_ns>DEADLINE_NS){
  r->timedout=true;r->status.state=PLZ_HOT_RESTART_REQUIRED;
 }
 PlzHotReloadStatus s=r->status;mutexUnlock(&r->mutex);return s;
}
bool plz_hot_reload_must_exit(PlzHotReloadStatus s){return s.state==PLZ_HOT_COMPLETE||s.state==PLZ_HOT_RESTART_REQUIRED||s.state==PLZ_HOT_RUNNING;}
void plz_hot_reload_close(PlzHotReload*r){
 if(!r)return;
 PlzHotReloadStatus s=plz_hot_reload_poll(r);
 if(r->home_held){appletEndBlockingHomeButtonShortAndLongPressed();r->home_held=false;}
 if(r->sleep_held){appletSetAutoSleepDisabled(false);r->sleep_held=false;}
 if(r->started&&(s.state==PLZ_HOT_RUNNING||r->timedout))return; /* only process exit is safe */
 if(r->started){threadWaitForExit(&r->worker);threadClose(&r->worker);}
 free(r);
}
