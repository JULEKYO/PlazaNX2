/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "diagnostics.h"
#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#define EXPORT_LIMIT 128u
#define DIAG_TIME_MAX_US UINT64_C(600000000)
static const char*const metric_names[]={"Indexed library entries","Indexed homebrew","Indexed NUP files","Indexed other archives","Indexed installed titles","NUP recognized in current scan","NUP validated metadata","Indexed NUP unknown platform","Indexed Switch 1 metadata","Indexed Switch 2 metadata","Standard supported launch routes","Installed OS source records","Artwork cache records","Artwork cache bytes","Pending icon loads","Failed artwork loads (visible page)","Metadata cache hits","SD entries visited","SD candidates consumed"};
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
static bool metric_valid(PlzDiagMetric m,uint64_t v){if((unsigned)m>=PLZ_DIAG_METRIC_COUNT)return false;if(m<=PLZ_DIAG_STANDARD_LAUNCH_SUPPORTED)return v<=PLZ_LIBRARY_MAX;if(m==PLZ_DIAG_INSTALLED_SOURCE||m==PLZ_DIAG_ICON_PENDING)return v<=PLZ_LIBRARY_MAX;if(m==PLZ_DIAG_CACHE_RECORDS)return v<=1024;return true;}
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
bool plz_diagnostics_timing_add(PlzDiagnostics*d,PlzDiagTimingKind k,uint64_t us){if(!d||(unsigned)k>=PLZ_DIAG_TIMING_COUNT||us>DIAG_TIME_MAX_US)return false;PlzDiagTiming*t=&d->timing[k];if(t->samples>=PLZ_DIAG_TIMING_WINDOW)*t=(PlzDiagTiming){0};t->samples++;t->last_us=us;t->total_us+=us;if(us>t->max_us)t->max_us=us;return true;}
bool plz_diagnostics_theme(PlzDiagnostics*d,PlzDiagTheme s){if(!d||(unsigned)s>PLZ_DIAG_THEME_IO)return false;d->theme=s;return true;}
bool plz_diagnostics_audio(PlzDiagnostics*d,PlzDiagAudio s){if(!d||(unsigned)s>PLZ_DIAG_AUDIO_ERROR)return false;d->audio=s;return true;}
bool plz_diagnostics_brerun(PlzDiagnostics*d,PlzDiagBreRun s){if(!d||(unsigned)s>PLZ_DIAG_BRERUN_UNAVAILABLE)return false;d->brerun=s;return true;}
void plz_diagnostics_error(PlzDiagnostics*d,PlzDiagErrorCode c){if(!d||c==PLZ_DIAG_ERR_NONE||(unsigned)c>=PLZ_DIAG_ERR_COUNT)return;if(d->errors_count>PLZ_DIAG_ERRORS)d->errors_count=0;if(d->errors_count&&d->errors[d->errors_count-1].code==c){if(d->errors[d->errors_count-1].occurrences<UINT32_MAX)d->errors[d->errors_count-1].occurrences++;return;}if(d->errors_count==PLZ_DIAG_ERRORS){memmove(d->errors,d->errors+1,(PLZ_DIAG_ERRORS-1)*sizeof*d->errors);d->errors_count--;}d->errors[d->errors_count++]=(PlzDiagError){c,1};}
void plz_diagnostics_value_text(PlzDiagValue v,char*out,size_t cap){if(!out||!cap)return;if(v.known)snprintf(out,cap,"%" PRIu64,v.value);else snprintf(out,cap,"Unavailable");}
typedef struct {char*out;size_t cap,used;bool ok;} Writer;
static void append(Writer*w,const char*fmt,...){if(!w->ok)return;va_list args;va_start(args,fmt);int n=vsnprintf(w->out+w->used,w->cap-w->used,fmt,args);va_end(args);if(n<0||(size_t)n>=w->cap-w->used){w->ok=false;return;}w->used+=(size_t)n;}
static bool timing_valid(PlzDiagTiming t){return t.samples&&t.samples<=PLZ_DIAG_TIMING_WINDOW&&t.last_us<=t.max_us&&t.max_us<=DIAG_TIME_MAX_US&&t.total_us>=t.max_us&&t.total_us<=t.max_us*t.samples;}
bool plz_diagnostics_timing_get(const PlzDiagnostics*d,PlzDiagTimingKind k,PlzDiagTiming*out){if(!out)return false;*out=(PlzDiagTiming){0};if(!d||(unsigned)k>=PLZ_DIAG_TIMING_COUNT||!timing_valid(d->timing[k]))return false;*out=d->timing[k];return true;}
bool plz_diagnostics_format(const PlzDiagnostics*d,char*out,size_t cap){if(!d||!out||!cap)return false;out[0]=0;if(cap>PLZ_DIAG_TEXT_CAP)cap=PLZ_DIAG_TEXT_CAP;Writer w={out,cap,0,true};
 append(&w,"Plaza-NX2 diagnostic log (aggregate, privacy-safe)\nNo file names, titles, IDs, paths, accounts, credentials or save contents.\nIndexed counts can contain cached entries; current recognition and metadata are separate.\n");
 for(unsigned i=0;i<PLZ_DIAG_METRIC_COUNT;i++){PlzDiagValue v=d->metrics[i];if(!metric_valid((PlzDiagMetric)i,v.value))v.known=false;char n[32];plz_diagnostics_value_text(v,n,sizeof n);append(&w,"%s: %s\n",plz_diagnostics_metric_name((PlzDiagMetric)i),n);}
 if(d->cache_partial)append(&w,"Artwork cache measurement: partial, not complete\n");
 if(d->resolution_known&&d->width&&d->height&&d->width<=8192&&d->height<=8192)append(&w,"Rendering resolution: %u x %u\n",d->width,d->height);else append(&w,"Rendering resolution: Unavailable\n");
 for(unsigned i=0;i<PLZ_DIAG_TIMING_COUNT;i++){PlzDiagTiming t=d->timing[i];if(timing_valid(t))append(&w,"%s timing: last=%" PRIu64 " us, mean=%" PRIu64 " us, peak=%" PRIu64 " us, samples=%u\n",plz_diagnostics_timing_name((PlzDiagTimingKind)i),t.last_us,t.total_us/t.samples,t.max_us,t.samples);else append(&w,"%s timing: Unavailable\n",plz_diagnostics_timing_name((PlzDiagTimingKind)i));}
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
