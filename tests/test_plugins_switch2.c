/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "plugins_switch2.h"
#include <kaihen.h>
#include <assert.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <time.h>
static atomic_uint_fast64_t ticks;
static unsigned opened,closed,requests,request_action,polls;
static uint64_t hen_pid=111,plugin_pid=0;
static bool deny,unavailable,busy,timeout,unsupported,partial,warning;
static char selected[64];
static HenPluginActionStatus action_state;
static void wait_short(void){struct timespec t={0,1000000};nanosleep(&t,NULL);}
bool serviceIsActive(Service*s){return s&&s->session!=0;}
void serviceClose(Service*s){assert(s->session==2);s->session=0;closed++;}
void mutexInit(Mutex*m){assert(!pthread_mutex_init(m,NULL));}
void mutexLock(Mutex*m){assert(!pthread_mutex_lock(m));}
void mutexUnlock(Mutex*m){assert(!pthread_mutex_unlock(m));}
u64 armGetSystemTick(void){return atomic_load(&ticks);}
u64 armTicksToNs(u64 t){return t;}
void svcSleepThread(int64_t ns){(void)ns;atomic_fetch_add(&ticks,timeout?UINT64_C(10000000000):UINT64_C(100000000));wait_short();}
Result threadCreate(Thread*t,void(*fn)(void*),void*ctx,void*stack,size_t bytes,int prio,int core){assert(!stack&&bytes==0x20000&&prio==0x2d&&core==-2);t->fn=fn;t->ctx=ctx;return 0;}
static void*entry(void*arg){Thread*t=arg;t->fn(t->ctx);return NULL;}
Result threadStart(Thread*t){return (Result)pthread_create(&t->id,NULL,entry,t);}
Result threadWaitForExit(Thread*t){return (Result)pthread_join(t->id,NULL);}
Result threadClose(Thread*t){(void)t;return 0;}
Result kaihenGetRoSession(Service*s){if(unavailable)return 7;s->session=1;return 0;}
Result kaihenOpenHomebrewSession(Service*ro,Service*h){assert(ro->session==1);h->session=2;opened++;return 0;}
Result henGetStatus(Service*h,HenStatus*s){assert(h->session==2);*s=(HenStatus){hen_pid,unsupported?14:15,0};return 0;}
Result henGetRunningPluginName(Service*h,u32 i,HenPluginName*n){assert(h->session==2);if(partial)return 88;if(plugin_pid&&i==0){strcpy(n->name,"known");return 0;}return MAKERESULT(Module_Libnx,LibnxError_NotFound);}
Result henGetPluginProcess(Service*h,const HenPluginName*n,HenPluginProcess*p){assert(h->session==2);*p=(HenPluginProcess){0};if(!strcmp(n->name,"known")&&plugin_pid)*p=(HenPluginProcess){plugin_pid,HenPluginState_Running,0};return 0;}
Result henRunPluginAction(Service*h,const HenPluginName*n,HenPluginAction a){
 assert(h->session==2&&(a==HenPluginAction_Start||a==HenPluginAction_Stop||a==HenPluginAction_Restart));
 requests++;request_action=a;strcpy(selected,n->name);if(deny)return 9;
 action_state=(HenPluginActionStatus){.phase=HenPluginActionPhase_Waiting};polls=0;return 0;
}
Result henGetPluginActionStatus(Service*h,HenPluginActionStatus*s){
 assert(h->session==2);if(busy){*s=(HenPluginActionStatus){.phase=HenPluginActionPhase_Running};return 0;}
 if(action_state.phase==HenPluginActionPhase_Waiting||action_state.phase==HenPluginActionPhase_Running){
  if(timeout){*s=action_state;return 0;}
  if(++polls>=2){if(request_action==HenPluginAction_Stop)plugin_pid=0;else plugin_pid=plugin_pid?plugin_pid+1:500;
   action_state=(HenPluginActionStatus){HenPluginActionPhase_Finished,9,0,request_action==HenPluginAction_Stop?HenPluginOutcome_Stopped:warning?HenPluginOutcome_NotReady:HenPluginOutcome_Running,plugin_pid};
  }else action_state.phase=HenPluginActionPhase_Running;
 }
 *s=action_state;return 0;
}
static PlzPluginSnapshot await(PlzPlugins*m){
 PlzPluginSnapshot s;for(unsigned i=0;i<2000;i++){assert(plz_plugins_poll(m,&s));if(!s.busy)return s;wait_short();}assert(0);return s;
}
static void touch(const char*p){FILE*f=fopen(p,"wb");assert(f&&fputs("fixture",f)>=0&&!fclose(f));}
static void ready(PlzPlugins*m,PlzPluginSnapshot*s){assert(plz_plugins_refresh(m));*s=await(m);assert(s->status==PLZ_PLUGINS_READY&&s->verified&&s->complete_list&&s->count==1&&!strcmp(s->rows[0].name,"known"));}
int main(void){
 char root[]="/tmp/plz-plugins-XXXXXX";assert(mkdtemp(root));char dir[256],file[256],loose[256],bad[256];
 snprintf(dir,sizeof dir,"%s/known",root);assert(!mkdir(dir,0700));snprintf(file,sizeof file,"%s/known/known.nso",root);touch(file);snprintf(loose,sizeof loose,"%s/known.nso",root);
 snprintf(bad,sizeof bad,"%s/evil",root);assert(!symlink(dir,bad));
 PlzPlugins*m=plz_plugins_new(root);assert(m);PlzPluginSnapshot s;
 ready(m,&s);assert(s.rows[0].installed&&s.rows[0].state==PLZ_PLUGIN_STOPPED);
 assert(!plz_plugins_action(m,s.generation,"known",PLZ_PLUGIN_START,false));
 assert(!plz_plugins_action(m,s.generation,"known",(PlzPluginAction)4,true));
 assert(!plz_plugins_action(m,s.generation,"../known",PLZ_PLUGIN_START,true)&&!requests);
 assert(plz_plugins_action(m,s.generation,"known",PLZ_PLUGIN_START,true));s=await(m);assert(s.status==PLZ_PLUGINS_COMPLETE&&s.action_accepted&&plugin_pid==500&&requests==1&&!strcmp(selected,"known"));
 ready(m,&s);assert(s.rows[0].state==PLZ_PLUGIN_RUNNING&&s.rows[0].process_id==500);
 assert(plz_plugins_action(m,s.generation,"known",PLZ_PLUGIN_RESTART,true));s=await(m);assert(s.status==PLZ_PLUGINS_COMPLETE&&plugin_pid==501&&requests==2);
 ready(m,&s);assert(plz_plugins_action(m,s.generation,"known",PLZ_PLUGIN_STOP,true));s=await(m);assert(s.status==PLZ_PLUGINS_COMPLETE&&plugin_pid==0&&requests==3);
 ready(m,&s);hen_pid++;
 assert(plz_plugins_action(m,s.generation,"known",PLZ_PLUGIN_START,true));s=await(m);assert(s.status==PLZ_PLUGINS_STALE&&requests==3);
 ready(m,&s);touch(loose);assert(plz_plugins_action(m,s.generation,"known",PLZ_PLUGIN_START,true));s=await(m);assert(s.status==PLZ_PLUGINS_STALE&&requests==3);assert(!unlink(loose));
 ready(m,&s);assert(!unlink(file));assert(plz_plugins_action(m,s.generation,"known",PLZ_PLUGIN_START,true));s=await(m);assert(s.status==PLZ_PLUGINS_STALE&&requests==3);touch(file);
 ready(m,&s);deny=true;assert(plz_plugins_action(m,s.generation,"known",PLZ_PLUGIN_START,true));s=await(m);assert(s.status==PLZ_PLUGINS_DENIED&&!s.action_accepted&&requests==4);deny=false;
 busy=true;assert(plz_plugins_refresh(m));s=await(m);assert(s.status==PLZ_PLUGINS_PARTIAL&&s.action_unresolved&&!plz_plugins_action_allowed(&s,"known",PLZ_PLUGIN_START)&&!plz_plugins_invalidate(m));busy=false;
 partial=true;assert(plz_plugins_refresh(m));s=await(m);assert(s.status==PLZ_PLUGINS_PARTIAL&&!s.complete_list);partial=false;
 unavailable=true;assert(plz_plugins_refresh(m));s=await(m);assert(s.status==PLZ_PLUGINS_UNAVAILABLE&&!s.verified);unavailable=false;
 unsupported=true;assert(plz_plugins_refresh(m));s=await(m);assert(s.status==PLZ_PLUGINS_UNAVAILABLE&&!s.verified);unsupported=false;
 ready(m,&s);warning=true;assert(plz_plugins_action(m,s.generation,"known",PLZ_PLUGIN_START,true));s=await(m);assert(s.status==PLZ_PLUGINS_WARNING&&s.action_accepted&&plugin_pid==500);warning=false;
 ready(m,&s);timeout=true;assert(plz_plugins_action(m,s.generation,"known",PLZ_PLUGIN_RESTART,true));s=await(m);assert(s.status==PLZ_PLUGINS_TIMEOUT&&!s.complete_list&&requests==6);timeout=false;
 assert(!plz_plugins_invalidate(m));action_state=(HenPluginActionStatus){0};ready(m,&s);assert(!s.action_unresolved);assert(plz_plugins_invalidate(m));assert(plz_plugins_poll(m,&s)&&s.status==PLZ_PLUGINS_IDLE&&!s.verified);
 assert(plz_plugins_close(m));assert(opened==closed);
 assert(!unlink(bad)&&!unlink(file)&&!rmdir(dir)&&!rmdir(root));
 printf("PASS plugin adapter: %u exact non-force requests, %u owned sessions closed, stale HEN/install/denial/busy/partial/timeout/warning gates\n",requests,closed);
}
