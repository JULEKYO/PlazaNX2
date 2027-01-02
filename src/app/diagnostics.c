/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "diagnostics.h"
#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <stdarg.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#define EXPORT_LIMIT 128u
#define DIAG_TIME_MAX_US UINT64_C(600000000)
static const char*const metric_names[]={"Indexed library entries","Indexed homebrew","Indexed NUP files","Indexed other archives","Indexed installed titles","NUP recognized in current scan","NUP validated metadata","Indexed NUP unknown platform","Indexed Switch 1 metadata","Indexed Switch 2 metadata","Standard supported launch routes","Installed OS source records","Artwork cache records","Artwork cache bytes","Pending icon loads","Failed artwork loads (visible page)","Metadata cache hits","SD entries visited","SD candidates consumed","Startup cached rows before discovery","Startup first successful present (us)","Startup first input cycle completed (us)","Startup first visible indexed Home tile present (us)","Startup first button dispatched (us)","Startup first observed Home action (us)","Startup original quick discovery complete (us)"};
static const char*const timing_names[]={"Frame","Paint","Scan consumption","Present"};
static const char*const error_names[]={"None","SD scan partial or unavailable","Artwork load failed","Theme validation failed","Audio service unavailable","Audio playback error","BreRun route unavailable","Launch rejected","Configuration I/O failed","Diagnostic export failed"};
static const char*const theme_names[]={"Not checked","Valid","Missing","Invalid","I/O unavailable"};
static const char*const audio_names[]={"Unavailable / not measured","Disabled","Starting","Playing","Service unavailable","Playback error"};
static const char*const brerun_names[]={"Not checked","Ordinary homebrew route found","No ordinary route found","Unavailable"};
const char*plz_diagnostics_metric_name(PlzDiagMetric m){return (unsigned)m<PLZ_DIAG_METRIC_COUNT?metric_names[m]:"Unknown metric";}
const char*plz_diagnostics_timing_name(PlzDiagTimingKind k){return (unsigned)k<PLZ_DIAG_TIMING_COUNT?timing_names[k]:"Unknown timing";}
const char*plz_diagnostics_error_name(PlzDiagErrorCode c){return (unsigned)c<PLZ_DIAG_ERR_COUNT?error_names[c]:"Unknown generic error";}
const char*plz_diagnostics_theme_name(PlzDiagTheme s){return (unsigned)s<sizeof theme_names/sizeof*theme_names?theme_names[s]:theme_names[0];}
const char*plz_diagnostics_audio_name(PlzDiagAudio s){return (unsigned)s<sizeof audio_names/sizeof*audio_names?audio_names[s]:audio_names[0];}
const char*plz_diagnostics_brerun_name(PlzDiagBreRun s){return (unsigned)s<sizeof brerun_names/sizeof*brerun_names?brerun_names[s]:brerun_names[0];}
void plz_diagnostics_init(PlzDiagnostics*d){if(d)memset(d,0,sizeof*d);}
static bool metric_valid(PlzDiagMetric m,uint64_t v){if((unsigned)m>=PLZ_DIAG_METRIC_COUNT)return false;if(m<=PLZ_DIAG_STANDARD_LAUNCH_SUPPORTED)return v<=PLZ_LIBRARY_MAX;if(m==PLZ_DIAG_STARTUP_CACHED_ROWS)return v<=PLZ_LIBRARY_MAX;if(m>=PLZ_DIAG_STARTUP_FIRST_PRESENT_US)return v<=DIAG_TIME_MAX_US;if(m==PLZ_DIAG_INSTALLED_SOURCE||m==PLZ_DIAG_ICON_PENDING)return v<=PLZ_LIBRARY_MAX;if(m==PLZ_DIAG_CACHE_RECORDS)return v<=1024;return true;}
bool plz_diagnostics_set(PlzDiagnostics*d,PlzDiagMetric m,bool known,uint64_t v){if(!d||(unsigned)m>=PLZ_DIAG_METRIC_COUNT)return false;if(!known||!metric_valid(m,v)){d->metrics[m]=(PlzDiagValue){false,0};return !known;}d->metrics[m]=(PlzDiagValue){true,v};return true;}
PlzDiagValue plz_diagnostics_get(const PlzDiagnostics*d,PlzDiagMetric m){if(!d||(unsigned)m>=PLZ_DIAG_METRIC_COUNT)return (PlzDiagValue){0};PlzDiagValue v=d->metrics[m];return v.known&&metric_valid(m,v.value)?v:(PlzDiagValue){0};}
void plz_diagnostics_library(PlzDiagnostics*d,const PlzLibrary*l){if(!d)return;const PlzDiagMetric reset[]={PLZ_DIAG_INDEXED,PLZ_DIAG_HOMEBREW,PLZ_DIAG_NUP,PLZ_DIAG_ARCHIVES,PLZ_DIAG_INSTALLED,PLZ_DIAG_NUP_UNKNOWN,PLZ_DIAG_SWITCH1,PLZ_DIAG_SWITCH2};for(size_t i=0;i<sizeof reset/sizeof*reset;i++)(void)plz_diagnostics_set(d,reset[i],l!=NULL,0);if(!l)return;
 for(size_t i=0;i<plz_entry_count(l);i++){const PlzEntry*e=plz_entry_at(l,i);if(!e)continue;if((e->kind==PLZ_NUP_INVENTORY||e->kind==PLZ_ARCHIVE_INVENTORY)&&!plz_inventory_path_allowed(e->path))continue;
  d->metrics[PLZ_DIAG_INDEXED].value++;
  switch(e->kind){case PLZ_HOME_BREW:d->metrics[PLZ_DIAG_HOMEBREW].value++;break;case PLZ_NUP_INVENTORY:d->metrics[PLZ_DIAG_NUP].value++;if(e->platform==PLZ_PLATFORM_UNKNOWN)d->metrics[PLZ_DIAG_NUP_UNKNOWN].value++;break;case PLZ_ARCHIVE_INVENTORY:d->metrics[PLZ_DIAG_ARCHIVES].value++;break;case PLZ_INSTALLED_TITLE:d->metrics[PLZ_DIAG_INSTALLED].value++;break;case PLZ_ROM_SHORTCUT:break;}
  if(e->kind!=PLZ_HOME_BREW&&e->platform==PLZ_PLATFORM_SWITCH1)d->metrics[PLZ_DIAG_SWITCH1].value++;else if(e->kind!=PLZ_HOME_BREW&&e->platform==PLZ_PLATFORM_SWITCH2)d->metrics[PLZ_DIAG_SWITCH2].value++;
 }
}
bool plz_diagnostics_resolution(PlzDiagnostics*d,bool known,unsigned w,unsigned h){if(!d)return false;d->resolution_known=false;d->width=d->height=0;if(!known)return true;if(w<1||h<1||w>8192||h>8192)return false;d->resolution_known=true;d->width=w;d->height=h;return true;}
bool plz_diagnostics_timing_add(PlzDiagnostics*d,PlzDiagTimingKind k,uint64_t us){if(!d||(unsigned)k>=PLZ_DIAG_TIMING_COUNT||us>DIAG_TIME_MAX_US||(k==PLZ_DIAG_FRAME&&!us))return false;
 if(k==PLZ_DIAG_FRAME){d->frame_ring[d->frame_next]=(uint32_t)us;d->frame_next=(d->frame_next+1)%PLZ_DIAG_FRAME_WINDOW;if(d->frame_count<PLZ_DIAG_FRAME_WINDOW)d->frame_count++;}
 PlzDiagTiming*t=&d->timing[k];if(t->samples>=PLZ_DIAG_TIMING_WINDOW)*t=(PlzDiagTiming){0};t->samples++;t->last_us=us;t->total_us+=us;if(us>t->max_us)t->max_us=us;return true;}
