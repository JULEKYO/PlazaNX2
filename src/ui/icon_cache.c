/* SPDX-License-Identifier: ISC */
#include "icon_cache.h"
#include <stdlib.h>
#include <string.h>
#define INPUT_LIMIT (256u*1024u)
typedef struct {char identity[PLZ_PATH_CAP];PlzIcon icon;uint64_t used;bool occupied,source_available;} Slot;
struct PlzIconCache {Slot slot[PLZ_ICON_CACHE_SLOTS];unsigned char input[INPUT_LIMIT];uint64_t tick;};
PlzIconCache*plz_icon_cache_new(void){return calloc(1,sizeof(PlzIconCache));}
void plz_icon_cache_clear(PlzIconCache*c){if(c)memset(c,0,sizeof*c);}
void plz_icon_cache_free(PlzIconCache*c){free(c);}
static Slot*find(PlzIconCache*c,const char*identity){for(size_t i=0;i<PLZ_ICON_CACHE_SLOTS;i++)if(c->slot[i].occupied&&!strcmp(identity,c->slot[i].identity))return &c->slot[i];return NULL;}
static Slot*victim(PlzIconCache*c){Slot*old=&c->slot[0];for(size_t i=0;i<PLZ_ICON_CACHE_SLOTS;i++){Slot*s=&c->slot[i];if(!s->occupied)return s;if(s->used<old->used)old=s;}return old;}
void plz_icon_cache_page_with_override(PlzIconCache*c,const PlzMenuLayout*l,const PlzEntry*const*e,PlzVisualEntry*v,size_t n,PlzIconRead read,PlzIconRead override,void*ctx){
 if(!c||!l||!e||!v||!read||l->start>n)return;
 size_t count=l->visible;if(count>n-l->start)count=n-l->start;
 if(!count)return;
 if(++c->tick==0){plz_icon_cache_clear(c);c->tick=1;}
 const PlzEntry*missing=NULL;
 for(size_t j=0;j<count;j++){
  size_t i=l->start+j;v[i].icon_rgba=NULL;v[i].icon_w=v[i].icon_h=0;
  if(!e[i]||(!e[i]->icon_available&&!override))continue;
  Slot*s=find(c,e[i]->path);if(s&&s->source_available!=e[i]->icon_available){s->occupied=false;s=NULL;}if(s)s->used=c->tick;else if(!missing)missing=e[i];
 }
 if(missing){
  Slot*s=victim(c);s->occupied=true;s->source_available=missing->icon_available;strcpy(s->identity,missing->path);s->used=c->tick;s->icon.w=s->icon.h=0;
  size_t bytes=0;
  bool custom=override&&override(ctx,missing,c->input,sizeof c->input,&bytes)&&bytes<=sizeof c->input&&plz_icon_decode(c->input,bytes,&s->icon);
  bytes=0;if(!custom&&missing->icon_available&&read(ctx,missing,c->input,sizeof c->input,&bytes)&&bytes<=sizeof c->input)plz_icon_decode(c->input,bytes,&s->icon);
 }
 for(size_t j=0;j<count;j++){
  size_t i=l->start+j;if(!e[i]||(!e[i]->icon_available&&!override))continue;
  Slot*s=find(c,e[i]->path);if(s&&s->icon.w&&s->icon.h){v[i].icon_rgba=s->icon.rgba;v[i].icon_w=s->icon.w;v[i].icon_h=s->icon.h;}
 }
}

void plz_icon_cache_page(PlzIconCache*c,const PlzMenuLayout*l,const PlzEntry *const *e,PlzVisualEntry*v,size_t n,PlzIconRead read,void*ctx){plz_icon_cache_page_with_override(c,l,e,v,n,read,NULL,ctx);}
