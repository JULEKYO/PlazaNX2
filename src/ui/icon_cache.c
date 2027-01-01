/* SPDX-License-Identifier: ISC */
#include "icon_cache.h"
#include <stdlib.h>
#include <string.h>
#define INPUT_LIMIT (256u*1024u)
#define FAIL_SLOTS 128u
typedef struct {char identity[PLZ_PATH_CAP];PlzIcon icon;uint64_t used;bool occupied,source_available;uint32_t catalog_token;} Slot;
typedef struct {char identity[PLZ_PATH_CAP];bool occupied,source_available,retryable;uint32_t catalog_token;unsigned attempts;uint64_t retry_ms;} Failed;
struct PlzIconCache {Slot slot[PLZ_ICON_CACHE_SLOTS];Failed failed[FAIL_SLOTS];size_t next_failed;unsigned char input[INPUT_LIMIT];uint64_t tick,generation,clock_ms,next_token,pending_token;bool pending,loading;PlzIconObserver observe;void*observer_ctx;char pending_identity[PLZ_PATH_CAP],force_identity[PLZ_PATH_CAP];};
PlzIconCache*plz_icon_cache_new(void){PlzIconCache*c=calloc(1,sizeof*c);if(c)c->generation=1;return c;}
static void invalidate(PlzIconCache*c,Slot*s){if(s->occupied&&c->observe)c->observe(c->observer_ctx,&s->icon,false);s->occupied=false;}
void plz_icon_cache_observe(PlzIconCache*c,PlzIconObserver observe,void*ctx){if(!c)return;for(size_t i=0;i<PLZ_ICON_CACHE_SLOTS;i++)if(c->slot[i].occupied&&c->observe)c->observe(c->observer_ctx,&c->slot[i].icon,false);c->observe=observe;c->observer_ctx=ctx;for(size_t i=0;i<PLZ_ICON_CACHE_SLOTS;i++)if(c->slot[i].occupied&&observe)observe(ctx,&c->slot[i].icon,true);}
void plz_icon_cache_clear(PlzIconCache*c){if(c){uint64_t gen=c->generation+1;PlzIconObserver observe=c->observe;void*ctx=c->observer_ctx;for(size_t i=0;i<PLZ_ICON_CACHE_SLOTS;i++)invalidate(c,&c->slot[i]);memset(c,0,sizeof*c);c->generation=gen?gen:1;c->observe=observe;c->observer_ctx=ctx;}}
void plz_icon_cache_free(PlzIconCache*c){plz_icon_cache_clear(c);free(c);}
static bool valid_entry(const PlzEntry*e){return e&&e->kind!=PLZ_ROM_SHORTCUT&&e->path[0]&&memchr(e->path,0,sizeof e->path)!=NULL;}
/* Catalog eligibility can change on metadata refresh even if the embedded
 * icon availability bit does not. Keep ready/failure entries keyed to that
 * metadata generation; no filesystem check on render thread. */
