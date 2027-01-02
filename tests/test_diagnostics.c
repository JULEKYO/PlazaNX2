/* SPDX-License-Identifier: ISC */
#define _POSIX_C_SOURCE 200809L
#include "diagnostics_view.h"
#include "raster.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
static void path(char*out,const char*a,const char*b){assert(snprintf(out,2048,"%s/%s",a,b)>0);}
static void put(const char*p,const char*s){FILE*f=fopen(p,"wb");assert(f&&fwrite(s,1,strlen(s),f)==strlen(s)&&!fclose(f));}
static void readback(const char*p,char*out,size_t cap){FILE*f=fopen(p,"rb");assert(f);size_t n=fread(out,1,cap-1,f);assert(!ferror(f));out[n]=0;assert(!fclose(f));}
typedef struct {char text[16384];size_t used;} Recorder;
static void rect(void*ctx,PlzRect r,int radius,uint32_t color){(void)ctx;(void)radius;(void)color;assert(r.x>=0&&r.y>=0&&r.w>0&&r.h>0&&r.x+r.w<=1280&&r.y+r.h<=720);}
static void text(void*ctx,PlzRect r,int size,uint32_t color,PlzTextAlign align,const char*s){(void)size;(void)color;(void)align;rect(ctx,r,0,0);Recorder*c=ctx;size_t n=strlen(s);assert(c->used+n+2<sizeof c->text);memcpy(c->text+c->used,s,n);c->used+=n;c->text[c->used++]='\n';c->text[c->used]=0;}
int main(void){
 PlzDiagnostics start;plz_diagnostics_init(&start);char startup_log[PLZ_DIAG_TEXT_CAP];
 assert(plz_diagnostics_set(&start,PLZ_DIAG_STARTUP_CACHED_ROWS,true,2));
 assert(plz_diagnostics_set(&start,PLZ_DIAG_STARTUP_FIRST_PRESENT_US,true,400000));
 assert(!plz_diagnostics_set(&start,PLZ_DIAG_STARTUP_INPUT_CYCLE_US,true,UINT64_MAX));
 assert(plz_diagnostics_format(&start,startup_log,sizeof startup_log)&&strstr(startup_log,"Startup cached rows before discovery: 2")&&strstr(startup_log,"Startup first successful present (us): 400000")&&strstr(startup_log,"Startup first input cycle completed (us): Unavailable")&&strstr(startup_log,"not OS boot"));

 assert(plz_diagnostics_set(&start,PLZ_DIAG_STARTUP_HOME_ACTION_US,true,1234567)&&plz_diagnostics_set(&start,PLZ_DIAG_STARTUP_QUICK_COMPLETE_US,true,900000));
 assert(!plz_diagnostics_set(&start,PLZ_DIAG_STARTUP_QUICK_COMPLETE_US,true,UINT64_MAX));assert(plz_diagnostics_format(&start,startup_log,sizeof startup_log)&&strstr(startup_log,"Startup first observed Home action (us): 1234567")&&strstr(startup_log,"Startup original quick discovery complete (us): Unavailable"));
 PlzDiagnostics d;plz_diagnostics_init(&d);char log[PLZ_DIAG_TEXT_CAP];assert(plz_diagnostics_format(&d,log,sizeof log)&&strstr(log,"Unavailable")&&!strstr(log,"last=0 us"));
 /* Exact distribution fixture and ring eviction: 99 frames at 10ms,
  * one 100ms frame gives nearest rank p99=10ms, peak=100ms, 1% low=10 FPS. */
 PlzDiagnostics hardware;plz_diagnostics_init(&hardware);PlzDiagFrameSummary dist;
 assert(!plz_diagnostics_frame_summary(&hardware,&dist)&&!plz_diagnostics_timing_add(&hardware,PLZ_DIAG_FRAME,0));
 for(unsigned i=0;i<99;i++)assert(plz_diagnostics_timing_add(&hardware,PLZ_DIAG_FRAME,10000));
 assert(plz_diagnostics_timing_add(&hardware,PLZ_DIAG_FRAME,100000)&&plz_diagnostics_frame_summary(&hardware,&dist));
 assert(dist.samples==100&&dist.p50_us==10000&&dist.p95_us==10000&&dist.p99_us==10000&&dist.peak_us==100000&&dist.mean_us==10900&&dist.low1_fps_milli==10000&&dist.slow60==1&&dist.slow30==1&&dist.fps_milli==91743);
 plz_diagnostics_capture(&hardware);
 assert(hardware.hardware.history.samples==100&&hardware.hardware.history.interval_us[0]==10000&&hardware.hardware.history.interval_us[99]==100000&&hardware.hardware.history.total_us==1090000&&hardware.hardware.history.peak_us==100000);
 /* A captured history does not change while browsing or recording new frames. */
 PlzDiagnostics wrap;plz_diagnostics_init(&wrap);
 for(unsigned i=0;i<PLZ_DIAG_FRAME_WINDOW+35;i++)assert(plz_diagnostics_timing_add(&wrap,PLZ_DIAG_FRAME,10000+i));
 plz_diagnostics_capture(&wrap);assert(wrap.hardware.history.samples==PLZ_DIAG_HISTORY_WINDOW&&wrap.hardware.history.interval_us[0]==10939&&wrap.hardware.history.interval_us[119]==11058&&wrap.hardware.history.peak_us==11058);
 assert(wrap.hardware.history.total_us==(uint64_t)(10939+11058)*120/2);
 wrap.frame_ring[(wrap.frame_next+PLZ_DIAG_FRAME_WINDOW-1)%PLZ_DIAG_FRAME_WINDOW]=0;plz_diagnostics_capture(&wrap);assert(!wrap.hardware.history.samples);

 for(unsigned i=0;i<PLZ_DIAG_FRAME_WINDOW+10;i++)assert(plz_diagnostics_timing_add(&hardware,PLZ_DIAG_FRAME,20000));
 assert(plz_diagnostics_frame_summary(&hardware,&dist)&&dist.samples==PLZ_DIAG_FRAME_WINDOW&&dist.p99_us==20000&&dist.peak_us==20000&&dist.slow60==PLZ_DIAG_FRAME_WINDOW&&dist.slow30==0&&dist.fps_milli==50000);
 assert(hardware.hardware.frames.samples==100&&hardware.hardware.frames.peak_us==100000&&hardware.hardware.history.samples==100&&hardware.hardware.history.interval_us[99]==100000);PlzDiagTiming snap_timing;assert(plz_diagnostics_timing_get(&hardware,PLZ_DIAG_FRAME,&snap_timing)&&snap_timing.samples==100&&snap_timing.max_us==100000);
 assert(plz_diagnostics_core(&hardware,0,(PlzDiagCore){true,true,true,10,400,350,600}));
 assert(plz_diagnostics_core(&hardware,7,(PlzDiagCore){.permission_known=true,.permitted=false}));
 assert(!plz_diagnostics_core(&hardware,1,(PlzDiagCore){true,true,true,120,400,900,300}));
 assert(plz_diagnostics_temperature(&hardware,0,true,41250)&&!plz_diagnostics_temperature(&hardware,1,true,999000));
 assert(plz_diagnostics_gpu(&hardware,(PlzDiagGpu){true,true,1234567,3}));
 assert(plz_diagnostics_format(&hardware,log,sizeof log)&&strstr(log,"Frame history (latest 100 intervals, oldest to newest, microseconds): 10000 10000")&&strstr(log,"Frame history duration: 1090000 us; peak: 100000 us")&&strstr(log,"100 latest intervals, frozen")&&strstr(log,"1% low FPS: 10.000")&&strstr(log,"CPU core 0: mean=35.0% peak=60.0% samples=10 latest=40.0%")&&strstr(log,"CPU core 7: Not permitted")&&strstr(log,"GPU elapsed query: 1234567 ns")&&strstr(log,"SoC sensor: 41.250 C")&&strstr(log,"PCB sensor: N/A"));
 PlzDiagnostics malformed=hardware;malformed.hardware.history.samples=PLZ_DIAG_HISTORY_WINDOW+1;assert(plz_diagnostics_format(&malformed,log,sizeof log)&&strstr(log,"Frame history: N/A"));malformed=hardware;malformed.hardware.history.interval_us[0]=0;assert(plz_diagnostics_format(&malformed,log,sizeof log)&&strstr(log,"Frame history: N/A"));malformed=hardware;malformed.hardware.history.total_us++;assert(plz_diagnostics_format(&malformed,log,sizeof log)&&strstr(log,"Frame history: N/A"));
 PlzLibrary*l=plz_library_new(8);assert(l);const char*private_path="sdmc:/switch/PRIVATE_TOKEN_ABC.nro";
 assert(plz_entry_discover(l,private_path,"Private secret title",PLZ_HOME_BREW)==PLZ_OK);
 assert(plz_entry_metadata(l,private_path,"Private account", "secret credential",true)==PLZ_OK);
 assert(plz_entry_discover(l,"sdmc:/Games/private.nup","Private game title",PLZ_NUP_INVENTORY)==PLZ_OK);
 assert(plz_entry_game_platform(l,"sdmc:/Games/private.nup",PLZ_PLATFORM_SWITCH2)==PLZ_OK);
 assert(plz_entry_discover(l,"sdmc:/Games/unknown.nup","Unknown private title",PLZ_NUP_INVENTORY)==PLZ_OK);
 assert(plz_entry_discover_installed(l,0xdeadbeef,"Private installed title",PLZ_PLATFORM_SWITCH1)==PLZ_OK);
 assert(plz_entry_discover(l,"sdmc:/kaihen/bin/reload.nsp","Private internal",PLZ_ARCHIVE_INVENTORY)==PLZ_OK);
 plz_diagnostics_library(&d,l);assert(plz_diagnostics_get(&d,PLZ_DIAG_INDEXED).value==4&&plz_diagnostics_get(&d,PLZ_DIAG_NUP).value==2&&plz_diagnostics_get(&d,PLZ_DIAG_NUP_UNKNOWN).value==1&&plz_diagnostics_get(&d,PLZ_DIAG_SWITCH2).value==1&&!plz_diagnostics_get(&d,PLZ_DIAG_NUP_RECOGNIZED).known);
 assert(plz_diagnostics_set(&d,PLZ_DIAG_NUP_RECOGNIZED,true,2)&&plz_diagnostics_set(&d,PLZ_DIAG_NUP_METADATA,true,1)&&plz_diagnostics_set(&d,PLZ_DIAG_CACHE_BYTES,true,1234567)&&plz_diagnostics_set(&d,PLZ_DIAG_CACHE_RECORDS,true,5));d.cache_partial=true;
 assert(!plz_diagnostics_set(&d,PLZ_DIAG_ICON_PENDING,true,PLZ_LIBRARY_MAX+1)&&!plz_diagnostics_get(&d,PLZ_DIAG_ICON_PENDING).known);
 assert(plz_diagnostics_set(&d,PLZ_DIAG_ICON_FAILED,true,7)&&plz_diagnostics_resolution(&d,true,1920,1080));assert(!plz_diagnostics_resolution(&d,true,0,1080)&&!d.resolution_known);assert(plz_diagnostics_resolution(&d,true,1920,1080));
 assert(plz_diagnostics_timing_add(&d,PLZ_DIAG_FRAME,10000)&&plz_diagnostics_timing_add(&d,PLZ_DIAG_FRAME,20000)&&!plz_diagnostics_timing_add(&d,PLZ_DIAG_FRAME,UINT64_MAX));PlzDiagTiming timing;assert(plz_diagnostics_timing_get(&d,PLZ_DIAG_FRAME,&timing)&&timing.total_us/timing.samples==15000&&timing.max_us==20000);
 assert(plz_diagnostics_theme(&d,PLZ_DIAG_THEME_INVALID)&&plz_diagnostics_audio(&d,PLZ_DIAG_AUDIO_PLAYING)&&plz_diagnostics_brerun(&d,PLZ_DIAG_BRERUN_FOUND));
 plz_diagnostics_error(&d,PLZ_DIAG_ERR_ICON_FAILED);plz_diagnostics_error(&d,PLZ_DIAG_ERR_ICON_FAILED);assert(d.errors_count==1&&d.errors[0].occurrences==2);for(unsigned i=1;i<PLZ_DIAG_ERR_COUNT;i++)plz_diagnostics_error(&d,(PlzDiagErrorCode)i);assert(d.errors_count==PLZ_DIAG_ERRORS);plz_diagnostics_error(&d,(PlzDiagErrorCode)999);assert(d.errors_count==PLZ_DIAG_ERRORS);
 assert(plz_diagnostics_format(&d,log,sizeof log)&&strstr(log,"Indexed library entries: 4")&&strstr(log,"Artwork cache bytes: 1234567")&&strstr(log,"partial")&&strstr(log,"1920 x 1080")&&strstr(log,"last=20000 us, mean=15000 us, peak=20000 us, samples=2")&&strstr(log,"NUP direct launch: not supported"));
 assert(!strstr(log,"PRIVATE_TOKEN")&&!strstr(log,"Private secret title")&&!strstr(log,"Private account")&&!strstr(log,"secret credential")&&!strstr(log,"deadbeef")&&!strstr(log,"sdmc:"));
 char tiny[20];assert(!plz_diagnostics_format(&d,tiny,sizeof tiny)&&!tiny[0]);
 PlzDiagnosticsView v;plz_diagnostics_view_init(&v);Recorder r={0};PlzPaint spy={rect,text,&r,NULL};plz_diagnostics_view_paint(&v,&d,&spy,PLZ_SWITCH_2,NULL);assert(strstr(r.text,"Indexed NUP files\n2\n")&&strstr(r.text,"Indexed counts include cached entries")&&!strstr(r.text,"Private"));
 unsigned char*pix=malloc(1280*720*4+16);assert(pix);memset(pix,0xba,1280*720*4+16);PlzRaster ras;assert(plz_raster_init(&ras,pix,1280*4,1280,720));PlzPaint painter=plz_raster_paint(&ras);
 for(unsigned page=0;page<PLZ_DIAGNOSTICS_PAGES;page++){v.page=page;for(unsigned style=0;style<PLZ_STYLE_COUNT;style++)plz_diagnostics_view_paint(&v,&d,&painter,(PlzStyle)style,NULL);}plz_diagnostics_view_monitor(&v);plz_diagnostics_view_page(&v,1);assert(v.page==6);
 for(unsigned style=0;style<PLZ_STYLE_COUNT;style++){memset(&r,0,sizeof r);plz_diagnostics_view_paint(&v,&hardware,&spy,(PlzStyle)style,NULL);assert(strstr(r.text,"100 intervals | 1.090 sec total | 91.74 FPS")&&strstr(r.text,"Frame time | scale 0 - 100.00 ms")&&strstr(r.text,"Interval FPS | scale 0 - 100.00 FPS")&&strstr(r.text,"not fixed time"));plz_diagnostics_view_paint(&v,&hardware,&painter,(PlzStyle)style,NULL);}
 memset(&r,0,sizeof r);plz_diagnostics_view_paint(&v,&start,&spy,PLZ_SWITCH_2,NULL);assert(strstr(r.text,"N/A - no captured frame intervals")&&!strstr(r.text,"scale 0"));
 v.page=9;for(unsigned style=0;style<PLZ_STYLE_COUNT;style++){memset(&r,0,sizeof r);plz_diagnostics_view_paint(&v,&start,&spy,(PlzStyle)style,NULL);assert(strstr(r.text,"Startup milestones (this session)")&&strstr(r.text,"400.000 ms")&&strstr(r.text,"1234.567 ms")&&strstr(r.text,"N/A")&&strstr(r.text,"not physical panel scanout")&&strstr(r.text,"not full SD"));plz_diagnostics_view_paint(&v,&start,&painter,(PlzStyle)style,NULL);}

 for(size_t i=1280*720*4;i<1280*720*4+16;i++)assert(pix[i]==0xba);
 free(pix);plz_diagnostics_view_init(&v);
 v.page=0;assert(plz_diagnostics_view_accept(&v)==PLZ_DIAG_ACTION_EXPORT&&plz_diagnostics_view_touch(&v,1080,620)==PLZ_DIAG_ACTION_NONE&&v.page==1);v.page=5;assert(plz_diagnostics_view_accept(&v)==PLZ_DIAG_ACTION_REFRESH_LIBRARY);plz_diagnostics_view_move(&v,1);assert(plz_diagnostics_view_accept(&v)==PLZ_DIAG_ACTION_REPAIR_ARTWORK);assert(plz_diagnostics_view_touch(&v,80,370)==PLZ_DIAG_ACTION_NONE&&v.recovery_selected==2);assert(plz_diagnostics_view_touch(&v,80,370)==PLZ_DIAG_ACTION_THEME_SETTINGS);
 char dir[]="/tmp/plz-diag-XXXXXX";assert(mkdtemp(dir));char config[2048],external[2048],symlink_path[2048],out_name[64],first[2048],second[2048],content[PLZ_DIAG_TEXT_CAP];path(config,dir,"config");assert(!mkdir(config,0700));path(external,dir,"outside.txt");put(external,"PRIVATE KEEP");path(symlink_path,config,"diagnostic-001.txt");assert(!symlink(external,symlink_path));
 plz_diagnostics_view_monitor(&v);memset(&r,0,sizeof r);plz_diagnostics_view_paint(&v,&hardware,&spy,PLZ_SWITCH_2,NULL);assert(strstr(r.text,"Page 1 of 9")&&strstr(r.text,"91.74 FPS")&&strstr(r.text,"1% low 10.00 FPS")&&strstr(r.text,"35.0%")&&strstr(r.text,"1.235 ms")&&strstr(r.text,"41.25 C")&&strstr(r.text,"Export report"));
 PlzDiagnostics absent;plz_diagnostics_init(&absent);memset(&r,0,sizeof r);plz_diagnostics_view_paint(&v,&absent,&spy,PLZ_SWITCH_2,NULL);assert(strstr(r.text,"N/A")&&strstr(r.text,"No captured frame intervals")&&strstr(r.text,"No permitted CPU samples")&&strstr(r.text,"No completed GPU elapsed query")&&strstr(r.text,"No supported SoC sensor reading")&&strstr(r.text,"Export report"));
 plz_diagnostics_view_monitor(&v);assert(v.monitor&&v.page==3&&plz_diagnostics_view_accept(&v)==PLZ_DIAG_ACTION_NONE);assert(plz_diagnostics_view_touch(&v,1100,40)==PLZ_DIAG_ACTION_EXPORT);plz_diagnostics_view_page(&v,-1);assert(v.page==3);static const unsigned ordered[]={6,7,8,9,0,1,2,4};for(unsigned i=0;i<sizeof ordered/sizeof ordered[0];i++){plz_diagnostics_view_page(&v,1);assert(v.page==ordered[i]&&v.page!=5);}plz_diagnostics_view_page(&v,1);assert(v.page==4);plz_diagnostics_view_page(&v,-1);assert(v.page==2);plz_diagnostics_view_move(&v,1);assert(plz_diagnostics_view_accept(&v)==PLZ_DIAG_ACTION_NONE);
 assert(plz_diagnostics_export(&d,config,out_name,sizeof out_name)==PLZ_DIAG_EXPORT_OK&&!strcmp(out_name,"diagnostic-002.txt"));path(first,config,out_name);readback(first,content,sizeof content);assert(!strcmp(content,log));
 assert(plz_diagnostics_export(&d,config,out_name,sizeof out_name)==PLZ_DIAG_EXPORT_OK&&!strcmp(out_name,"diagnostic-003.txt"));path(second,config,out_name);readback(first,content,sizeof content);assert(!strcmp(content,log));readback(external,content,sizeof content);assert(!strcmp(content,"PRIVATE KEEP"));
 for(unsigned i=4;i<=128;i++){char name[32],p[2048];snprintf(name,sizeof name,"diagnostic-%03u.txt",i);path(p,config,name);put(p,"existing");}
 assert(plz_diagnostics_export(&d,config,out_name,sizeof out_name)==PLZ_DIAG_EXPORT_FULL&&!out_name[0]);
 for(unsigned i=4;i<=128;i++){char name[32],p[2048];snprintf(name,sizeof name,"diagnostic-%03u.txt",i);path(p,config,name);readback(p,content,sizeof content);assert(!strcmp(content,"existing")&&!unlink(p));}
 assert(!unlink(symlink_path)&&!unlink(first)&&!unlink(second)&&!unlink(external)&&!rmdir(config)&&!rmdir(dir));plz_library_free(l);
 puts("PASS aggregate-only diagnostics, measured timing/unknown values, generic errors, UI pages, collision-safe redacted export and untouched files");
}
