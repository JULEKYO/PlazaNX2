/* SPDX-License-Identifier: ISC */
#include "diagnostics_view.h"
#include "../ui/showcase/monitor.inc"
#include "../ui/showcase/paint.h"
#include <inttypes.h>
#include <stdio.h>
#include <string.h>
static const char*const headings[]={"Library","Recognition and launch routes","Artwork and scanning","Performance and services","Recent errors","Safe recovery","Frame distribution (captured)","Per-core CPU (captured)","GPU and temperatures (captured)","Startup milestones (this session)"};
static const char*const recovery_names[]={"Refresh application library","Repair artwork cache","Open theme settings","Open audio settings"};
static const char*const recovery_desc[]={"Revalidate SD and installed metadata without touching applications or saves.","Rebuild only Plaza-owned cached artwork; original icons are preserved.","Select a built-in theme if a custom theme is missing or invalid.","Check enabled music, sound effects and volume levels."};
static const PlzDiagAction recovery_actions[]={PLZ_DIAG_ACTION_REFRESH_LIBRARY,PLZ_DIAG_ACTION_REPAIR_ARTWORK,PLZ_DIAG_ACTION_THEME_SETTINGS,PLZ_DIAG_ACTION_AUDIO_SETTINGS};
static const PlzRect back={44,22,150,46},export_button={1000,22,236,46},prev={44,608,180,48},next={1056,608,180,48};
static PlzRect recovery_row(size_t i){return (PlzRect){64,132+(int)i*108,1152,96};}
static bool inside(PlzRect r,int x,int y){return x>=r.x&&y>=r.y&&x<r.x+r.w&&y<r.y+r.h;}
void plz_diagnostics_view_init(PlzDiagnosticsView*v){if(v)memset(v,0,sizeof*v);}
void plz_diagnostics_view_monitor(PlzDiagnosticsView*v){plz_diagnostics_view_init(v);if(v){v->monitor=true;v->page=3;}}
/* Monitor reads as a standalone app: overview, hardware details, then
 * aggregate library/status pages. Recovery actions are not in its page map. */
