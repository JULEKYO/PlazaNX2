/* SPDX-License-Identifier: ISC
 * Ordinary documented kaiHEN v1.0.0 homebrew plugin management only.
 * No boot configuration writes, force actions, file migration, or code loading. */
#define _POSIX_C_SOURCE 200809L
#include "plugins_switch2.h"
#include <switch.h>
#ifdef PLZ_HOST_RECORDING
#include <kaihen.h>
#else
#include "../../third_party/kaihen-1.0.0/include/kaihen.h"
#endif
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <errno.h>
#define ROOT_CAP 512u
#define SCAN_LIMIT 512u
#define POLL_NS UINT64_C(100000000)
#define DEADLINE_NS UINT64_C(30000000000)
struct PlzPlugins {
 Thread worker;Mutex lock;bool running,started,timedout,unresolved;
 uint64_t start_ns;char root[ROOT_CAP];PlzPluginSnapshot state;
 bool request_action;PlzPluginRow request_row;PlzPluginAction request_kind;uint64_t request_hen;
};
static uint64_t now_ns(void){return armTicksToNs(armGetSystemTick());}
static int fold(unsigned char c){return c>='A'&&c<='Z'?c+32:c;}
static bool equal_name(const char*a,const char*b){while(*a&&*b)if(fold((unsigned char)*a++)!=fold((unsigned char)*b++))return false;return *a==*b;}
static bool valid_name(const char*s){
 if(!s||!s[0]||s[0]=='.')return false;
 size_t n=0;for(;n<PLZ_PLUGIN_NAME_CAP&&s[n];n++){unsigned char c=(unsigned char)s[n];if(c<32||c==127||c=='/'||c=='\\'||c==':')return false;}
 if(n==PLZ_PLUGIN_NAME_CAP||equal_name(s,"__MACOSX")||equal_name(s,"layeredfs"))return false;
 return true;
}
static bool valid_argument(const char*s){return valid_name(s);}
static int path_stat(const char*p,struct stat*out){
#ifdef __SWITCH__
 return stat(p,out); /* Native SD FAT has no symlinks. */
#else
 return lstat(p,out);
#endif
}
static bool dir_regular(const char*p){struct stat st;return !path_stat(p,&st)&&S_ISDIR(st.st_mode);}
static bool build_path(char*out,size_t cap,const char*root,const char*name,unsigned type){
 int n=type==0?snprintf(out,cap,"%s/%s",root,name):type==1?snprintf(out,cap,"%s/%s/%s.nso",root,name,name):snprintf(out,cap,"%s/%s.nso",root,name);
 return n>0&&(size_t)n<cap;
}
static void installed(const char*root,const char*name,bool*known,bool*conflict){
 *known=false;*conflict=false;if(!valid_argument(name)||!dir_regular(root))return;
 char dir[ROOT_CAP+PLZ_PLUGIN_NAME_CAP],file[ROOT_CAP+2*PLZ_PLUGIN_NAME_CAP+8],loose[ROOT_CAP+PLZ_PLUGIN_NAME_CAP+8];struct stat st;
 if(!build_path(dir,sizeof dir,root,name,0)||!build_path(file,sizeof file,root,name,1)||!build_path(loose,sizeof loose,root,name,2))return;
 *known=dir_regular(dir)&&!path_stat(file,&st)&&S_ISREG(st.st_mode)&&st.st_size>0;
 /* HEN's start/restart may otherwise move a loose replacement into the folder.
    Never trigger this implicit replacement via a Plaza action. */
 if(!path_stat(loose,&st)||errno!=ENOENT)*conflict=true;
}
static ptrdiff_t find(const PlzPluginSnapshot*s,const char*name){for(size_t i=0;i<s->count;i++)if(equal_name(s->rows[i].name,name))return(ptrdiff_t)i;return -1;}
static PlzPluginRow*add(PlzPluginSnapshot*s,const char*name){
 ptrdiff_t i=find(s,name);if(i>=0)return&s->rows[i];
 if(s->count>=PLZ_PLUGIN_LIMIT)return NULL;
 PlzPluginRow*r=&s->rows[s->count++];memset(r,0,sizeof*r);memcpy(r->name,name,strlen(name)+1);return r;
}
static bool process(Service*h,PlzPluginRow*r,Result*code){
 HenPluginName name={0};memcpy(name.name,r->name,strlen(r->name)+1);HenPluginProcess p={0};
 *code=henGetPluginProcess(h,&name,&p);r->state=PLZ_PLUGIN_UNKNOWN;r->process_id=0;
 if(R_FAILED(*code))return false;
 switch(p.state){
 case HenPluginState_Stopped:if(p.process_id)return false;r->state=PLZ_PLUGIN_STOPPED;break;
 case HenPluginState_Running:if(!p.process_id)return false;r->state=PLZ_PLUGIN_RUNNING;r->process_id=p.process_id;break;
 case HenPluginState_Closing:if(!p.process_id)return false;r->state=PLZ_PLUGIN_CLOSING;r->process_id=p.process_id;break;
 case HenPluginState_Unknown:if(p.process_id)return false;break;
 default:return false;
 }
 return true;
}
static bool scan_disk(PlzPlugins*m,PlzPluginSnapshot*s){
 if(!dir_regular(m->root))return false;
 DIR*d=opendir(m->root);if(!d)return false;size_t seen=0;bool complete=true;
 for(;;){
  errno=0;struct dirent*e=readdir(d);if(!e){if(errno)complete=false;break;}
  if(++seen>SCAN_LIMIT){complete=false;break;}
  if(!valid_argument(e->d_name))continue;
  bool known=false,conflict=false;installed(m->root,e->d_name,&known,&conflict);
  if(!known)continue;
  PlzPluginRow*r=add(s,e->d_name);if(!r){complete=false;break;}r->installed=true;r->install_conflict=conflict;
 }
 if(closedir(d))complete=false;
 return complete;
}
static bool supported(Service*h,uint64_t*pid,Result*result){
 Service ro={0};HenStatus info={0};
 *result=kaihenGetRoSession(&ro);
 if(R_SUCCEEDED(*result))*result=kaihenOpenHomebrewSession(&ro,h);
 if(R_SUCCEEDED(*result))*result=henGetStatus(h,&info);
 if(R_FAILED(*result)||info.protocol_version!=HEN_PROTOCOL_VERSION||!info.process_id||R_FAILED(info.initialization_result)){
  if(R_SUCCEEDED(*result))*result=R_FAILED(info.initialization_result)?info.initialization_result:KAIHEN_RESULT_UNKNOWN_COMMAND;
  return false;
 }
 *pid=info.process_id;return true;
}
static bool action_idle(Service*h,Result*code){
 HenPluginActionStatus s={0};*code=henGetPluginActionStatus(h,&s);
 return R_SUCCEEDED(*code)&&(s.phase==HenPluginActionPhase_None||s.phase==HenPluginActionPhase_Finished);
}
static bool legal(PlzPluginRow r,PlzPluginAction a){
 if(a==PLZ_PLUGIN_STOP)return r.state==PLZ_PLUGIN_RUNNING&&r.process_id!=0;
 if(a==PLZ_PLUGIN_START)return r.state==PLZ_PLUGIN_STOPPED&&r.installed&&!r.install_conflict;
 if(a==PLZ_PLUGIN_RESTART)return r.state==PLZ_PLUGIN_RUNNING&&r.process_id&&r.installed&&!r.install_conflict;
 return false;
}
bool plz_plugins_action_allowed(const PlzPluginSnapshot*s,const char*name,PlzPluginAction a){
 if(!s||!valid_argument(name)||s->busy||!s->verified||!s->hen_pid||!s->complete_list||s->status!=PLZ_PLUGINS_READY)return false;
 ptrdiff_t i=find(s,name);return i>=0&&legal(s->rows[i],a);
}
static void publish(PlzPlugins*m,const PlzPluginSnapshot*s){
 mutexLock(&m->lock);
 if(!m->timedout){m->state=*s;m->state.busy=false;}
 else{m->state.busy=false;m->state.verified=false;m->state.complete_list=false;}
 m->state.action_unresolved=m->unresolved;m->running=false;
 mutexUnlock(&m->lock);
}
static void unresolved(PlzPlugins*m,bool value){
 mutexLock(&m->lock);m->unresolved=value;m->state.action_unresolved=value;mutexUnlock(&m->lock);
}
static void progress(PlzPlugins*m,const HenPluginActionStatus*s,bool accepted){
 mutexLock(&m->lock);
 if(!m->timedout){m->state.phase=s->phase;m->state.stage=s->stage;m->state.outcome=s->outcome;m->state.result=s->result;m->state.action_accepted=accepted;}
 mutexUnlock(&m->lock);
}
static bool expired(PlzPlugins*m){mutexLock(&m->lock);bool yes=m->timedout;mutexUnlock(&m->lock);return yes||now_ns()-m->start_ns>=DEADLINE_NS;}
static void worker(void*arg){
 PlzPlugins*m=arg;PlzPluginSnapshot s={0};Service h={0};Result rc=0;
 mutexLock(&m->lock);s.generation=m->state.generation;bool do_action=m->request_action;PlzPluginRow requested=m->request_row;PlzPluginAction a=m->request_kind;uint64_t prior_hen=m->request_hen;mutexUnlock(&m->lock);
 s.status=PLZ_PLUGINS_UNAVAILABLE;s.action=a;if(do_action)memcpy(s.target,requested.name,sizeof s.target);
 if(!supported(&h,&s.hen_pid,&rc)){s.result=rc;goto done;}
 if(expired(m)){s.status=PLZ_PLUGINS_TIMEOUT;goto done;}
 if(do_action){
  if(s.hen_pid!=prior_hen){s.status=PLZ_PLUGINS_STALE;goto done;}
  PlzPluginRow r=requested;installed(m->root,r.name,&r.installed,&r.install_conflict);
  if(!process(&h,&r,&rc)){s.status=PLZ_PLUGINS_DENIED;s.result=rc;goto done;}
  if(r.state!=requested.state||r.process_id!=requested.process_id||!legal(r,a)){s.status=PLZ_PLUGINS_STALE;goto done;}
  if(!action_idle(&h,&rc)){s.status=PLZ_PLUGINS_DENIED;s.result=R_FAILED(rc)?rc:KAIHEN_RESULT_PLUGIN_BUSY;goto done;}
  if(expired(m)){s.status=PLZ_PLUGINS_TIMEOUT;goto done;}
  HenPluginName name={0};memcpy(name.name,r.name,strlen(r.name)+1);
  HenPluginAction actual=a==PLZ_PLUGIN_START?HenPluginAction_Start:a==PLZ_PLUGIN_STOP?HenPluginAction_Stop:HenPluginAction_Restart;
  unresolved(m,true);
  rc=henRunPluginAction(&h,&name,actual);
  if(R_FAILED(rc)){s.status=PLZ_PLUGINS_DENIED;s.result=rc;
   /* Known service-level refusal is terminal; an arbitrary transport failure
      could have happened after dispatch, so require a fresh idle check. */
   if(R_VALUE(rc)==KAIHEN_RESULT_PLUGIN_BUSY||R_VALUE(rc)==KAIHEN_RESULT_UNKNOWN_COMMAND||
      R_VALUE(rc)==KAIHEN_RESULT_PLUGIN_UNKNOWN||R_VALUE(rc)==MAKERESULT(Module_Libnx,LibnxError_NotFound))unresolved(m,false);
   goto done;}
  s.action_accepted=true;HenPluginActionStatus info={0};progress(m,&info,true);
  for(;;){
   if(expired(m)){s.status=PLZ_PLUGINS_TIMEOUT;goto done;}
   rc=henGetPluginActionStatus(&h,&info);
   if(R_FAILED(rc)){s.status=PLZ_PLUGINS_FAILED;s.result=rc;goto done;}
   s.phase=info.phase;s.stage=info.stage;s.outcome=info.outcome;s.result=info.result;progress(m,&info,true);
   if(info.phase==HenPluginActionPhase_Finished){unresolved(m,false);break;}
   if(info.phase!=HenPluginActionPhase_Waiting&&info.phase!=HenPluginActionPhase_Running){s.status=PLZ_PLUGINS_FAILED;goto done;}
   svcSleepThread(POLL_NS);
  }
  /* Service status identifies only the last global action. Verify named
     process independently rather than treating acceptance as success. */
  if(!process(&h,&r,&rc)){s.status=PLZ_PLUGINS_FAILED;s.result=rc;goto done;}
  s.rows[0]=r;s.count=1;s.verified=true;
  if(R_FAILED(info.result)){s.status=PLZ_PLUGINS_FAILED;goto done;}
  bool expected=a==PLZ_PLUGIN_STOP?r.state==PLZ_PLUGIN_STOPPED&&info.outcome==HenPluginOutcome_Stopped:
    r.state==PLZ_PLUGIN_RUNNING&&r.process_id&&r.process_id==info.process_id&&(a!=PLZ_PLUGIN_RESTART||r.process_id!=requested.process_id);
  if(!expected){s.status=PLZ_PLUGINS_WARNING;goto done;}
  s.status=(a==PLZ_PLUGIN_STOP||info.outcome==HenPluginOutcome_Running||info.outcome==HenPluginOutcome_Published)?PLZ_PLUGINS_COMPLETE:PLZ_PLUGINS_WARNING;
  goto done;
 }
 bool disk=scan_disk(m,&s),running_complete=false,queries=true;
 for(unsigned i=0;i<PLZ_PLUGIN_LIMIT+1u;i++){
  if(expired(m)){s.status=PLZ_PLUGINS_TIMEOUT;goto done;}
  HenPluginName name={0};rc=henGetRunningPluginName(&h,i,&name);
  if(R_FAILED(rc)){running_complete=R_VALUE(rc)==MAKERESULT(Module_Libnx,LibnxError_NotFound);if(!running_complete)s.result=rc;break;}
  if(!valid_name(name.name)){queries=false;continue;}
  PlzPluginRow*r=add(&s,name.name);if(!r){queries=false;break;}
  installed(m->root,r->name,&r->installed,&r->install_conflict);
 }
 for(size_t i=0;i<s.count;i++){if(expired(m)){s.status=PLZ_PLUGINS_TIMEOUT;goto done;}if(!process(&h,&s.rows[i],&rc)){queries=false;s.result=rc;}}
 s.verified=true;s.complete_list=disk&&running_complete&&queries;
 if(!action_idle(&h,&rc)){s.complete_list=false;s.result=R_FAILED(rc)?rc:KAIHEN_RESULT_PLUGIN_BUSY;if(R_SUCCEEDED(rc))unresolved(m,true);}else unresolved(m,false);
 s.status=s.complete_list?PLZ_PLUGINS_READY:PLZ_PLUGINS_PARTIAL;
done:
 if(serviceIsActive(&h))serviceClose(&h);
 publish(m,&s);
}
PlzPlugins*plz_plugins_new(const char*root){
 if(!root||!*root||strlen(root)>=ROOT_CAP)return NULL;
#ifdef __SWITCH__
 if(strcmp(root,"sdmc:/kaihen/plugins"))return NULL;
#endif
 PlzPlugins*m=calloc(1,sizeof*m);if(!m)return NULL;strcpy(m->root,root);mutexInit(&m->lock);return m;
}
static bool reap(PlzPlugins*m){
 if(!m)return false;
 mutexLock(&m->lock);bool running=m->running,started=m->started;mutexUnlock(&m->lock);if(running)return false;
 if(started){if(R_FAILED(threadWaitForExit(&m->worker))||R_FAILED(threadClose(&m->worker)))return false;m->started=false;}
 return true;
}
static bool begin(PlzPlugins*m,bool action,PlzPluginRow row,PlzPluginAction a,uint64_t hen){
 if(!m||!reap(m))return false;
 mutexLock(&m->lock);uint64_t generation=m->state.generation+1;if(!generation)generation=1;
 m->state=(PlzPluginSnapshot){.status=PLZ_PLUGINS_WORKING,.busy=true,.generation=generation,.action=a,.action_unresolved=m->unresolved};
 m->request_action=action;m->request_row=row;m->request_kind=a;m->request_hen=hen;m->timedout=false;m->start_ns=now_ns();m->running=true;
 if(action)memcpy(m->state.target,row.name,sizeof m->state.target);
 mutexUnlock(&m->lock);
 Result rc=threadCreate(&m->worker,worker,m,NULL,0x20000,0x2d,-2);
 if(R_SUCCEEDED(rc)){rc=threadStart(&m->worker);if(R_SUCCEEDED(rc)){m->started=true;return true;}threadClose(&m->worker);}
 mutexLock(&m->lock);m->running=false;m->state.status=PLZ_PLUGINS_UNAVAILABLE;m->state.result=rc;m->state.busy=false;mutexUnlock(&m->lock);return false;
}
bool plz_plugins_refresh(PlzPlugins*m){return begin(m,false,(PlzPluginRow){0},0,0);}
bool plz_plugins_action(PlzPlugins*m,uint64_t generation,const char*name,PlzPluginAction a,bool confirmed){
 if(!m||!confirmed||!valid_argument(name))return false;
 PlzPluginRow row={0};uint64_t hen=0;mutexLock(&m->lock);
 bool ok=m->state.generation==generation&&plz_plugins_action_allowed(&m->state,name,a);
 if(ok){row=m->state.rows[find(&m->state,name)];hen=m->state.hen_pid;}mutexUnlock(&m->lock);
 return ok&&begin(m,true,row,a,hen);
}
bool plz_plugins_poll(PlzPlugins*m,PlzPluginSnapshot*out){
 if(!m||!out)return false;
 mutexLock(&m->lock);
 if(m->running&&!m->timedout&&now_ns()-m->start_ns>=DEADLINE_NS){m->timedout=true;m->state.status=PLZ_PLUGINS_TIMEOUT;m->state.verified=false;m->state.complete_list=false;}
 *out=m->state;out->busy=m->running;mutexUnlock(&m->lock);return true;
}
bool plz_plugins_invalidate(PlzPlugins*m){
 if(!m||!reap(m))return false;
 mutexLock(&m->lock);if(m->unresolved){mutexUnlock(&m->lock);return false;}uint64_t gen=m->state.generation+1;m->state=(PlzPluginSnapshot){.generation=gen?gen:1};mutexUnlock(&m->lock);return true;
}
bool plz_plugins_close(PlzPlugins*m){if(!m)return true;if(!reap(m))return false;free(m);return true;}
