/* SPDX-License-Identifier: ISC */
#include "icon_cache.h"
#include <stdlib.h>
#include <string.h>
#define INPUT_LIMIT (256u*1024u)
#define FAIL_SLOTS 128u
typedef struct {char identity[PLZ_PATH_CAP];PlzIcon icon;uint64_t used;bool occupied,source_available;} Slot;
typedef struct {char identity[PLZ_PATH_CAP];bool occupied,source_available;} Failed;
struct PlzIconCache {Slot slot[PLZ_ICON_CACHE_SLOTS];Failed failed[FAIL_SLOTS];size_t next_failed;unsigned char input[INPUT_LIMIT];uint64_t tick,generation;};
PlzIconCache*plz_icon_cache_new(void){PlzIconCache*c=calloc(1,sizeof*c);if(c)c->generation=1;return c;}
void plz_icon_cache_clear(PlzIconCache*c){if(c){uint64_t gen=c->generation+1;memset(c,0,sizeof*c);c->generation=gen?gen:1;}}
void plz_icon_cache_free(PlzIconCache*c){free(c);}
static Slot*find(PlzIconCache*c,const PlzEntry*e){for(size_t i=0;i<PLZ_ICON_CACHE_SLOTS;i++){Slot*s=&c->slot[i];if(s->occupied&&!strcmp(e->path,s->identity)){if(s->source_available!=e->icon_available){s->occupied=false;return NULL;}return s;}}return NULL;}
static bool failed(PlzIconCache*c,const PlzEntry*e){for(size_t i=0;i<FAIL_SLOTS;i++){Failed*f=&c->failed[i];if(f->occupied&&!strcmp(e->path,f->identity)){if(f->source_available!=e->icon_available){f->occupied=false;return false;}return true;}}return false;}
static Slot*victim(PlzIconCache*c){Slot*old=&c->slot[0];for(size_t i=0;i<PLZ_ICON_CACHE_SLOTS;i++){Slot*s=&c->slot[i];if(!s->occupied)return s;if(s->used<old->used)old=s;}return old;}
static bool range(const PlzMenuLayout*l,size_t n,size_t*count){if(!l||l->start>n)return false;*count=l->visible;if(*count>n-l->start)*count=n-l->start;return *count>0;}
void plz_icon_cache_bind(PlzIconCache*c,const PlzMenuLayout*l,const PlzEntry*const*e,PlzVisualEntry*v,size_t n){
 size_t count;if(!c||!e||!v||!range(l,n,&count))return;
 for(size_t j=0;j<count;j++){
  size_t i=l->start+j;v[i].icon_rgba=NULL;v[i].icon_w=v[i].icon_h=0;if(!e[i])continue;
  Slot*s=find(c,e[i]);if(s&&s->icon.w&&s->icon.h){s->used=c->tick;v[i].icon_rgba=s->icon.rgba;v[i].icon_w=s->icon.w;v[i].icon_h=s->icon.h;}
 }
}
bool plz_icon_cache_request(PlzIconCache*c,const PlzMenuLayout*l,const PlzEntry*const*e,PlzVisualEntry*v,size_t n,bool overrides,PlzIconJob*out){
 size_t count;if(!c||!e||!v||!range(l,n,&count))return false;
 if(++c->tick==0){plz_icon_cache_clear(c);c->tick=1;}
 plz_icon_cache_bind(c,l,e,v,n);
 if(!out)return false;
 const PlzEntry*missing=NULL;
 for(size_t j=0;j<count;j++){
  size_t i=l->start+j;if(!e[i]||(!e[i]->icon_available&&!overrides)||find(c,e[i])||failed(c,e[i]))continue;
  if(!missing||i==l->selected)missing=e[i];
  if(i==l->selected)break;
 }
 if(!missing)return false;
 out->entry=*missing;out->generation=c->generation;return true;
}
void plz_icon_cache_publish(PlzIconCache*c,const PlzIconJob*job,const PlzIcon*icon){
 if(!c||!job||job->generation!=c->generation)return;
 const PlzEntry*e=&job->entry;
 if(!icon||!icon->w||!icon->h||icon->w>PLZ_ICON_EDGE||icon->h>PLZ_ICON_EDGE){Failed*f=&c->failed[c->next_failed++%FAIL_SLOTS];f->occupied=true;f->source_available=e->icon_available;strcpy(f->identity,e->path);return;}
 Slot*s=find(c,e);if(!s)s=victim(c);s->occupied=true;s->source_available=e->icon_available;strcpy(s->identity,e->path);s->used=c->tick;s->icon=*icon;
}
void plz_icon_cache_page_with_override(PlzIconCache*c,const PlzMenuLayout*l,const PlzEntry*const*e,PlzVisualEntry*v,size_t n,PlzIconRead read,PlzIconRead override,void*ctx){
 PlzIconJob job;if(!read||!plz_icon_cache_request(c,l,e,v,n,override!=NULL,&job))return;
 PlzIcon*icon=malloc(sizeof*icon);if(!icon)return;icon->w=icon->h=0;size_t bytes=0;
 bool custom=override&&override(ctx,&job.entry,c->input,sizeof c->input,&bytes)&&bytes<=sizeof c->input&&plz_icon_decode(c->input,bytes,icon);
 bytes=0;if(!custom&&job.entry.icon_available&&read(ctx,&job.entry,c->input,sizeof c->input,&bytes)&&bytes<=sizeof c->input)plz_icon_decode(c->input,bytes,icon);
 plz_icon_cache_publish(c,&job,icon);free(icon);plz_icon_cache_bind(c,l,e,v,n);
}
void plz_icon_cache_page(PlzIconCache*c,const PlzMenuLayout*l,const PlzEntry *const *e,PlzVisualEntry*v,size_t n,PlzIconRead read,void*ctx){plz_icon_cache_page_with_override(c,l,e,v,n,read,NULL,ctx);}