static const unsigned monitor_order[]={3,6,7,8,9,0,1,2,4};
static unsigned monitor_page_index(unsigned page){for(unsigned i=0;i<sizeof monitor_order/sizeof monitor_order[0];i++)if(monitor_order[i]==page)return i;return 0;}
void plz_diagnostics_view_page(PlzDiagnosticsView*v,int d){if(!v)return;
 if(v->monitor){unsigned i=monitor_page_index(v->page),n=sizeof monitor_order/sizeof monitor_order[0];if(d<0&&i)i--;else if(d>0&&i+1<n)i++;v->page=monitor_order[i];return;}
 if(d<0&&v->page)v->page--;else if(d>0&&v->page+1<PLZ_DIAGNOSTICS_PAGES)v->page++;
}
void plz_diagnostics_view_move(PlzDiagnosticsView*v,int d){if(!v||v->monitor||v->page!=5)return;if(d<0&&v->recovery_selected)v->recovery_selected--;else if(d>0&&v->recovery_selected+1<4)v->recovery_selected++;}
PlzDiagAction plz_diagnostics_view_accept(const PlzDiagnosticsView*v){if(!v||v->monitor)return PLZ_DIAG_ACTION_NONE;return v->page==5&&v->recovery_selected<4?recovery_actions[v->recovery_selected]:PLZ_DIAG_ACTION_EXPORT;}
PlzDiagAction plz_diagnostics_view_touch(PlzDiagnosticsView*v,int x,int y){if(!v)return PLZ_DIAG_ACTION_NONE;if(inside(back,x,y))return PLZ_DIAG_ACTION_BACK;if(inside(export_button,x,y))return PLZ_DIAG_ACTION_EXPORT;if(inside(prev,x,y)){plz_diagnostics_view_page(v,-1);return PLZ_DIAG_ACTION_NONE;}if(inside(next,x,y)){plz_diagnostics_view_page(v,1);return PLZ_DIAG_ACTION_NONE;}if(!v->monitor&&v->page==5)for(unsigned i=0;i<4;i++)if(inside(recovery_row(i),x,y)){bool same=v->recovery_selected==i;v->recovery_selected=i;return same?recovery_actions[i]:PLZ_DIAG_ACTION_NONE;}return PLZ_DIAG_ACTION_NONE;}
static void text(const PlzPaint*p,PlzRect r,int size,uint32_t color,PlzTextAlign align,const char*s){p->text(p->ctx,r,size,color,align,s);}
static void button(const PlzPaint*p,PlzRect r,uint32_t bg,uint32_t fg,const char*s){p->rect(p->ctx,r,8,bg);text(p,(PlzRect){r.x+6,r.y+2,r.w-12,r.h-4},21,fg,PLZ_TEXT_CENTER,s);}
static void line(const PlzPaint*p,int y,uint32_t surface,uint32_t fg,const char*label,const char*value){p->rect(p->ctx,(PlzRect){64,y,1152,52},8,surface);text(p,(PlzRect){82,y+3,610,46},22,fg,PLZ_TEXT_LEFT,label);text(p,(PlzRect){700,y+3,498,46},21,fg,PLZ_TEXT_RIGHT,value);}
static void metric(const PlzPaint*p,const PlzDiagnostics*d,PlzDiagMetric m,int y,uint32_t surface,uint32_t fg){char value[40];plz_diagnostics_value_text(plz_diagnostics_get(d,m),value,sizeof value);line(p,y,surface,fg,plz_diagnostics_metric_name(m),value);}
/* Read-only app overview: original card layout, actual captured values only. */
static void monitor_card(const PlzPaint*p,PlzRect r,uint32_t surface,uint32_t fg,uint32_t accent,unsigned icon,const char*name,const char*value,const char*detail){
 p->rect(p->ctx,r,15,surface);
 fill(p,r.x+r.w-101,r.y+23,77,77,24,shade(surface,accent,36));
 symbol(p,icon,r.x+r.w-85,r.y+39,45,accent);
 fill(p,r.x+36,r.y+115,r.w-72,2,1,shade(surface,accent,49));
 text(p,(PlzRect){r.x+36,r.y+13,r.w-150,37},21,accent,PLZ_TEXT_LEFT,name);
 text(p,(PlzRect){r.x+36,r.y+48,r.w-150,66},45,fg,PLZ_TEXT_LEFT,value);
 text(p,(PlzRect){r.x+36,r.y+120,r.w-56,37},17,fg,PLZ_TEXT_LEFT,detail);
}
static void monitor_snapshot(const PlzDiagnostics*d,const PlzPaint*p,uint32_t surface,uint32_t fg,uint32_t accent){
 const PlzDiagHardware*h=&d->hardware;char value[64],detail[100];const PlzDiagFrameSummary*f=&h->frames;
 if(h->captured&&f->samples){snprintf(value,sizeof value,"%.2f FPS",f->fps_milli/1000.0);snprintf(detail,sizeof detail,"1%% low %.2f FPS | %u intervals",f->low1_fps_milli/1000.0,f->samples);}
 else{snprintf(value,sizeof value,"N/A");snprintf(detail,sizeof detail,"No captured frame intervals");}
 monitor_card(p,(PlzRect){64,132,564,174},surface,fg,surface==0x12283a?0x51e6ba:accent,ART_BRAND_SPEEDTEST,"Average FPS",value,detail);
 unsigned best=PLZ_DIAG_CPU_CORES;
 if(h->captured)for(unsigned i=0;i<PLZ_DIAG_CPU_CORES;i++){const PlzDiagCore*c=&h->core[i];if(c->permission_known&&c->permitted&&c->samples&&(best==PLZ_DIAG_CPU_CORES||c->average_tenths>h->core[best].average_tenths))best=i;}
 if(best<PLZ_DIAG_CPU_CORES){const PlzDiagCore*c=&h->core[best];snprintf(value,sizeof value,"%.1f%%",c->average_tenths/10.0);snprintf(detail,sizeof detail,"Core %u | %u valid samples",best,c->samples);}
 else{snprintf(value,sizeof value,"N/A");snprintf(detail,sizeof detail,"No permitted CPU samples");}
 monitor_card(p,(PlzRect){652,132,564,174},surface,fg,surface==0x12283a?0x94baff:accent,ART_CPU,"Highest captured core average",value,detail);
 if(h->captured&&h->gpu.known){snprintf(value,sizeof value,"%.3f ms",h->gpu.elapsed_ns/1e6);snprintf(detail,sizeof detail,"Query elapsed | %u frames old",h->gpu.frames_ago);}
 else{snprintf(value,sizeof value,"N/A");snprintf(detail,sizeof detail,"No completed GPU elapsed query");}
 monitor_card(p,(PlzRect){64,326,564,174},surface,fg,surface==0x12283a?0xce9aff:accent,ART_WAVE_SINE,"GPU time (not utilization)",value,detail);
 if(h->captured&&h->temperature[0].known){snprintf(value,sizeof value,"%.2f C",h->temperature[0].milli_celsius/1000.0);snprintf(detail,sizeof detail,"Reported SoC sensor");}
 else{snprintf(value,sizeof value,"N/A");snprintf(detail,sizeof detail,"No supported SoC sensor reading");}
 monitor_card(p,(PlzRect){652,326,564,174},surface,fg,surface==0x12283a?0xffb77d:accent,ART_TEMPERATURE,"SoC temperature",value,detail);
 char resolution[48];if(d->resolution_known&&d->width&&d->height&&d->width<=8192&&d->height<=8192)snprintf(resolution,sizeof resolution,"%u x %u",d->width,d->height);else snprintf(resolution,sizeof resolution,"N/A");
 snprintf(detail,sizeof detail,"Rendering: %s  |  Audio: %s",resolution,plz_diagnostics_audio_name(d->audio));
 text(p,(PlzRect){64,515,1152,28},20,fg,PLZ_TEXT_LEFT,detail);
 text(p,(PlzRect){64,548,1152,40},19,fg,PLZ_TEXT_LEFT,"Captured at opening. Reopen after testing a workload. L/R for detailed pages.");
}
/* Original read-only graph, same measured frame samples in both units.
 * Heights use 64-bit products; the scale includes the real peak, never clips.
 * Variable duration between samples is disclosed, not a resampled trace. */
