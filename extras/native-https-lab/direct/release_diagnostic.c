/* SPDX-License-Identifier: ISC */
/* Explicit opt-in metadata-only diagnostic, not self-update or loader. */
#include <switch.h>
#include "native_release.h"
#include <stdio.h>
#include <string.h>

#ifndef __SWITCH2__
#error "Build with official Switch 2 libounce (or isolated recording stub)"
#endif

typedef enum {DIAG_IDLE,DIAG_CONSENT,DIAG_WORKING,DIAG_RESULT,DIAG_START_ERROR} DiagState;
typedef struct {DiagState state;bool exit_pending,cancelled;PlzNativeRelease*t;PlzNativeReleaseReport report;PlzUpdateCenter center;} Diagnostic;
static void render(const Diagnostic*d){
 consoleClear();
 puts("Plaza-NX2 | Native HTTPS Metadata Diagnostic");
 puts("Experimental; no install, download, account, or files.");
 puts("Independent app; returns normally to the homebrew loader.\n");
 switch(d->state){
 case DIAG_IDLE:puts("Offline. No requests have been started.\nA Review network request   + Exit");break;
 case DIAG_CONSENT:
  puts("Allow one HTTPS metadata check at api.github.com?\n");
  puts("Only three public GitHub latest-release metadata paths:");
  for(unsigned i=0;i<PLZ_UPDATE_COUNT;i++)printf("  %s\n",plz_update_name((PlzUpdateComponent)i));
  puts("\nGitHub receives your network address as with a normal request.");
  puts("No credentials, local files or installed versions are sent.");
  puts("TLS verification is required; failure does not fall back.\nA Confirm   B Cancel   + Exit");break;
 case DIAG_WORKING:
  puts(d->cancelled?"Cancellation requested; waiting for owned services to stop.":"Approved request in progress.");
  printf("Stage: %s\n",plz_native_release_stage_name(d->report.stage));
  if(d->report.component<PLZ_UPDATE_COUNT)printf("Source: %s\n",plz_update_name((PlzUpdateComponent)d->report.component));
  printf("Attempts finished: %u / %u\n",d->report.completed,PLZ_UPDATE_COUNT);
  puts("No estimated percentage or guaranteed network deadline.");
  puts(d->exit_pending?"Exit requested; retained until worker ends.":"B Cancel   + Cancel & exit");break;
 case DIAG_RESULT:
  if(d->cancelled)puts("Cancelled. Partial results discarded; network ownership released.");
  else{
   puts("Result: metadata check ended; network ownership released.");
   if(d->report.start_failure!=PLZ_NR_IDLE)printf("Startup failed: %s\n",plz_native_release_stage_name(d->report.start_failure));
   for(unsigned i=0;i<PLZ_UPDATE_COUNT;i++){
    const PlzNativeReleaseResult*r=&d->report.result[i];const char*name=plz_update_name((PlzUpdateComponent)i);
    if(r->outcome==PLZ_NR_OK&&d->center.row[i].latest[0])printf("%s: %s (stable tag)\n",name,d->center.row[i].latest);
    else if(r->outcome==PLZ_NR_FAILED)printf("%s: failed at %s\n",name,plz_native_release_stage_name(r->stage));
    else if(r->outcome==PLZ_NR_CANCELLED)printf("%s: cancelled\n",name);
    else printf("%s: not available\n",name);
   }
   puts("\nInstalled versions unknown; no update eligibility is asserted.");
  }
  puts("B Return to offline screen   A Review another check   + Exit");break;
 case DIAG_START_ERROR:puts("Could not start worker; no request authorized beyond this attempt.\nB Return to offline   A Review another check   + Exit");break;
 }
}
static void cancel(Diagnostic*d,bool exit_pending){
 if(d->t){d->cancelled=true;d->exit_pending|=exit_pending;plz_native_release_cancel(d->t);}
}
static bool event(Diagnostic*d,u64 keys){
 if(keys&HidNpadButton_Plus){if(d->t)cancel(d,true);else return true;}
 else if(keys&HidNpadButton_B){if(d->t)cancel(d,false);else d->state=DIAG_IDLE;}
 else if(keys&HidNpadButton_A){
  if(d->state==DIAG_IDLE||d->state==DIAG_RESULT||d->state==DIAG_START_ERROR)d->state=DIAG_CONSENT;
  else if(d->state==DIAG_CONSENT){
   memset(&d->report,0,sizeof d->report);plz_update_init(&d->center);d->exit_pending=d->cancelled=false;
   /* This independent executable has no competing socket user. Only the
    * worker initializes network/SSL, and it owns them until terminal. */
   d->t=plz_native_release_start(true,true);d->state=d->t?DIAG_WORKING:DIAG_START_ERROR;
  }
 }
 return false;
}
static bool progress(Diagnostic*d){
 if(!d->t)return false;
 plz_native_release_report(d->t,&d->report);
 if(!d->report.done)return false;
 /* Terminal publication follows service teardown; then join and free. */
 if(!plz_native_release_tick(d->t,&d->center))return false;
 plz_native_release_free(d->t);d->t=NULL;d->state=DIAG_RESULT;
 return d->exit_pending;
}
int plz_release_diagnostic_main(void){
 Diagnostic d={0};PrintConsole*console=consoleInit(NULL);
 if(!console||!console->consoleInitialised){if(console)consoleExit(console);return 1;}
 PadState pad;padConfigureInput(1,HidNpadStyleSet_NpadStandard);padInitializeDefault(&pad);
 render(&d);consoleUpdate(console);
 while(appletMainLoop()){
  padUpdate(&pad);u64 keys=padGetButtonsDown(&pad);
  DiagState was=d.state;PlzNativeReleaseReport old=d.report;bool old_cancel=d.cancelled,old_exit=d.exit_pending;
  if(event(&d,keys))break;
  if(progress(&d))break;
  if(was!=d.state||old.stage!=d.report.stage||old.component!=d.report.component||old.completed!=d.report.completed||old_cancel!=d.cancelled||old_exit!=d.exit_pending){render(&d);consoleUpdate(console);}
  svcSleepThread(16666667);
 }
 /* If the OS stops the app, request cancellation and retain SDK ownership
  * until the worker joins. The service itself may delay honoring cancel. */
 if(d.t){plz_native_release_cancel(d.t);plz_native_release_free(d.t);}
 consoleExit(console);return 0;
}
#ifndef PLZ_DIAGNOSTIC_RECORDING
int main(void){return plz_release_diagnostic_main();}
#endif
