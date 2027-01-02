/* SPDX-License-Identifier: ISC */
/* Reuse the exact synthetic recording network for the real native UI entry. */
#define main plz_existing_worker_test_main
#include "test_native.c"
#undef main

int plz_release_diagnostic_main(void);
static PrintConsole console;static const char*test_mode;
static unsigned frames,updates,exit_count,confirm_frame;static bool requested_cancel;
static bool is(const char*s){return !strcmp(test_mode,s);}
PrintConsole*consoleInit(PrintConsole*p){assert(!p&&net_open==0);console.consoleInitialised=!is("console_fail");return &console;}
void consoleExit(PrintConsole*p){assert(p==&console);exit_count++;}
void consoleClear(void){puts("---frame---");}
void consoleUpdate(PrintConsole*p){assert(p==&console&&p->consoleInitialised);updates++;}
void padConfigureInput(unsigned n,unsigned styles){assert(n==1&&styles==HidNpadStyleSet_NpadStandard);}
void padInitializeDefault(PadState*p){p->frame=0;}
void padUpdate(PadState*p){p->frame++;frames=p->frame;}
u64 padGetButtonsDown(PadState*p){
 unsigned f=p->frame;
 if(is("idle")){assert(!net_open);return f==2?HidNpadButton_Plus:0;}
 if(is("decline")){assert(!net_open);return f==1?HidNpadButton_A:f==3?HidNpadButton_B:f==4?HidNpadButton_Plus:0;}
 if(f==1){assert(!net_open);return HidNpadButton_A;}
 if(f==3){assert(!net_open);confirm_frame=f;return HidNpadButton_A;}
 if(is("cancel")||is("cancel_exit")){
  if(atomic_load(&dns_wait)&&!requested_cancel){requested_cancel=true;return is("cancel_exit")?HidNpadButton_Plus:HidNpadButton_B;}
 }
 /* Let the real worker complete/close before exit, without checking its
  * non-atomic counters concurrently. UI progress/teardown are independently
  * asserted by worker tests. */
 if(f==60)return HidNpadButton_Plus;
 return 0;
}
bool appletMainLoop(void){if(is("os_exit")&&atomic_load(&dns_wait))return false;return frames<100;}
int main(int argc,char**argv){
 assert(argc==2);test_mode=argv[1];
 scenario=is("httpfail")?5:is("metadatafail")?6:is("partial")?7:is("certfail")?1:is("verifyfail")?4:is("socketfail")?3:(is("cancel")||is("cancel_exit")||is("os_exit"))?2:0;
 atomic_init(&dns_wait,false);atomic_init(&dns_cancelled,false);atomic_init(&cancels,0);
 int rc=plz_release_diagnostic_main();assert(exit_count==1);
 if(is("console_fail")){assert(rc==1&&!frames&&!net_open&&!updates);return 0;}
 assert(!rc&&updates>0&&net_open==net_close&&ssl_open==ssl_close&&contexts==context_close&&conns==conn_close&&sock_open==sock_close);
 if(is("idle")||is("decline"))assert(!net_open&&!writes&&!confirm_frame);
 else if(is("success")||scenario>=5)assert(confirm_frame==3&&writes==3&&sock_open==3&&net_open==1);
 else if(scenario==1||scenario==4)assert(confirm_frame==3&&!writes&&sock_open==3&&net_open==1);
 else if(scenario==2)assert(confirm_frame==3&&atomic_load(&cancels)>0&&!writes&&!sock_open&&net_open==1);
 else if(scenario==3)assert(confirm_frame==3&&!net_open&&!net_close&&!ssl_open&&!writes);
 printf("DIAGNOSTIC_RECORD mode=%s frames=%u updates=%u sockets=%d writes=%d cancels=%u\n",test_mode,frames,updates,sock_open,writes,atomic_load(&cancels));return 0;
}
