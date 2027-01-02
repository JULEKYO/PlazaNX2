/* SPDX-License-Identifier: ISC
 * Optional local ROM catalog UI. A low-priority worker exclusively owns
 * scanning and checksum I/O. Only immutable completed snapshots cross lock.
 */
#include "rom_screen_switch2.h"
#include <switch.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define ROOT_CAP 1024
#define ROM_CAP 4096
#define PLAN_COUNT 16
#define KEY_COLS 8
#define KEY_COUNT 48
typedef struct{
    Thread thread;Mutex lock;bool stop,refresh,plan_pending,plan_ready,prefs_ready,save_pending,save_ready;
    uint64_t generation,job_token,finished_token;
    char root[ROOT_CAP],config[ROOT_CAP];bool writable;
    PlzRomCatalog*published;
    PlzRomPreferences*initial,*save;
    PlzRomPrefResult load_result,save_result;
    PlzRomScanState state;PlzRomStats stats;
    PlzRomEntry job;char backend[48],path[PLZ_ROM_NEXT_CAP];
    PlzRomPlanResult result;PlzRomLaunchPlan plan;
} Worker;
typedef enum {SCREEN_LIST,SCREEN_PICKER,SCREEN_KEYBOARD,SCREEN_CONFIRM,SCREEN_VERIFY,SCREEN_PIN_MISSING} ScreenStage;
typedef enum {VERIFY_LINK,VERIFY_LAUNCH} VerifyKind;
struct PlzRomScreen{
    Worker*worker;PlzRomCatalog*catalog;PlzRomPreferences*prefs;PlzRomView*view;
    bool writable,prefs_loaded,search_keys,pins_dirty,change_pending;
    PlzRomScanState scan_state;
    PlzRomEntry changed;char pending_id[PLZ_ROM_ID_CAP];
    ScreenStage stage;VerifyKind verify;uint64_t token;
    PlzRomEntry selected;
    const PlzRomBackend*options[PLAN_COUNT];size_t option_count,option;
    unsigned location,key;
    char path[PLZ_ROM_NEXT_CAP],keyboard[PLZ_ROM_NEXT_CAP],notice[160];
};
static void publish(Worker*w,PlzRomCatalog*c,PlzRomScanState state,PlzRomStats stats){
    mutexLock(&w->lock);PlzRomCatalog*retired=w->published;w->published=c;w->state=state;w->stats=stats;mutexUnlock(&w->lock);
    plz_rom_catalog_free(retired);
}
typedef struct{Worker*w;uint64_t token;} PlanCancel;
static bool plan_cancelled(void*arg){PlanCancel*p=arg;mutexLock(&p->w->lock);bool stop=p->w->stop||p->w->job_token!=p->token;mutexUnlock(&p->w->lock);return stop;}
static void worker_main(void*arg){
    Worker*w=arg;PlzRomPreferences*p=plz_rom_preferences_new();PlzRomPrefResult loaded=p?(w->writable?plz_rom_preferences_load(p,w->config):PLZ_ROM_PREF_MISSING):PLZ_ROM_PREF_MEMORY;
    mutexLock(&w->lock);w->initial=p;w->load_result=loaded;w->prefs_ready=true;mutexUnlock(&w->lock);
    PlzRomCatalog*scan=NULL;uint64_t gen=0;bool full=false;
    for(;;){
        mutexLock(&w->lock);bool stop=w->stop,refresh=w->refresh,plan=w->plan_pending;uint64_t generation=w->generation,token=w->job_token;
        PlzRomEntry entry=w->job;char backend[48],path[PLZ_ROM_NEXT_CAP];memcpy(backend,w->backend,sizeof backend);memcpy(path,w->path,sizeof path);
        PlzRomPreferences*save=w->save;w->save=NULL;w->save_pending=false;
        if(refresh)w->refresh=false;
        if(plan)w->plan_pending=false;
        mutexUnlock(&w->lock);
        
        if(save){PlzRomPrefResult result=w->writable?plz_rom_preferences_save(save,w->config):PLZ_ROM_PREF_IO;plz_rom_preferences_free(save);mutexLock(&w->lock);w->save_result=result;w->save_ready=true;mutexUnlock(&w->lock);}
        if(stop)break;
        if(plan){PlzRomLaunchPlan result_plan;PlanCancel cancel={w,token};PlzRomPlanResult result=plz_rom_launch_plan_cancelable(w->root,&entry,backend,path,&result_plan,plan_cancelled,&cancel);
            mutexLock(&w->lock);w->result=result;w->plan=result_plan;w->finished_token=token;w->plan_ready=true;mutexUnlock(&w->lock);}
        if(refresh){plz_rom_catalog_free(scan);scan=plz_rom_catalog_new(w->root,NULL,0,ROM_CAP);full=false;gen=generation;
            if(!scan){mutexLock(&w->lock);w->state=PLZ_ROMSCAN_PARTIAL;mutexUnlock(&w->lock);}}
        if(!scan){svcSleepThread(3000000);continue;}
        PlzRomScanState st=plz_rom_catalog_step(scan,12);PlzRomStats stats=plz_rom_catalog_stats(scan);
        mutexLock(&w->lock);bool stale=w->generation!=gen||w->stop;w->stats=stats;w->state=st==PLZ_ROMSCAN_ACTIVE||!full?PLZ_ROMSCAN_ACTIVE:st;mutexUnlock(&w->lock);
        if(stale){plz_rom_catalog_free(scan);scan=NULL;continue;}
        if(st!=PLZ_ROMSCAN_ACTIVE){
            if(!full){publish(w,scan,PLZ_ROMSCAN_ACTIVE,stats);const char*roots[]={"sdmc:/roms","sdmc:/"};scan=plz_rom_catalog_new(w->root,roots,2,ROM_CAP);full=true;
                if(!scan){mutexLock(&w->lock);w->state=PLZ_ROMSCAN_PARTIAL;mutexUnlock(&w->lock);}}
            else{publish(w,scan,st,stats);scan=NULL;}
        }
        svcSleepThread(1000000);
    }
    plz_rom_catalog_free(scan);
}
static Worker*worker_open(const char*root,const char*config,bool writable){
    if(!root||!config||strlen(root)>=ROOT_CAP||strlen(config)>=ROOT_CAP)return NULL;
    Worker*w=calloc(1,sizeof *w);if(!w)return NULL;
    strcpy(w->root,root);strcpy(w->config,config);w->writable=writable;w->refresh=true;w->generation=1;w->state=PLZ_ROMSCAN_ACTIVE;mutexInit(&w->lock);
    if(R_FAILED(threadCreate(&w->thread,worker_main,w,NULL,0x20000,0x2e,-2))&&R_FAILED(threadCreate(&w->thread,worker_main,w,NULL,0x20000,0x2d,-2))){free(w);return NULL;}
    if(R_FAILED(threadStart(&w->thread))){threadClose(&w->thread);free(w);return NULL;}return w;
}
static void worker_close(Worker*w){
    if(!w)return;
    mutexLock(&w->lock);w->stop=true;mutexUnlock(&w->lock);threadWaitForExit(&w->thread);threadClose(&w->thread);
    plz_rom_catalog_free(w->published);plz_rom_preferences_free(w->initial);plz_rom_preferences_free(w->save);free(w);
}
static void notice(PlzRomScreen*s,const char*t){snprintf(s->notice,sizeof s->notice,"%s",t);plz_rom_view_notice(s->view,s->notice);}
PlzRomScreen*plz_rom_screen_open(const char*root,const char*config,bool writable){
    PlzRomScreen*s=calloc(1,sizeof *s);if(!s)return NULL;s->writable=writable;s->prefs=plz_rom_preferences_new();s->catalog=plz_rom_catalog_new(root,NULL,0,1);s->worker=worker_open(root,config,writable);
    if(s->prefs&&s->catalog)s->view=plz_rom_view_new(s->catalog,s->prefs);
    if(!s->worker||!s->view){plz_rom_screen_close(s);return NULL;}
    notice(s,"Loading local ROM catalog");return s;
}
void plz_rom_screen_close(PlzRomScreen*s){if(s){worker_close(s->worker);plz_rom_view_free(s->view);plz_rom_catalog_free(s->catalog);plz_rom_preferences_free(s->prefs);free(s);}}
static void request_save(PlzRomScreen*s){
    if(!s->writable||!s->prefs_loaded){notice(s,"Preference changed locally only - not saved");return;}
    PlzRomPreferences*p=plz_rom_preferences_clone(s->prefs);if(!p){notice(s,"Not enough memory to save preferences");return;}
    Worker*w=s->worker;mutexLock(&w->lock);PlzRomPreferences*retired=w->save;w->save=p;w->save_pending=true;mutexUnlock(&w->lock);plz_rom_preferences_free(retired);notice(s,"Saving preferences...");
}
void plz_rom_screen_reopen(PlzRomScreen*s,const char*identity){
 if(!s)return;
 s->pins_dirty=true;s->stage=SCREEN_LIST;s->pending_id[0]=0;
 if(plz_rom_shortcut_identity(identity)){strcpy(s->pending_id,identity+4);notice(s,"Finding pinned ROM");}
}
void plz_rom_screen_show_apps(PlzRomScreen*s){if(s){s->stage=SCREEN_LIST;plz_rom_view_show_apps(s->view);}}
static void scan_refresh(PlzRomScreen*s){Worker*w=s->worker;mutexLock(&w->lock);w->refresh=true;++w->generation;w->state=PLZ_ROMSCAN_ACTIVE;mutexUnlock(&w->lock);notice(s,"Refreshing local ROMs");}
static void backend_path(PlzRomScreen*s){
    if(s->option<s->option_count)(void)plz_rom_backend_default_path(s->options[s->option],s->location!=0,s->path,sizeof s->path);
}
static bool pick(PlzRomScreen*s,const PlzRomEntry*e){
    if(!e)return false;
    s->selected=*e;s->option_count=s->option=0;s->location=0;
    for(size_t i=0;i<plz_rom_backend_count()&&s->option_count<PLAN_COUNT;i++){const PlzRomBackend*b=plz_rom_backend_at(i);if(plz_rom_backend_compatible(b,e))s->options[s->option_count++]=b;}
    if(!s->option_count){notice(s,plz_rom_unavailable_reason(e));return false;}
    backend_path(s);s->stage=SCREEN_PICKER;notice(s,"A verifies and links the selected local backend");return true;
}
static bool full_application(void){AppletType t=appletGetAppletType();return t==AppletType_Application||t==AppletType_SystemApplication;}
static void verify(PlzRomScreen*s,const PlzRomBackend*b,VerifyKind kind){
    if(!b||!s->path[0]){notice(s,"Select a compatible backend");return;}
    if(kind==VERIFY_LAUNCH&&b->requires_full_application&&!full_application()){notice(s,"Backend requires full application memory; launch blocked");return;}
    Worker*w=s->worker;s->verify=kind;s->stage=SCREEN_VERIFY;if(++s->token==0)++s->token;
    mutexLock(&w->lock);w->job=s->selected;snprintf(w->backend,sizeof w->backend,"%s",b->id);snprintf(w->path,sizeof w->path,"%s",s->path);
    w->job_token=s->token;w->plan_pending=true;mutexUnlock(&w->lock);
    notice(s,kind==VERIFY_LINK?"Verifying installed backend SHA-256...":"Rechecking ROM and backend before launch...");
}
static PlzRomScreenResult list_action(PlzRomScreen*s,PlzRomViewAction a);
PlzRomScreenResult plz_rom_screen_tick(PlzRomScreen*s,PlzRomLaunchPlan*out){
    if(!s||!out)return PLZ_ROM_SCREEN_STAY;
    Worker*w=s->worker;mutexLock(&w->lock);PlzRomCatalog*c=w->published;w->published=NULL;PlzRomPreferences*p=w->initial;w->initial=NULL;bool ready=w->prefs_ready;w->prefs_ready=false;
    PlzRomPrefResult loaded=w->load_result,saved=w->save_result;bool save_ready=w->save_ready;w->save_ready=false;
    PlzRomScanState state=w->state;PlzRomStats stats=w->stats;
    bool plan=w->plan_ready;w->plan_ready=false;uint64_t token=w->finished_token;PlzRomPlanResult result=w->result;PlzRomLaunchPlan candidate=w->plan;
    mutexUnlock(&w->lock);
    if(ready){s->prefs_loaded=true;s->pins_dirty=true;if(loaded!=PLZ_ROM_PREF_OK&&loaded!=PLZ_ROM_PREF_BACKUP&&loaded!=PLZ_ROM_PREF_MISSING){s->writable=false;notice(s,"ROM preferences unavailable; existing files kept");}}
    if(c||p){s->pins_dirty=true;PlzRomCatalog*nextc=c?c:s->catalog;PlzRomPreferences*nextp=p?p:s->prefs;
        if(plz_rom_view_rebind(s->view,nextc,nextp,state)){if(c){plz_rom_catalog_free(s->catalog);s->catalog=c;}if(p){plz_rom_preferences_free(s->prefs);s->prefs=p;}}
        else{plz_rom_catalog_free(c);plz_rom_preferences_free(p);notice(s,"Out of memory while publishing catalog");}}
    s->scan_state=state;plz_rom_view_progress(s->view,state,stats);
    if(save_ready)notice(s,saved==PLZ_ROM_PREF_OK?"ROM preferences saved":"ROM preferences not saved");
    if(plan&&token==s->token&&s->stage==SCREEN_VERIFY){
        if(result!=PLZ_ROM_PLAN_OK_EXPERIMENTAL){s->stage=SCREEN_LIST;notice(s,plz_rom_plan_result_text(result));return PLZ_ROM_SCREEN_STAY;}
        if(s->verify==VERIFY_LINK){
            const PlzRomBackend*b=s->option<s->option_count?s->options[s->option]:NULL;
            if(!b||plz_rom_preference_associate(s->prefs,&s->selected,b->id,s->path,true)!=PLZ_ROM_PREF_OK)notice(s,"Could not retain backend association");
            else{(void)plz_rom_view_sync(s->view,state);request_save(s);}
            s->stage=SCREEN_LIST;
        }else{s->stage=SCREEN_LIST;if(candidate.requires_full_application&&!full_application()){notice(s,"Backend requires full application memory; launch blocked");return PLZ_ROM_SCREEN_STAY;}*out=candidate;return PLZ_ROM_SCREEN_LAUNCH;}
    }
    return PLZ_ROM_SCREEN_STAY;
}
static const char*const keyboard[KEY_COUNT]={"a","b","c","d","e","f","g","h","i","j","k","l","m","n","o","p","q","r","s","t","u","v","w","x","y","z","0","1","2","3","4","5","6","7","8","9"," ","-","_",".","/","'","(",")",":","Clear","Delete","Apply"};
static void begin_keyboard(PlzRomScreen*s,bool search){s->search_keys=search;s->key=0;s->keyboard[0]=0;if(!search)snprintf(s->keyboard,sizeof s->keyboard,"%s",s->path);s->stage=SCREEN_KEYBOARD;}
static void key_accept(PlzRomScreen*s){
    if(s->key>=KEY_COUNT)return;
    if(s->key==47){
        if(s->search_keys){if(!plz_rom_view_query(s->view,s->keyboard)){notice(s,"Query too long");return;}s->stage=SCREEN_LIST;}
        else{snprintf(s->path,sizeof s->path,"%s",s->keyboard);s->stage=SCREEN_PICKER;}return;
    }
    if(s->key==45){s->keyboard[0]=0;return;}
    if(s->key==46){size_t n=strlen(s->keyboard);if(n){do{n--;}while(n&&((unsigned char)s->keyboard[n]&0xc0)==0x80);s->keyboard[n]=0;}return;}
    size_t n=strlen(s->keyboard),limit=s->search_keys?PLZ_ROM_TITLE_CAP:sizeof s->keyboard;if(n+1<limit){s->keyboard[n]=keyboard[s->key][0];s->keyboard[n+1]=0;}
}
static PlzRomScreenResult list_action(PlzRomScreen*s,PlzRomViewAction a){
    switch(a){
    case PLZ_ROM_VIEW_BACK:return PLZ_ROM_SCREEN_BACK;
    case PLZ_ROM_VIEW_SEARCH:begin_keyboard(s,true);break;
    case PLZ_ROM_VIEW_REFRESH:scan_refresh(s);break;
    case PLZ_ROM_VIEW_CONSOLE_SAVE_REQUIRED:request_save(s);break;
    case PLZ_ROM_VIEW_SAVE_REQUIRED:s->change_pending=true;s->pins_dirty=true;break;
    case PLZ_ROM_VIEW_ASSOCIATE:if(s->prefs_loaded)(void)pick(s,plz_rom_view_selected(s->view));break;
    case PLZ_ROM_VIEW_ENTRY:{
        if(!s->prefs_loaded){notice(s,"Loading saved preferences...");break;}
        const PlzRomEntry*e=plz_rom_view_selected(s->view);if(!e)break;
        const PlzRomPreference*p=plz_rom_preference(s->prefs,e->id);
        if(!p||!p->backend_id[0]){(void)pick(s,e);break;}
        if(!pick(s,e))break;
        bool found=false;for(size_t i=0;i<s->option_count;i++)if(!strcmp(s->options[i]->id,p->backend_id)){s->option=i;found=true;break;}
        if(!found){s->stage=SCREEN_LIST;notice(s,"Selected backend no longer supports this format");break;}
        if(strlen(p->backend_path)>=sizeof s->path){s->stage=SCREEN_LIST;notice(s,"Backend path too long");break;}strcpy(s->path,p->backend_path);s->stage=SCREEN_CONFIRM;notice(s,"Confirm experimental launch");break;}
    default:break;
    }
    return PLZ_ROM_SCREEN_STAY;
}
static bool apply_pin(PlzLibrary*l,const PlzRomEntry*e,const PlzRomPreference*p){
 char path[69],name[PLZ_NAME_CAP];snprintf(path,sizeof path,"rom:%s",e->id);
 if(!plz_rom_shortcut_identity(path))return false;
 const PlzEntry*old=plz_entry_find(l,path);
 if(!old&&!p->pinned)return false;
 if(!old){plz_display_text(name,sizeof name,e->title,sizeof e->title);if(!name[0])strcpy(name,"Unidentified ROM");
  for(char*x=name;*x;x++)if(*x=='/'||*x=='\\')*x='_';
  if(plz_entry_discover(l,path,name,PLZ_ROM_SHORTCUT)!=PLZ_OK)return false;
 }else if(old->on_home==p->pinned&&old->favourite==p->favourite)return false;
 (void)plz_entry_on_home(l,path,p->pinned);(void)plz_entry_favourite(l,path,p->favourite);return true;
}
bool plz_rom_screen_reconcile(PlzRomScreen*s,PlzLibrary*l){
 if(!s||!l||!s->prefs_loaded)return false;
 bool changed=false,save=false;
 if(s->change_pending){s->change_pending=false;const PlzRomPreference*p=plz_rom_preference(s->prefs,s->changed.id);
  {PlzRomPreference empty={0};if(!p)p=&empty;changed=apply_pin(l,&s->changed,p);char path[69];snprintf(path,sizeof path,"rom:%s",s->changed.id);
   if(p->pinned&&!plz_entry_find(l,path)){(void)plz_rom_preference_pin(s->prefs,s->changed.id,false);notice(s,"Home library full - pin not created");}
  }save=true;
 }
 if(s->pins_dirty){s->pins_dirty=false;
  for(size_t i=0;i<plz_entry_count(l);i++){const PlzEntry*e=plz_entry_at(l,i);if(e->kind!=PLZ_ROM_SHORTCUT)continue;
   const char*id=e->path+4;const PlzRomPreference*p=plz_rom_preference(s->prefs,id);
   if((p&&p->pinned)!=e->on_home&&plz_rom_preference_pin(s->prefs,id,e->on_home)==PLZ_ROM_PREF_OK)save=true;
   p=plz_rom_preference(s->prefs,id);
   if((p&&p->favourite)!=e->favourite&&plz_rom_preference_favourite(s->prefs,id,e->favourite)==PLZ_ROM_PREF_OK)save=true;
  }
  /* Migrate prior ROM-only pins only for catalog-confirmed identities. Retained
   * inactive main records prevent previously unpinned ROMs from resurrecting. */
  for(size_t i=0;i<plz_rom_catalog_count(s->catalog);i++){const PlzRomEntry*e=plz_rom_catalog_at(s->catalog,i);const PlzRomPreference*p=plz_rom_preference(s->prefs,e->id);
   if(p&&p->pinned){char path[69];snprintf(path,sizeof path,"rom:%s",e->id);if(!plz_entry_find(l,path))changed|=apply_pin(l,e,p);}
  }
 }
 if(save){(void)plz_rom_view_sync(s->view,s->scan_state);request_save(s);}
 if(s->pending_id[0]&&s->stage==SCREEN_LIST){
  if(plz_rom_view_focus(s->view,s->pending_id)){s->pending_id[0]=0;(void)list_action(s,PLZ_ROM_VIEW_ENTRY);}
  else if(s->scan_state!=PLZ_ROMSCAN_ACTIVE){s->stage=SCREEN_PIN_MISSING;notice(s,"Pinned ROM missing or scan incomplete; refresh catalog");}
 }
 return changed;
}
PlzRomScreenResult plz_rom_screen_command(PlzRomScreen*s,PlzRomScreenCommand c){
    if(!s)return PLZ_ROM_SCREEN_BACK;
    if(s->pending_id[0]){if(c==PLZ_ROM_SCREEN_B){s->pending_id[0]=0;s->stage=SCREEN_LIST;return PLZ_ROM_SCREEN_BACK;}if(s->stage==SCREEN_PIN_MISSING&&c==PLZ_ROM_SCREEN_A){s->stage=SCREEN_LIST;s->scan_state=PLZ_ROMSCAN_ACTIVE;scan_refresh(s);}return PLZ_ROM_SCREEN_STAY;}
    if(s->stage==SCREEN_VERIFY){if(c==PLZ_ROM_SCREEN_B){s->stage=SCREEN_LIST;++s->token;mutexLock(&s->worker->lock);s->worker->job_token=s->token;s->worker->plan_pending=false;mutexUnlock(&s->worker->lock);notice(s,"Verification cancelled");}return PLZ_ROM_SCREEN_STAY;}
    if(s->stage==SCREEN_CONFIRM){if(c==PLZ_ROM_SCREEN_B){s->stage=SCREEN_LIST;notice(s,"Launch cancelled");}else if(c==PLZ_ROM_SCREEN_A)verify(s,s->options[s->option],VERIFY_LAUNCH);return PLZ_ROM_SCREEN_STAY;}
    if(s->stage==SCREEN_PICKER){
        if(c==PLZ_ROM_SCREEN_B){s->stage=SCREEN_LIST;notice(s,"Association cancelled");}
        else if(c==PLZ_ROM_SCREEN_A)verify(s,s->options[s->option],VERIFY_LINK);
        else if(c==PLZ_ROM_SCREEN_X)begin_keyboard(s,false);
        else if(c==PLZ_ROM_SCREEN_LEFT||c==PLZ_ROM_SCREEN_RIGHT){s->location^=1;backend_path(s);}
        else if(c==PLZ_ROM_SCREEN_UP&&s->option){s->option--;backend_path(s);}
        else if(c==PLZ_ROM_SCREEN_DOWN&&s->option+1<s->option_count){s->option++;backend_path(s);}
        else if(c==PLZ_ROM_SCREEN_Y){if(plz_rom_preference_unlink(s->prefs,s->selected.id,true)==PLZ_ROM_PREF_OK){(void)plz_rom_view_sync(s->view,PLZ_ROMSCAN_DONE);request_save(s);}s->stage=SCREEN_LIST;}
        return PLZ_ROM_SCREEN_STAY;
    }
    if(s->stage==SCREEN_KEYBOARD){
        if(c==PLZ_ROM_SCREEN_B)s->stage=s->search_keys?SCREEN_LIST:SCREEN_PICKER;
        else if(c==PLZ_ROM_SCREEN_A)key_accept(s);
        else if(c==PLZ_ROM_SCREEN_PLUS){s->key=47;key_accept(s);}
        else if(c==PLZ_ROM_SCREEN_X){s->key=46;key_accept(s);}
        else if(c==PLZ_ROM_SCREEN_LEFT&&s->key)s->key--;
        else if(c==PLZ_ROM_SCREEN_RIGHT&&s->key+1<KEY_COUNT)s->key++;
        else if(c==PLZ_ROM_SCREEN_UP&&s->key>=KEY_COLS)s->key-=KEY_COLS;
        else if(c==PLZ_ROM_SCREEN_DOWN&&s->key+KEY_COLS<KEY_COUNT)s->key+=KEY_COLS;
        return PLZ_ROM_SCREEN_STAY;
    }
    if((c==PLZ_ROM_SCREEN_Y||c==PLZ_ROM_SCREEN_ZR)&&!s->prefs_loaded){notice(s,"Loading saved preferences...");return PLZ_ROM_SCREEN_STAY;}
    PlzRomViewCommand cmd;
    switch(c){case PLZ_ROM_SCREEN_UP:cmd=PLZ_ROM_VIEW_UP;break;case PLZ_ROM_SCREEN_DOWN:cmd=PLZ_ROM_VIEW_DOWN;break;
    case PLZ_ROM_SCREEN_LEFT:cmd=PLZ_ROM_VIEW_LEFT;break;case PLZ_ROM_SCREEN_RIGHT:cmd=PLZ_ROM_VIEW_RIGHT;break;case PLZ_ROM_SCREEN_ZL:cmd=PLZ_ROM_VIEW_LAYOUT;break;case PLZ_ROM_SCREEN_STICK_R:cmd=PLZ_ROM_VIEW_SORT;break;
    case PLZ_ROM_SCREEN_L:cmd=PLZ_ROM_VIEW_PAGE_PREV;break;case PLZ_ROM_SCREEN_R:cmd=PLZ_ROM_VIEW_PAGE_NEXT;break;
    case PLZ_ROM_SCREEN_A:cmd=PLZ_ROM_VIEW_OPEN;break;case PLZ_ROM_SCREEN_B:cmd=PLZ_ROM_VIEW_CANCEL;break;case PLZ_ROM_SCREEN_X:cmd=PLZ_ROM_VIEW_FIND;break;
    case PLZ_ROM_SCREEN_Y:cmd=PLZ_ROM_VIEW_FAVOURITE;break;case PLZ_ROM_SCREEN_ZR:cmd=PLZ_ROM_VIEW_PIN;break;
    case PLZ_ROM_SCREEN_MINUS:cmd=PLZ_ROM_VIEW_LINK;break;case PLZ_ROM_SCREEN_PLUS:cmd=PLZ_ROM_VIEW_RESCAN;break;default:return PLZ_ROM_SCREEN_STAY;}
    const PlzRomEntry*before=plz_rom_view_selected(s->view);if(before)s->changed=*before;
    return list_action(s,plz_rom_view_command(s->view,cmd));
}
static bool inside(PlzRect r,int x,int y){return x>=r.x&&y>=r.y&&x<r.x+r.w&&y<r.y+r.h;}
static PlzRect key_rect(size_t i){return (PlzRect){44+(int)(i%KEY_COLS)*149,180+(int)(i/KEY_COLS)*72,139,62};}
static PlzRect pick_row(size_t i){return(PlzRect){65,150+(int)i*58,1150,52};}
PlzRomScreenResult plz_rom_screen_touch(PlzRomScreen*s,int x,int y){
    if(s&&s->pending_id[0]){if(s->stage==SCREEN_PIN_MISSING&&x>=120&&x<585&&y>=460&&y<550)return plz_rom_screen_command(s,PLZ_ROM_SCREEN_A);if(x>=695&&x<1160&&y>=460&&y<550)return plz_rom_screen_command(s,PLZ_ROM_SCREEN_B);return PLZ_ROM_SCREEN_STAY;}
    if(!s)return PLZ_ROM_SCREEN_BACK;
    if(s->stage==SCREEN_KEYBOARD){for(size_t i=0;i<KEY_COUNT;i++)if(inside(key_rect(i),x,y)){s->key=(unsigned)i;key_accept(s);return PLZ_ROM_SCREEN_STAY;}if(inside((PlzRect){925,630,290,60},x,y))return plz_rom_screen_command(s,PLZ_ROM_SCREEN_B);return PLZ_ROM_SCREEN_STAY;}
    if(s->stage==SCREEN_PICKER){for(size_t i=0;i<s->option_count&&i<6;i++)if(inside(pick_row(i),x,y)){if(s->option==i)return plz_rom_screen_command(s,PLZ_ROM_SCREEN_A);s->option=i;backend_path(s);return PLZ_ROM_SCREEN_STAY;}
        if(inside((PlzRect){65,638,185,52},x,y))return plz_rom_screen_command(s,PLZ_ROM_SCREEN_A);
        if(inside((PlzRect){266,638,235,52},x,y))return plz_rom_screen_command(s,PLZ_ROM_SCREEN_RIGHT);
        if(inside((PlzRect){520,638,245,52},x,y))return plz_rom_screen_command(s,PLZ_ROM_SCREEN_X);
        if(inside((PlzRect){780,638,205,52},x,y))return plz_rom_screen_command(s,PLZ_ROM_SCREEN_Y);
        if(inside((PlzRect){1000,638,215,52},x,y))return plz_rom_screen_command(s,PLZ_ROM_SCREEN_B);
        return PLZ_ROM_SCREEN_STAY;}
    if(s->stage==SCREEN_CONFIRM){if(inside((PlzRect){120,460,465,90},x,y))return plz_rom_screen_command(s,PLZ_ROM_SCREEN_A);if(inside((PlzRect){695,460,465,90},x,y))return plz_rom_screen_command(s,PLZ_ROM_SCREEN_B);return PLZ_ROM_SCREEN_STAY;}
    if(s->stage==SCREEN_VERIFY){if(inside((PlzRect){350,460,580,90},x,y))return plz_rom_screen_command(s,PLZ_ROM_SCREEN_B);return PLZ_ROM_SCREEN_STAY;}
    if(!s->prefs_loaded&&y>=458&&y<566&&x>=804)return PLZ_ROM_SCREEN_STAY;
    const PlzRomEntry*before=plz_rom_view_selected(s->view);if(before)s->changed=*before;
    return list_action(s,plz_rom_view_touch(s->view,x,y));
}
static void text(const PlzPaint*p,int x,int y,int w,int h,int sz,uint32_t c,const char*t){p->text(p->ctx,(PlzRect){x,y,w,h},sz,c,PLZ_TEXT_LEFT,t);}
static void button(const PlzPaint*p,PlzRect r,uint32_t bg,uint32_t fg,const char*t){p->rect(p->ctx,r,10,bg);p->text(p->ctx,r,21,fg,PLZ_TEXT_CENTER,t);}
void plz_rom_screen_paint(const PlzRomScreen*s,const PlzPaint*p,PlzStyle st,const PlzCustomColors*pal){
    if(!s||!p||!p->rect||!p->text)return;
    if(s->stage==SCREEN_LIST&&!s->pending_id[0]){plz_rom_view_paint(s->view,p,st,pal);return;}
    uint32_t bg=plz_theme_color(st,pal,PLZ_BG),fg=plz_theme_color(st,pal,PLZ_TEXT),surface=plz_theme_color(st,pal,PLZ_SURFACE),accent=plz_theme_color(st,pal,PLZ_ACCENT);
    p->rect(p->ctx,(PlzRect){0,0,1280,720},0,bg);
    if(s->pending_id[0]){
        text(p,65,20,1150,60,32,fg,s->stage==SCREEN_PIN_MISSING?"Pinned ROM unavailable":"Locating pinned ROM");
        p->rect(p->ctx,(PlzRect){65,110,1150,480},18,surface);
        text(p,95,160,1090,52,24,fg,s->stage==SCREEN_PIN_MISSING?"File not found in the accessible scanned catalog.":"Searching for this exact shortcut identity...");
        text(p,95,245,1090,45,20,fg,"Your shortcut, folder, and position have been retained.");
        text(p,95,310,1090,45,19,fg,"A moved file is a different identity; no other ROM will launch.");
        if(s->stage==SCREEN_PIN_MISSING)button(p,(PlzRect){120,460,465,90},accent,fg,"A Refresh catalog");
        button(p,(PlzRect){695,460,465,90},surface,fg,"B Return");return;
    }
    if(s->stage==SCREEN_KEYBOARD){
        text(p,44,20,1192,60,32,fg,s->search_keys?"Search local ROMs":"Custom backend path");
        p->rect(p->ctx,(PlzRect){44,92,1192,65},10,surface);text(p,56,96,1168,55,22,fg,s->keyboard[0]?s->keyboard:"Type a name");
        for(size_t i=0;i<KEY_COUNT;i++)button(p,key_rect(i),s->key==i?accent:surface,fg,i==36?"Space":keyboard[i]);
        button(p,(PlzRect){925,630,290,60},surface,fg,"B Cancel");text(p,44,630,840,60,20,fg,"A Type | X Delete | + Apply");return;
    }
    if(s->stage==SCREEN_PICKER){
        text(p,65,20,1150,60,32,fg,"Choose a compatible local backend");
        text(p,65,88,1150,45,24,fg,s->selected.title);
        for(size_t i=0;i<s->option_count&&i<6;i++){PlzRect r=pick_row(i);button(p,r,s->option==i?accent:surface,fg,s->options[i]->label);}
        const PlzRomBackend*b=s->options[s->option];
        text(p,65,505,1150,36,19,fg,b->evidence==PLZ_BACKEND_EXPERIMENTAL?"Upstream experimental build":b->evidence==PLZ_BACKEND_RELEASE_TESTED?"Upstream reports hardware test; Plaza untested":"Upstream built; Plaza untested");
        text(p,65,548,1150,36,18,fg,s->path);text(p,65,586,1150,36,18,fg,s->notice);
        button(p,(PlzRect){65,638,185,52},accent,fg,"A Verify/link");button(p,(PlzRect){266,638,235,52},surface,fg,"Left/Right location");
        button(p,(PlzRect){520,638,245,52},surface,fg,"X Custom path");button(p,(PlzRect){780,638,205,52},surface,fg,"Y Unlink");button(p,(PlzRect){1000,638,215,52},surface,fg,"B Back");return;
    }
    text(p,65,20,1150,65,32,fg,s->stage==SCREEN_CONFIRM?"Confirm experimental launch":"Verifying local files");
    p->rect(p->ctx,(PlzRect){65,110,1150,480},18,surface);text(p,95,145,1090,52,29,fg,s->selected.title);
    text(p,95,225,1090,42,22,fg,s->notice);text(p,95,295,1090,45,20,fg,"Only a verified local backend receives the ROM path.");
    text(p,95,346,1090,45,20,fg,"Actual emulator compatibility and return behavior are not verified.");
    if(s->option<s->option_count&&s->options[s->option]->requires_full_application)text(p,95,397,1090,36,19,fg,"Requires full application memory; applet-mode launch is blocked.");
    if(s->stage==SCREEN_CONFIRM){button(p,(PlzRect){120,460,465,90},accent,fg,"A Verify and launch");button(p,(PlzRect){695,460,465,90},surface,fg,"B Cancel");}
    else button(p,(PlzRect){350,460,580,90},surface,fg,"B Cancel verification");
}
void plz_rom_screen_loader_failed(PlzRomScreen*s){if(s)notice(s,"Homebrew loader unavailable or rejected launch");}