static int frame_order(const void*a,const void*b){uint32_t x=*(const uint32_t*)a,y=*(const uint32_t*)b;return (x>y)-(x<y);}
bool plz_diagnostics_frame_summary(const PlzDiagnostics*d,PlzDiagFrameSummary*out){
 if(!out)return false;
 *out=(PlzDiagFrameSummary){0};
 if(!d||!d->frame_count||d->frame_count>PLZ_DIAG_FRAME_WINDOW||d->frame_next>=PLZ_DIAG_FRAME_WINDOW)return false;
 uint32_t copy[PLZ_DIAG_FRAME_WINDOW],n=d->frame_count;uint64_t sum=0;
 for(unsigned i=0;i<n;i++){uint32_t v=d->frame_ring[i];if(!v||v>DIAG_TIME_MAX_US)return false;copy[i]=v;sum+=v;if(v>16667u)out->slow60++;if(v>33333u)out->slow30++;}
 qsort(copy,n,sizeof*copy,frame_order);
 unsigned nlow=(n+99u)/100u;uint64_t slow_sum=0;for(unsigned i=n-nlow;i<n;i++)slow_sum+=copy[i];
 out->samples=n;out->mean_us=sum/n;out->peak_us=copy[n-1];out->p50_us=copy[(n*50u+99u)/100u-1];out->p95_us=copy[(n*95u+99u)/100u-1];out->p99_us=copy[(n*99u+99u)/100u-1];
 out->fps_milli=UINT64_C(1000000000)*n/sum;out->low1_fps_milli=UINT64_C(1000000000)*nlow/slow_sum;return true;
}
/* Keep chronological samples separate from the sorted distribution. Snapshot
 * only; the O(1) ring write remains the sole work on ordinary frames. */
