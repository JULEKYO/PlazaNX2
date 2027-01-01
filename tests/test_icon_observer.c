/* SPDX-License-Identifier: ISC */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "icon_cache.h"
typedef struct {const PlzIcon* ptr[PLZ_ICON_CACHE_SLOTS];unsigned char sample[PLZ_ICON_CACHE_SLOTS];unsigned publish,remove;} Trace;
static void observer(void*ctx,const PlzIcon*i,bool published){Trace*t=ctx;for(unsigned n=0;n<PLZ_ICON_CACHE_SLOTS;n++)if(t->ptr[n]==i){assert(!published);assert(t->sample[n]==i->rgba[0]);t->ptr[n]=NULL;t->remove++;return;}assert(published);for(unsigned n=0;n<PLZ_ICON_CACHE_SLOTS;n++)if(!t->ptr[n]){t->ptr[n]=i;t->sample[n]=i->rgba[0];t->publish++;return;}assert(0);}
int main(void){PlzIconCache*c=plz_icon_cache_new();PlzIcon*i=calloc(1,sizeof*i);assert(c&&i);i->w=i->h=1;Trace t={0};plz_icon_cache_observe(c,observer,&t);PlzEntry e={0};e.kind=PLZ_HOME_BREW;e.icon_available=true;for(unsigned n=0;n<PLZ_ICON_CACHE_SLOTS+4;n++){snprintf(e.path,sizeof e.path,"sdmc:/switch/icon%u.nro",n);PlzIconJob job;assert(plz_icon_cache_request_entry(c,&e,true,&job));i->rgba[0]=(unsigned char)n;plz_icon_cache_publish(c,&job,i);}assert(t.publish==44&&t.remove==4);assert(plz_icon_cache_reload_entry(c,&e));assert(t.remove==5);PlzIconJob job;assert(plz_icon_cache_request_entry(c,&e,true,&job));i->rgba[0]=77;plz_icon_cache_publish(c,&job,i);assert(t.publish==45);plz_icon_cache_clear(c);assert(t.remove==45);plz_icon_cache_publish(c,&job,i);assert(t.publish==45);assert(plz_icon_cache_request_entry(c,&e,true,&job));plz_icon_cache_publish(c,&job,i);assert(t.publish==46);plz_icon_cache_free(c);assert(t.remove==46);free(i);puts("Icon slot observer forget-before-overwrite, eviction, reload, stale generation and free PASS");}