static uint32_t catalog_token(const PlzEntry*e){return e->name_catalog?((uint32_t)e->name_catalog<<8)|((unsigned)e->kind<<4)|((unsigned)e->platform<<1)|(e->content_only?1u:0u):0;}
static Slot*find(PlzIconCache*c,const PlzEntry*e){if(!valid_entry(e))return NULL;for(size_t i=0;i<PLZ_ICON_CACHE_SLOTS;i++){Slot*s=&c->slot[i];if(s->occupied&&!strcmp(e->path,s->identity)){if(s->source_available!=e->icon_available||s->catalog_token!=catalog_token(e)){invalidate(c,s);return NULL;}return s;}}return NULL;}
static Failed*failure(PlzIconCache*c,const PlzEntry*e){if(!valid_entry(e))return NULL;for(size_t i=0;i<FAIL_SLOTS;i++){Failed*f=&c->failed[i];if(f->occupied&&!strcmp(e->path,f->identity)){if(f->source_available!=e->icon_available||f->catalog_token!=catalog_token(e)){f->occupied=false;return NULL;}return f;}}return NULL;}
static bool failed(PlzIconCache*c,const PlzEntry*e){Failed*f=failure(c,e);return f&&(!f->retryable||f->attempts>=3||c->clock_ms<f->retry_ms);}
void plz_icon_cache_clock(PlzIconCache*c,uint64_t milliseconds){if(c)c->clock_ms=milliseconds;}
PlzIconState plz_icon_cache_state(PlzIconCache*c,const PlzEntry*e){if(!c||!valid_entry(e))return PLZ_ICON_NOT_REQUESTED;if(find(c,e))return PLZ_ICON_READY;if(c->pending&&!strcmp(c->pending_identity,e->path))return c->loading?PLZ_ICON_LOADING:PLZ_ICON_QUEUED;if(failed(c,e))return PLZ_ICON_FAILED;return PLZ_ICON_NOT_REQUESTED;}
void plz_icon_cache_mark_loading(PlzIconCache*c,const PlzIconJob*j){if(c&&j&&c->pending&&j->generation==c->generation&&j->token==c->pending_token&&!strcmp(c->pending_identity,j->entry.path))c->loading=true;}
bool plz_icon_cache_reload_entry(PlzIconCache*c,const PlzEntry*e){
 if(!c||!valid_entry(e))return false;
 Slot*s=find(c,e);if(s)invalidate(c,s);Failed*f=failure(c,e);if(f)f->occupied=false;
 if(c->pending&&!strcmp(c->pending_identity,e->path)){c->pending=false;c->loading=false;c->pending_identity[0]=0;}
 strcpy(c->force_identity,e->path);return true;
}
const PlzIcon*plz_icon_cache_lookup(PlzIconCache*c,const PlzEntry*e){
 if(!c||!valid_entry(e))return NULL;
 Slot*s=find(c,e);if(!s||!s->icon.w||!s->icon.h)return NULL;s->used=c->tick?c->tick:1;return &s->icon;
}
static bool queue(PlzIconCache*c,const PlzEntry*e,bool overrides,bool preload,PlzIconJob*out){
 if(!c||!out||c->pending||!valid_entry(e)||(!e->icon_available&&!overrides)||find(c,e)||failed(c,e))return false;
 c->pending=true;c->loading=false;strcpy(c->pending_identity,e->path);out->entry=*e;out->generation=c->generation;if(++c->next_token==0)c->next_token=1;c->pending_token=c->next_token;out->token=c->pending_token;out->preload=preload;out->force_refresh=!strcmp(c->force_identity,e->path);if(out->force_refresh)c->force_identity[0]=0;return true;
}
bool plz_icon_cache_request_entry(PlzIconCache*c,const PlzEntry*e,bool overrides,PlzIconJob*out){return queue(c,e,overrides,true,out);}
static Slot*victim(PlzIconCache*c){Slot*old=&c->slot[0];for(size_t i=0;i<PLZ_ICON_CACHE_SLOTS;i++){Slot*s=&c->slot[i];if(!s->occupied)return s;if(s->used<old->used)old=s;}return old;}
static bool range(const PlzMenuLayout*l,size_t n,size_t*count){if(!l||l->start>n)return false;*count=l->visible;if(*count>n-l->start)*count=n-l->start;return *count>0;}
void plz_icon_cache_bind(PlzIconCache*c,const PlzMenuLayout*l,const PlzEntry*const*e,PlzVisualEntry*v,size_t n){
 size_t count;if(!c||!e||!v||!range(l,n,&count))return;
 for(size_t j=0;j<count;j++){
  size_t i=l->start+j;v[i].icon_rgba=NULL;v[i].icon_w=v[i].icon_h=0;if(!e[i])continue;
  const PlzIcon*s=plz_icon_cache_lookup(c,e[i]);if(s){v[i].icon_rgba=s->rgba;v[i].icon_w=s->w;v[i].icon_h=s->h;}
 }
}
bool plz_icon_cache_request(PlzIconCache*c,const PlzMenuLayout*l,const PlzEntry*const*e,PlzVisualEntry*v,size_t n,bool overrides,PlzIconJob*out){
 size_t count;if(!c||!e||!v||!range(l,n,&count))return false;
 if(++c->tick==0){plz_icon_cache_clear(c);c->tick=1;}
 plz_icon_cache_bind(c,l,e,v,n);
 if(!out||c->pending)return false;
 const PlzEntry*missing=NULL;
 for(size_t j=0;j<count;j++){
  size_t i=l->start+j;if(!valid_entry(e[i])||(!e[i]->icon_available&&!overrides)||find(c,e[i])||failed(c,e[i]))continue;
  if(!missing||i==l->selected)missing=e[i];
  if(i==l->selected)break;
 }
 return missing&&queue(c,missing,overrides,false,out);
}
bool plz_icon_cache_request_preload(PlzIconCache*c,const PlzMenuLayout*l,const PlzEntry*const*e,PlzVisualEntry*v,size_t n,bool overrides,PlzIconJob*out){
 if(plz_icon_cache_request(c,l,e,v,n,overrides,out))return true;
 size_t count;if(!out||!c||c->pending||!e||!v||!range(l,n,&count)||count>=PLZ_ICON_CACHE_SLOTS)return false;
 /* Only the nearest strip (max eight each side) is warmed. Fixed bound
    prevents evicting visible icons, even on a maximum-density layout. */
 size_t spare=(PLZ_ICON_CACHE_SLOTS-count)/2;if(spare>8)spare=8;size_t span=l->capacity?l->capacity:count;if(spare>span)spare=span;
 for(size_t offset=0;offset<spare;offset++){
  size_t next=l->start+count+offset,prev=l->start>offset?l->start-1-offset:SIZE_MAX;
  size_t pair[]={next,prev};for(unsigned k=0;k<2;k++){
   size_t i=pair[k];if(i<n&&queue(c,e[i],overrides,true,out))return true;
  }
 }
 return false;
}
void plz_icon_cache_publish_result(PlzIconCache*c,const PlzIconJob*job,const PlzIcon*icon,bool retryable){
 if(!c||!job||job->generation!=c->generation||job->token!=c->pending_token||!valid_entry(&job->entry)||!c->pending||strcmp(c->pending_identity,job->entry.path))return;
 c->pending=false;c->loading=false;c->pending_identity[0]=0;
 const PlzEntry*e=&job->entry;Failed*f=failure(c,e);
 if(!icon||!icon->w||!icon->h||icon->w>PLZ_ICON_EDGE||icon->h>PLZ_ICON_EDGE){
  if(!f){f=&c->failed[c->next_failed++%FAIL_SLOTS];*f=(Failed){0};f->occupied=true;f->source_available=e->icon_available;f->catalog_token=catalog_token(e);strcpy(f->identity,e->path);}
  if(f->attempts<3)++f->attempts;
  f->retryable=retryable&&e->icon_available;f->retry_ms=c->clock_ms+(uint64_t)f->attempts*1000u;return;
 }
 if(f)f->occupied=false;
 Slot*s=find(c,e);if(!s)s=victim(c);invalidate(c,s);s->occupied=true;s->source_available=e->icon_available;s->catalog_token=catalog_token(e);strcpy(s->identity,e->path);s->used=c->tick;s->icon=*icon;if(c->observe)c->observe(c->observer_ctx,&s->icon,true);
}
void plz_icon_cache_publish(PlzIconCache*c,const PlzIconJob*job,const PlzIcon*icon){plz_icon_cache_publish_result(c,job,icon,false);}
void plz_icon_cache_progress(PlzIconCache*c,const PlzMenuLayout*l,const PlzEntry*const*e,size_t n,PlzIconProgress*out){
 if(!out)return;
 *out=(PlzIconProgress){0};size_t count;if(!c||!e||!range(l,n,&count))return;
 for(size_t j=0;j<count;j++){const PlzEntry*entry=e[l->start+j];if(!entry)continue;switch(plz_icon_cache_state(c,entry)){case PLZ_ICON_READY:++out->ready;break;case PLZ_ICON_QUEUED:++out->queued;break;case PLZ_ICON_LOADING:++out->loading;break;case PLZ_ICON_FAILED:++out->failed;break;case PLZ_ICON_NOT_REQUESTED:++out->not_requested;break;}}
}
void plz_icon_cache_page_with_override(PlzIconCache*c,const PlzMenuLayout*l,const PlzEntry*const*e,PlzVisualEntry*v,size_t n,PlzIconRead read,PlzIconRead override,void*ctx){
 PlzIconJob job;if(!read||!plz_icon_cache_request(c,l,e,v,n,override!=NULL,&job))return;
 PlzIcon*icon=malloc(sizeof*icon);if(!icon){c->pending=false;c->pending_identity[0]=0;return;}icon->w=icon->h=0;size_t bytes=0;
 bool custom=override&&override(ctx,&job.entry,c->input,sizeof c->input,&bytes)&&bytes<=sizeof c->input&&plz_icon_decode(c->input,bytes,icon);
 bytes=0;if(!custom&&job.entry.icon_available&&read(ctx,&job.entry,c->input,sizeof c->input,&bytes)&&bytes<=sizeof c->input)plz_icon_decode(c->input,bytes,icon);
 plz_icon_cache_publish(c,&job,icon);free(icon);plz_icon_cache_bind(c,l,e,v,n);
}
void plz_icon_cache_page(PlzIconCache*c,const PlzMenuLayout*l,const PlzEntry *const *e,PlzVisualEntry*v,size_t n,PlzIconRead read,void*ctx){plz_icon_cache_page_with_override(c,l,e,v,n,read,NULL,ctx);}
