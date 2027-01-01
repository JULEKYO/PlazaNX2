/* SPDX-License-Identifier: ISC */
#include "icon_cache.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void){
 PlzIconCache*c=plz_icon_cache_new();assert(c);PlzEntry a={.path="sdmc:/switch/a.nro",.kind=PLZ_HOME_BREW,.icon_available=true};PlzEntry b={.path="sdmc:/switch/b.nro",.kind=PLZ_HOME_BREW,.icon_available=false};
 PlzIconJob j;assert(plz_icon_cache_state(c,&a)==PLZ_ICON_NOT_REQUESTED);assert(plz_icon_cache_request_entry(c,&a,true,&j));assert(plz_icon_cache_state(c,&a)==PLZ_ICON_QUEUED);
 plz_icon_cache_mark_loading(c,&j);assert(plz_icon_cache_state(c,&a)==PLZ_ICON_LOADING);
 plz_icon_cache_publish_result(c,&j,NULL,true);assert(plz_icon_cache_state(c,&a)==PLZ_ICON_FAILED);
 plz_icon_cache_clock(c,999);assert(!plz_icon_cache_request_entry(c,&a,true,&j));
 plz_icon_cache_clock(c,1000);assert(plz_icon_cache_request_entry(c,&a,true,&j));plz_icon_cache_publish_result(c,&j,NULL,true);
 plz_icon_cache_clock(c,3000);assert(plz_icon_cache_request_entry(c,&a,true,&j));plz_icon_cache_publish_result(c,&j,NULL,true);
 plz_icon_cache_clock(c,10000);assert(!plz_icon_cache_request_entry(c,&a,true,&j));assert(plz_icon_cache_state(c,&a)==PLZ_ICON_FAILED);
 assert(plz_icon_cache_reload_entry(c,&a));assert(plz_icon_cache_request_entry(c,&a,true,&j)&&j.force_refresh);
 PlzIconJob stale=j;assert(plz_icon_cache_reload_entry(c,&a));assert(plz_icon_cache_request_entry(c,&a,true,&j)&&j.force_refresh);plz_icon_cache_publish(c,&stale,NULL);assert(plz_icon_cache_state(c,&a)==PLZ_ICON_QUEUED);
 PlzIcon icon={.w=1,.h=1};icon.rgba[0]=255;plz_icon_cache_publish(c,&j,&icon);assert(plz_icon_cache_state(c,&a)==PLZ_ICON_READY);
 assert(plz_icon_cache_request_entry(c,&b,true,&j));plz_icon_cache_publish_result(c,&j,NULL,true);assert(plz_icon_cache_state(c,&b)==PLZ_ICON_FAILED);
 PlzMenuLayout l={.visible=2};const PlzEntry*e[]={&a,&b};PlzIconProgress p;plz_icon_cache_progress(c,&l,e,2,&p);assert(p.ready==1&&p.failed==1&&p.queued==0);
 plz_icon_cache_free(c);puts("PASS icon five states, bounded transient retries, explicit single-entry bypass, stale publish rejection and real progress counts");
}