static uint32_t history_color(uint32_t surface,uint32_t fg){
 uint32_t out=0;for(unsigned bit=0;bit<24;bit+=8)out|=((((surface>>bit)&255u)*9+((fg>>bit)&255u))/10)<<bit;return out;
}
static uint64_t history_value(uint32_t us,bool fps){return !us?0:fps?UINT64_C(1000000000)/us:us;}
static void history_graph(const PlzPaint*p,const PlzDiagFrameHistory*h,int left,int width,bool fps,uint32_t surface,uint32_t fg,uint32_t accent){
 const int top=251,height=194,bottom=top+height;
 uint64_t ceiling=fps?60000u:33333u;
 for(unsigned i=0;i<h->samples;i++){uint64_t value=history_value(h->interval_us[i],fps);if(value>ceiling)ceiling=value;}
 p->rect(p->ctx,(PlzRect){left,top,width,height},0,history_color(surface,fg));
 for(unsigned i=0;i<h->samples;i++){
  uint64_t value=history_value(h->interval_us[i],fps);if(!value)continue;
  int x=left+(int)((uint64_t)i*width/h->samples),x2=left+(int)((uint64_t)(i+1)*width/h->samples);
  int high=(int)(value*height/ceiling);if(high<1)high=1;
  p->rect(p->ctx,(PlzRect){x,bottom-high,x2-x>2?x2-x-1:1,high},0,accent);
 }
 uint32_t budget[2]={fps?60000u:16667u,fps?30000u:33333u};
 for(unsigned i=0;i<2;i++){int y=bottom-(int)((uint64_t)budget[i]*height/ceiling);if(y>=top&&y<bottom)p->rect(p->ctx,(PlzRect){left,y,width,1},0,fg);}
 char label[80];snprintf(label,sizeof label,"%s | scale 0 - %.2f%s",fps?"Interval FPS":"Frame time",ceiling/1000.0,fps?" FPS":" ms");
 text(p,(PlzRect){left,215,width,30},18,fg,PLZ_TEXT_LEFT,label);
 text(p,(PlzRect){left,451,width,27},17,fg,PLZ_TEXT_LEFT,fps?"Guides: 60 / 30 FPS":"Guides: 16.667 / 33.333 ms");
}
static void monitor_frames(const PlzDiagnostics*d,const PlzPaint*p,uint32_t surface,uint32_t fg,uint32_t accent){
 const PlzDiagFrameHistory*h=&d->hardware.history;const PlzDiagFrameSummary*f=&d->hardware.frames;
 p->rect(p->ctx,(PlzRect){64,132,1152,376},15,surface);
 char label[128];text(p,(PlzRect){86,140,1108,34},22,fg,PLZ_TEXT_LEFT,"Frame history / recent intervals before opening");
 if(!d->hardware.captured||!h->samples||h->samples>PLZ_DIAG_HISTORY_WINDOW||!h->peak_us||!h->total_us){
  text(p,(PlzRect){86,202,1108,90},27,fg,PLZ_TEXT_CENTER,"N/A - no captured frame intervals");
  text(p,(PlzRect){86,292,1108,45},19,fg,PLZ_TEXT_CENTER,"Return to Home, use the launcher, then reopen.");
 }else{
  snprintf(label,sizeof label,"%u intervals | %.3f sec total | %.2f FPS from elapsed time",h->samples,h->total_us/1e6,1e6*(double)h->samples/h->total_us);
  text(p,(PlzRect){86,177,1108,34},20,fg,PLZ_TEXT_LEFT,label);
  history_graph(p,h,86,538,false,surface,fg,accent);
  history_graph(p,h,656,538,true,surface,fg,accent);
  text(p,(PlzRect){86,479,1108,24},17,fg,PLZ_TEXT_CENTER,"Oldest > newest | FPS = 1 / elapsed interval (not panel refresh rate)");
 }
 if(d->hardware.captured&&f->samples){snprintf(label,sizeof label,"Distribution (%u): p50 %.2f | p95 %.2f | p99 %.2f | peak %.2f ms",f->samples,f->p50_us/1000.0,f->p95_us/1000.0,f->p99_us/1000.0,f->peak_us/1000.0);text(p,(PlzRect){64,515,1152,26},20,fg,PLZ_TEXT_LEFT,label);snprintf(label,sizeof label,"Average %.2f | 1%% low %.2f FPS | Slow >16.667 ms: %u",f->fps_milli/1000.0,f->low1_fps_milli/1000.0,f->slow60);text(p,(PlzRect){64,543,1152,24},20,fg,PLZ_TEXT_LEFT,label);}
 text(p,(PlzRect){64,573,1152,24},17,fg,PLZ_TEXT_LEFT,"One sample per accepted completed-frame interval, not fixed time. Frozen at opening; reopen to refresh.");
}
static const char*export_text(PlzDiagExport s){switch(s){case PLZ_DIAG_EXPORT_OK:return "Diagnostic log saved to Plaza config";case PLZ_DIAG_EXPORT_FULL:return "No free diagnostic filename; existing logs preserved";case PLZ_DIAG_EXPORT_INVALID:return "Export unavailable; invalid destination or data";case PLZ_DIAG_EXPORT_IO:return "Diagnostic export failed";}return "Export unavailable";}
void plz_diagnostics_view_paint(const PlzDiagnosticsView*v,const PlzDiagnostics*d,const PlzPaint*p,PlzStyle st,const PlzCustomColors*pal){
 if(!v||!d||!p||!p->rect||!p->text)return;
 unsigned page=v->page<PLZ_DIAGNOSTICS_PAGES?v->page:0;uint32_t bg=plz_theme_color(st,pal,PLZ_BG),surface=plz_theme_color(st,pal,PLZ_SURFACE),fg=plz_theme_color(st,pal,PLZ_TEXT),accent=plz_theme_color(st,pal,PLZ_ACCENT);
 if(!pal||!pal->mask){if(v->monitor){bg=0x081521;surface=0x12283a;fg=0xf2fbff;accent=0x51e6ba;}}
 p->rect(p->ctx,(PlzRect){0,0,1280,720},0,bg);button(p,back,surface,fg,"Back");button(p,export_button,surface,fg,v->monitor?"Export report":"Export log");text(p,(PlzRect){207,20,782,50},31,fg,PLZ_TEXT_CENTER,v->monitor?"System Monitor / Read-only":"Plaza-NX2 / Diagnostics");text(p,(PlzRect){64,78,1152,42},27,fg,PLZ_TEXT_LEFT,v->monitor&&page==3?"Hardware snapshot":v->monitor&&page==6?"Frame history (captured)":headings[page]);
 if(v->monitor&&page==3)monitor_snapshot(d,p,surface,fg,accent);
 else if(page==0){PlzDiagMetric m[]={PLZ_DIAG_INDEXED,PLZ_DIAG_HOMEBREW,PLZ_DIAG_NUP,PLZ_DIAG_ARCHIVES,PLZ_DIAG_INSTALLED};for(size_t i=0;i<sizeof m/sizeof*m;i++)metric(p,d,m[i],132+(int)i*60,surface,fg);text(p,(PlzRect){64,468,1152,58},21,fg,PLZ_TEXT_LEFT,"Indexed counts include cached entries; they do not prove current recognition or launch support.");text(p,(PlzRect){64,530,1152,45},20,fg,PLZ_TEXT_LEFT,v->monitor?"Aggregate counts only. No application identities or paths.":"Only aggregate data appears in the export. No application identities or paths.");}
 else if(page==1){PlzDiagMetric m[]={PLZ_DIAG_NUP_RECOGNIZED,PLZ_DIAG_NUP_METADATA,PLZ_DIAG_NUP_UNKNOWN,PLZ_DIAG_SWITCH1,PLZ_DIAG_SWITCH2,PLZ_DIAG_STANDARD_LAUNCH_SUPPORTED,PLZ_DIAG_INSTALLED_SOURCE};for(size_t i=0;i<sizeof m/sizeof*m;i++)metric(p,d,m[i],132+(int)i*60,surface,fg);text(p,(PlzRect){64,556,1152,36},20,fg,PLZ_TEXT_LEFT,"NUP direct launch is not supported here. Inventory or metadata does not prove compatibility.");}
 else if(page==2){PlzDiagMetric m[]={PLZ_DIAG_CACHE_RECORDS,PLZ_DIAG_CACHE_BYTES,PLZ_DIAG_ICON_PENDING,PLZ_DIAG_ICON_FAILED,PLZ_DIAG_METADATA_CACHE_HITS,PLZ_DIAG_SCAN_VISITED,PLZ_DIAG_SCAN_CANDIDATES};for(size_t i=0;i<sizeof m/sizeof*m;i++)metric(p,d,m[i],132+(int)i*60,surface,fg);text(p,(PlzRect){64,556,1152,36},20,fg,PLZ_TEXT_LEFT,d->cache_partial?"Artwork cache measurement is partial; reported bytes are not a complete total.":"Artwork cache counts only measured Plaza-owned files. Unavailable means not measured.");}
 else if(page==3){char value[100];if(d->resolution_known&&d->width&&d->height&&d->width<=8192&&d->height<=8192)snprintf(value,sizeof value,"%u x %u",d->width,d->height);else snprintf(value,sizeof value,"Unavailable");line(p,132,surface,fg,"Rendering resolution",value);
  for(unsigned i=0;i<PLZ_DIAG_TIMING_COUNT;i++){PlzDiagTiming t;if(plz_diagnostics_timing_get(d,(PlzDiagTimingKind)i,&t))snprintf(value,sizeof value,"%" PRIu64 " / %" PRIu64 " / %" PRIu64 " us (%u)",t.last_us,t.total_us/t.samples,t.max_us,t.samples);else snprintf(value,sizeof value,"Unavailable");line(p,192+(int)i*54,surface,fg,plz_diagnostics_timing_name((PlzDiagTimingKind)i),value);}
  line(p,408,surface,fg,"Theme validation",plz_diagnostics_theme_name(d->theme));line(p,462,surface,fg,"Audio",plz_diagnostics_audio_name(d->audio));line(p,516,surface,fg,"BreRun ordinary route",plz_diagnostics_brerun_name(d->brerun));text(p,(PlzRect){64,572,1152,24},17,fg,PLZ_TEXT_LEFT,"Timing format: last / mean / peak (samples), microseconds. No estimated FPS.");}
 else if(page==4){size_t n=d->errors_count<=PLZ_DIAG_ERRORS?d->errors_count:0;if(!n)line(p,132,surface,fg,"Recent generic errors","None recorded");for(size_t i=0;i<n;i++){PlzDiagError e=d->errors[n-1-i];char value[32];snprintf(value,sizeof value,"%u occurrence%s",e.occurrences,e.occurrences==1?"":"s");line(p,132+(int)i*55,surface,fg,plz_diagnostics_error_name(e.code),value);}text(p,(PlzRect){64,572,1152,24},17,fg,PLZ_TEXT_LEFT,"Only fixed generic error codes are recorded; no private service response text.");}
 else if(page==5){for(unsigned i=0;i<4;i++){PlzRect r=recovery_row(i);bool selected=i==v->recovery_selected;p->rect(p->ctx,r,10,selected?accent:surface);if(selected)p->rect(p->ctx,(PlzRect){r.x+4,r.y+4,r.w-8,r.h-8},8,surface);char title[96];snprintf(title,sizeof title,"%s%s",selected?"> ":"",recovery_names[i]);text(p,(PlzRect){r.x+20,r.y+7,r.w-40,41},24,fg,PLZ_TEXT_LEFT,title);text(p,(PlzRect){r.x+20,r.y+49,r.w-40,40},20,fg,PLZ_TEXT_LEFT,recovery_desc[i]);}}
 else if(v->monitor&&page==6)monitor_frames(d,p,surface,fg,accent);
 else if(page==6){PlzDiagFrameSummary f=d->hardware.frames;char value[100];if(!d->hardware.captured||!f.samples)line(p,132,surface,fg,"Frame distribution","N/A - no captured intervals");else{
  snprintf(value,sizeof value,"%u intervals",f.samples);line(p,132,surface,fg,"Latest bounded window",value);
  snprintf(value,sizeof value,"%.3f / %.3f / %.3f ms",f.p50_us/1000.0,f.p95_us/1000.0,f.p99_us/1000.0);line(p,186,surface,fg,"p50 / p95 / p99",value);
  snprintf(value,sizeof value,"%.3f / %.3f ms",f.mean_us/1000.0,f.peak_us/1000.0);line(p,240,surface,fg,"Mean / peak frame time",value);
  snprintf(value,sizeof value,"%.2f / %.2f FPS",f.fps_milli/1000.0,f.low1_fps_milli/1000.0);line(p,294,surface,fg,"Average / 1% low FPS",value);
  snprintf(value,sizeof value,"%u / %u",f.slow60,f.slow30);line(p,348,surface,fg,"Slow frames >16.667 / >33.333 ms",value);}
  text(p,(PlzRect){64,430,1152,36},20,fg,PLZ_TEXT_LEFT,"Nearest-rank percentiles. 1% low uses mean time of slowest ceil(1% of intervals).");
  text(p,(PlzRect){64,476,1152,36},20,fg,PLZ_TEXT_LEFT,v->monitor?"Snapshot captured when opening System Monitor. Reopen after testing a workload.":"Snapshot frozen when opening Diagnostics. Reopen after testing a workload.");}
 else if(page==7){for(unsigned i=0;i<PLZ_DIAG_CPU_CORES;i++){PlzDiagCore c=d->hardware.core[i];char name[32],value[100];snprintf(name,sizeof name,"CPU core %u",i);
  if(c.permission_known&&!c.permitted)snprintf(value,sizeof value,"Not permitted");else if(c.permission_known&&c.samples)snprintf(value,sizeof value,"%.1f%% / %.1f%% (%u)",c.average_tenths/10.0,c.peak_tenths/10.0,c.samples);else snprintf(value,sizeof value,"N/A");line(p,132+(int)i*54,surface,fg,name,value);}
  text(p,(PlzRect){64,572,1152,24},17,fg,PLZ_TEXT_LEFT,"Mean / peak system idle-counter-derived usage (valid samples); enable performance overlay for sampling.");}
 else if(page==8){PlzDiagGpu g=d->hardware.gpu;char value[100];if(g.known)snprintf(value,sizeof value,"%.3f ms (%u frames old)",g.elapsed_ns/1e6,g.frames_ago);else snprintf(value,sizeof value,"N/A");line(p,132,surface,fg,"GPU elapsed query (not utilization)",value);
  static const char*const temp_names[]={"SoC sensor","PCB sensor","Skin sensor","Battery sensor"};
  for(unsigned i=0;i<PLZ_DIAG_TEMP_COUNT;i++){PlzDiagTemperature t=d->hardware.temperature[i];if(t.known)snprintf(value,sizeof value,"%.3f C",t.milli_celsius/1000.0);else snprintf(value,sizeof value,"N/A");line(p,186+(int)i*54,surface,fg,temp_names[i],value);}
  text(p,(PlzRect){64,460,1152,36},20,fg,PLZ_TEXT_LEFT,"Actual supported sensor and GPU query values only. No GPU temperature estimate.");}
 else if(page==9){
  static const struct {PlzDiagMetric metric;const char*label;} row[]={
   {PLZ_DIAG_STARTUP_CACHED_ROWS,"Cached indexed rows at opening"},
   {PLZ_DIAG_STARTUP_FIRST_PRESENT_US,"First successful present return"},
   {PLZ_DIAG_STARTUP_INPUT_CYCLE_US,"First input cycle completed"},
   {PLZ_DIAG_STARTUP_NONEMPTY_PRESENT_US,"First indexed Home tile presented"},
   {PLZ_DIAG_STARTUP_BUTTON_DISPATCH_US,"First button dispatched"},
   {PLZ_DIAG_STARTUP_HOME_ACTION_US,"First observed Home action"},
   {PLZ_DIAG_STARTUP_QUICK_COMPLETE_US,"Original quick discovery complete"}};
  for(unsigned i=0;i<sizeof row/sizeof row[0];i++){PlzDiagValue value=plz_diagnostics_get(d,row[i].metric);char formatted[64];if(!value.known)snprintf(formatted,sizeof formatted,"N/A");else if(i==0)snprintf(formatted,sizeof formatted,"%" PRIu64,value.value);else snprintf(formatted,sizeof formatted,"%" PRIu64 ".%03" PRIu64 " ms",value.value/1000,value.value%1000);line(p,128+(int)i*54,surface,fg,row[i].label,formatted);}
  text(p,(PlzRect){64,511,1152,28},18,fg,PLZ_TEXT_LEFT,"From main entry; present return is not physical panel scanout.");
  text(p,(PlzRect){64,540,1152,28},18,fg,PLZ_TEXT_LEFT,"Home action: input-associated focus, folder or screen change. Not every valid button.");
  text(p,(PlzRect){64,569,1152,28},18,fg,PLZ_TEXT_LEFT,"Quick discovery: initial bounded SD roots only; not full SD or installed titles.");
 }
 char status[96];unsigned pos=v->monitor?monitor_page_index(page):page,total=v->monitor?sizeof monitor_order/sizeof monitor_order[0]:PLZ_DIAGNOSTICS_PAGES;snprintf(status,sizeof status,"Page %u of %u",pos+1,total);button(p,prev,surface,fg,pos?"< Previous":"First page");button(p,next,surface,fg,pos+1<total?"Next >":"Last page");text(p,(PlzRect){240,608,800,24},20,fg,PLZ_TEXT_CENTER,status);if(v->export_attempted)text(p,(PlzRect){240,633,800,24},17,fg,PLZ_TEXT_CENTER,export_text(v->export_status));
 text(p,(PlzRect){44,666,1192,36},20,fg,PLZ_TEXT_CENTER,v->monitor?"X Export report   B Back   L/R Page   | Measured values only":page==5?"A Select recovery action   X Export log   B Back   L/R Page":"A / X Export log   B Back   L/R Page");
}