static void frame_history(const PlzDiagnostics*d,PlzDiagFrameHistory*out){
 *out=(PlzDiagFrameHistory){0};
 if(!d->frame_count||d->frame_count>PLZ_DIAG_FRAME_WINDOW||d->frame_next>=PLZ_DIAG_FRAME_WINDOW)return;
 unsigned n=d->frame_count<PLZ_DIAG_HISTORY_WINDOW?d->frame_count:PLZ_DIAG_HISTORY_WINDOW;
 unsigned first=(d->frame_next+PLZ_DIAG_FRAME_WINDOW-n)%PLZ_DIAG_FRAME_WINDOW;
 for(unsigned i=0;i<n;i++){uint32_t us=d->frame_ring[(first+i)%PLZ_DIAG_FRAME_WINDOW];if(!us||us>DIAG_TIME_MAX_US){*out=(PlzDiagFrameHistory){0};return;}out->interval_us[i]=us;out->total_us+=us;if(us>out->peak_us)out->peak_us=us;}
 out->samples=n;
}
void plz_diagnostics_capture(PlzDiagnostics*d){if(!d)return;bool valid=plz_diagnostics_frame_summary(d,&d->hardware.frames);if(valid)frame_history(d,&d->hardware.history);else d->hardware.history=(PlzDiagFrameHistory){0};memcpy(d->hardware.timing,d->timing,sizeof d->timing);d->hardware.captured=true;}
bool plz_diagnostics_core(PlzDiagnostics*d,unsigned core,PlzDiagCore v){
 if(!d||core>=PLZ_DIAG_CPU_CORES)return false;
 if(!v.permission_known||!v.permitted){v.permitted=false;v.latest_known=false;v.samples=0;}
 if(v.samples>PLZ_DIAG_CPU_WINDOW||v.latest_tenths>1000||v.average_tenths>1000||v.peak_tenths>1000||v.average_tenths>v.peak_tenths||(v.latest_known&&(!v.samples||v.latest_tenths>v.peak_tenths))){d->hardware.core[core]=(PlzDiagCore){0};return false;}
 if(!v.samples){v.latest_known=false;v.average_tenths=v.peak_tenths=0;}if(!v.latest_known)v.latest_tenths=0;d->hardware.core[core]=v;return true;
}
bool plz_diagnostics_temperature(PlzDiagnostics*d,unsigned i,bool known,int32_t milli){if(!d||i>=PLZ_DIAG_TEMP_COUNT)return false;if(!known||milli< -30000||milli>130000){d->hardware.temperature[i]=(PlzDiagTemperature){0};return !known;}d->hardware.temperature[i]=(PlzDiagTemperature){true,milli};return true;}
bool plz_diagnostics_gpu(PlzDiagnostics*d,PlzDiagGpu v){if(!d)return false;if(!v.supported||!v.known){d->hardware.gpu=(PlzDiagGpu){.supported=v.supported};return true;}if(!v.elapsed_ns||v.elapsed_ns>UINT64_C(10000000000)||v.frames_ago>120){d->hardware.gpu=(PlzDiagGpu){.supported=true};return false;}d->hardware.gpu=v;return true;}
bool plz_diagnostics_theme(PlzDiagnostics*d,PlzDiagTheme s){if(!d||(unsigned)s>PLZ_DIAG_THEME_IO)return false;d->theme=s;return true;}
bool plz_diagnostics_audio(PlzDiagnostics*d,PlzDiagAudio s){if(!d||(unsigned)s>PLZ_DIAG_AUDIO_ERROR)return false;d->audio=s;return true;}
bool plz_diagnostics_brerun(PlzDiagnostics*d,PlzDiagBreRun s){if(!d||(unsigned)s>PLZ_DIAG_BRERUN_UNAVAILABLE)return false;d->brerun=s;return true;}
void plz_diagnostics_error(PlzDiagnostics*d,PlzDiagErrorCode c){if(!d||c==PLZ_DIAG_ERR_NONE||(unsigned)c>=PLZ_DIAG_ERR_COUNT)return;if(d->errors_count>PLZ_DIAG_ERRORS)d->errors_count=0;if(d->errors_count&&d->errors[d->errors_count-1].code==c){if(d->errors[d->errors_count-1].occurrences<UINT32_MAX)d->errors[d->errors_count-1].occurrences++;return;}if(d->errors_count==PLZ_DIAG_ERRORS){memmove(d->errors,d->errors+1,(PLZ_DIAG_ERRORS-1)*sizeof*d->errors);d->errors_count--;}d->errors[d->errors_count++]=(PlzDiagError){c,1};}
void plz_diagnostics_value_text(PlzDiagValue v,char*out,size_t cap){if(!out||!cap)return;if(v.known)snprintf(out,cap,"%" PRIu64,v.value);else snprintf(out,cap,"Unavailable");}
typedef struct {char*out;size_t cap,used;bool ok;} Writer;
static void append(Writer*w,const char*fmt,...){if(!w->ok)return;va_list args;va_start(args,fmt);int n=vsnprintf(w->out+w->used,w->cap-w->used,fmt,args);va_end(args);if(n<0||(size_t)n>=w->cap-w->used){w->ok=false;return;}w->used+=(size_t)n;}
static bool timing_valid(PlzDiagTiming t){return t.samples&&t.samples<=PLZ_DIAG_TIMING_WINDOW&&t.last_us<=t.max_us&&t.max_us<=DIAG_TIME_MAX_US&&t.total_us>=t.max_us&&t.total_us<=t.max_us*t.samples;}
bool plz_diagnostics_timing_get(const PlzDiagnostics*d,PlzDiagTimingKind k,PlzDiagTiming*out){if(!out)return false;*out=(PlzDiagTiming){0};if(!d||(unsigned)k>=PLZ_DIAG_TIMING_COUNT)return false;PlzDiagTiming t=d->hardware.captured?d->hardware.timing[k]:d->timing[k];if(!timing_valid(t))return false;*out=t;return true;}
bool plz_diagnostics_format(const PlzDiagnostics*d,char*out,size_t cap){if(!d||!out||!cap)return false;out[0]=0;if(cap>PLZ_DIAG_TEXT_CAP)cap=PLZ_DIAG_TEXT_CAP;Writer w={out,cap,0,true};
 append(&w,"Plaza-NX2 diagnostic log (aggregate, privacy-safe)\nNo file names, titles, IDs, paths, accounts, credentials or save contents.\nIndexed counts can contain cached entries; current recognition and metadata are separate.\n");
 for(unsigned i=0;i<PLZ_DIAG_METRIC_COUNT;i++){PlzDiagValue v=d->metrics[i];if(!metric_valid((PlzDiagMetric)i,v.value))v.known=false;char n[32];plz_diagnostics_value_text(v,n,sizeof n);append(&w,"%s: %s\n",plz_diagnostics_metric_name((PlzDiagMetric)i),n);}
 append(&w,"Startup timings: from application main entry to present return/input cycle; not OS boot, actual panel scanout or proof a physical action was accepted. Cached rows are indexed entries, not necessarily visible. Home action means first input-associated Home focus, folder or screen change after a Home frame; not every valid input. Original quick discovery complete means bounded initial SD scan results drained without error; not entire SD or installed title enumeration.\n");
 if(d->cache_partial)append(&w,"Artwork cache measurement: partial, not complete\n");
 if(d->resolution_known&&d->width&&d->height&&d->width<=8192&&d->height<=8192)append(&w,"Rendering resolution: %u x %u\n",d->width,d->height);else append(&w,"Rendering resolution: Unavailable\n");
 for(unsigned i=0;i<PLZ_DIAG_TIMING_COUNT;i++){PlzDiagTiming t;if(plz_diagnostics_timing_get(d,(PlzDiagTimingKind)i,&t))append(&w,"%s timing: last=%" PRIu64 " us, mean=%" PRIu64 " us, peak=%" PRIu64 " us, samples=%u\n",plz_diagnostics_timing_name((PlzDiagTimingKind)i),t.last_us,t.total_us/t.samples,t.max_us,t.samples);else append(&w,"%s timing: Unavailable\n",plz_diagnostics_timing_name((PlzDiagTimingKind)i));}
 PlzDiagFrameSummary f=d->hardware.frames;if(!d->hardware.captured)(void)plz_diagnostics_frame_summary(d,&f);
 if(f.samples&&f.samples<=PLZ_DIAG_FRAME_WINDOW)append(&w,"Frame distribution (%u latest intervals%s): p50=%u us, p95=%u us, p99=%u us, peak=%u us, mean=%" PRIu64 " us\nAverage FPS: %" PRIu64 ".%03" PRIu64 "; 1%% low FPS: %" PRIu64 ".%03" PRIu64 "\nSlow frames >16.667 ms: %u; >33.333 ms: %u\n",f.samples,d->hardware.captured?", frozen on opening diagnostics":"",f.p50_us,f.p95_us,f.p99_us,f.peak_us,f.mean_us,f.fps_milli/1000,f.fps_milli%1000,f.low1_fps_milli/1000,f.low1_fps_milli%1000,f.slow60,f.slow30);else append(&w,"Frame distribution: Unavailable\n");
 /* Report the same chronological history the view plots, not later UI
  * frames. Validate every duration and recompute totals before formatting. */
 PlzDiagFrameHistory history=d->hardware.history;
 if(!d->hardware.captured)frame_history(d,&history);
 bool history_ok=history.samples&&history.samples<=PLZ_DIAG_HISTORY_WINDOW;uint64_t history_sum=0;uint32_t history_peak=0;
 if(history_ok)for(unsigned i=0;i<history.samples;i++){uint32_t us=history.interval_us[i];if(!us||us>DIAG_TIME_MAX_US){history_ok=false;break;}history_sum+=us;if(us>history_peak)history_peak=us;}
 if(history_ok&&history_sum==history.total_us&&history_peak==history.peak_us){
  append(&w,"Frame history (latest %u intervals, oldest to newest, microseconds):",history.samples);
  for(unsigned i=0;i<history.samples;i++)append(&w," %u",history.interval_us[i]);
  append(&w,"\nFrame history duration: %" PRIu64 " us; peak: %u us\n",history_sum,history_peak);
 }else append(&w,"Frame history: N/A\n");
 append(&w,"Percentiles: nearest rank; FPS from total frame interval time; 1%% low FPS from mean of slowest ceil(1%% of intervals).\nCPU: whole-system per-core idle-counter deltas, up to 120 valid intervals per permitted sampled core, not per-process usage.\n");
 for(unsigned i=0;i<PLZ_DIAG_CPU_CORES;i++){PlzDiagCore c=d->hardware.core[i];if(c.permission_known&&!c.permitted)append(&w,"CPU core %u: Not permitted\n",i);else if(c.permission_known&&c.permitted&&c.samples&&c.samples<=PLZ_DIAG_CPU_WINDOW&&c.average_tenths<=c.peak_tenths&&c.peak_tenths<=1000){append(&w,"CPU core %u: mean=%u.%u%% peak=%u.%u%% samples=%u",i,c.average_tenths/10,c.average_tenths%10,c.peak_tenths/10,c.peak_tenths%10,c.samples);if(c.latest_known&&c.latest_tenths<=c.peak_tenths)append(&w," latest=%u.%u%%",c.latest_tenths/10,c.latest_tenths%10);else append(&w," latest=N/A");append(&w,"\n");}else append(&w,"CPU core %u: N/A\n",i);}
 PlzDiagGpu g=d->hardware.gpu;if(g.supported&&g.known&&g.elapsed_ns&&g.elapsed_ns<=UINT64_C(10000000000)&&g.frames_ago<=120)append(&w,"GPU elapsed query: %" PRIu64 " ns (%u frames old); not GPU utilization\n",g.elapsed_ns,g.frames_ago);else append(&w,"GPU elapsed query: N/A\n");
 static const char*const temp_names[]={"SoC sensor","PCB sensor","Skin sensor","Battery sensor"};
 for(unsigned i=0;i<PLZ_DIAG_TEMP_COUNT;i++){PlzDiagTemperature t=d->hardware.temperature[i];if(t.known&&t.milli_celsius>=-30000&&t.milli_celsius<=130000)append(&w,"%s: %.3f C\n",temp_names[i],(double)t.milli_celsius/1000.0);else append(&w,"%s: N/A\n",temp_names[i]);}
 append(&w,"Theme validation: %s\nAudio: %s\nBreRun: %s\nNUP direct launch: not supported by this launcher; inventory only.\nNo physical compatibility or successful launch is inferred from metadata.\nRecent generic errors:\n",plz_diagnostics_theme_name(d->theme),plz_diagnostics_audio_name(d->audio),plz_diagnostics_brerun_name(d->brerun));
 size_t n=d->errors_count<=PLZ_DIAG_ERRORS?d->errors_count:0;if(!n)append(&w,"None recorded\n");for(size_t i=0;i<n;i++)if(d->errors[i].code>PLZ_DIAG_ERR_NONE&&d->errors[i].code<PLZ_DIAG_ERR_COUNT&&d->errors[i].occurrences)append(&w,"%s (%u)\n",plz_diagnostics_error_name(d->errors[i].code),d->errors[i].occurrences);
 append(&w,"Recovery: refresh library; repair artwork cache; select a built-in theme; check normal audio settings; use the existing ordinary BreRun route for supported titles.\n");
 if(!w.ok)out[0]=0;
 return w.ok;
}
static bool safe_directory(const char*p){struct stat st;return p&&*p&&strlen(p)<1024&&!lstat(p,&st)&&S_ISDIR(st.st_mode)&&!S_ISLNK(st.st_mode);}
PlzDiagExport plz_diagnostics_export(const PlzDiagnostics*d,const char*dir,char*out_name,size_t cap){if(out_name&&cap)out_name[0]=0;if(!d||!out_name||cap<32||!safe_directory(dir))return PLZ_DIAG_EXPORT_INVALID;
#ifdef __SWITCH__
 if(strcmp(dir,"sdmc:/switch/Plaza-NX2/config"))return PLZ_DIAG_EXPORT_INVALID;
#endif
 char text[PLZ_DIAG_TEXT_CAP];if(!plz_diagnostics_format(d,text,sizeof text))return PLZ_DIAG_EXPORT_INVALID;
 for(unsigned i=1;i<=EXPORT_LIMIT;i++){char name[32],path[1100];snprintf(name,sizeof name,"diagnostic-%03u.txt",i);int n=snprintf(path,sizeof path,"%s/%s",dir,name);if(n<0||(size_t)n>=sizeof path)return PLZ_DIAG_EXPORT_INVALID;
  int flags=O_WRONLY|O_CREAT|O_EXCL;
#ifdef O_NOFOLLOW
  flags|=O_NOFOLLOW;
#endif
  int fd=open(path,flags,0600);if(fd<0){if(errno==EEXIST)continue;return PLZ_DIAG_EXPORT_IO;}
  size_t len=strlen(text),done=0;bool ok=true;while(done<len){ssize_t amount=write(fd,text+done,len-done);if(amount<=0){ok=false;break;}done+=(size_t)amount;}if(ok&&fsync(fd))ok=false;if(close(fd))ok=false;
  if(!ok){unlink(path);return PLZ_DIAG_EXPORT_IO;}strcpy(out_name,name);return PLZ_DIAG_EXPORT_OK;
 }
 return PLZ_DIAG_EXPORT_FULL;
}
