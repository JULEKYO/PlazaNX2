/* SPDX-License-Identifier: ISC */
#ifndef PLZ_DIAGNOSTICS_H
#define PLZ_DIAGNOSTICS_H
#include "library.h"
#define PLZ_DIAG_TEXT_CAP 8192u
#define PLZ_DIAG_ERRORS 8u
#define PLZ_DIAG_TIMING_WINDOW 256u
#define PLZ_DIAG_FRAME_WINDOW 1024u
#define PLZ_DIAG_HISTORY_WINDOW 120u
#define PLZ_DIAG_CPU_CORES 8u
#define PLZ_DIAG_CPU_WINDOW 120u
#define PLZ_DIAG_TEMP_COUNT 4u
typedef enum {
 PLZ_DIAG_INDEXED,PLZ_DIAG_HOMEBREW,PLZ_DIAG_NUP,PLZ_DIAG_ARCHIVES,PLZ_DIAG_INSTALLED,
 PLZ_DIAG_NUP_RECOGNIZED,PLZ_DIAG_NUP_METADATA,PLZ_DIAG_NUP_UNKNOWN,PLZ_DIAG_SWITCH1,PLZ_DIAG_SWITCH2,
 PLZ_DIAG_STANDARD_LAUNCH_SUPPORTED,PLZ_DIAG_INSTALLED_SOURCE,PLZ_DIAG_CACHE_RECORDS,PLZ_DIAG_CACHE_BYTES,
 PLZ_DIAG_ICON_PENDING,PLZ_DIAG_ICON_FAILED,PLZ_DIAG_METADATA_CACHE_HITS,PLZ_DIAG_SCAN_VISITED,PLZ_DIAG_SCAN_CANDIDATES,
 PLZ_DIAG_STARTUP_CACHED_ROWS,PLZ_DIAG_STARTUP_FIRST_PRESENT_US,PLZ_DIAG_STARTUP_INPUT_CYCLE_US,PLZ_DIAG_STARTUP_NONEMPTY_PRESENT_US,PLZ_DIAG_STARTUP_BUTTON_DISPATCH_US,PLZ_DIAG_STARTUP_HOME_ACTION_US,PLZ_DIAG_STARTUP_QUICK_COMPLETE_US,
 PLZ_DIAG_METRIC_COUNT
} PlzDiagMetric;
typedef struct {bool known;uint64_t value;} PlzDiagValue;
typedef enum {PLZ_DIAG_FRAME,PLZ_DIAG_PAINT,PLZ_DIAG_SCAN,PLZ_DIAG_PRESENT,PLZ_DIAG_TIMING_COUNT} PlzDiagTimingKind;
typedef struct {uint32_t samples;uint64_t total_us,last_us,max_us;} PlzDiagTiming;
typedef struct {uint32_t samples,p50_us,p95_us,p99_us,peak_us,slow60,slow30;uint64_t mean_us,fps_milli,low1_fps_milli;} PlzDiagFrameSummary;
typedef struct {bool permission_known,permitted,latest_known;unsigned samples,latest_tenths,average_tenths,peak_tenths;} PlzDiagCore;
typedef struct {bool known;int32_t milli_celsius;} PlzDiagTemperature;
typedef struct {bool supported,known;uint64_t elapsed_ns;unsigned frames_ago;} PlzDiagGpu;
typedef struct {unsigned samples;uint32_t interval_us[PLZ_DIAG_HISTORY_WINDOW];uint64_t total_us;uint32_t peak_us;} PlzDiagFrameHistory;
typedef struct {PlzDiagFrameSummary frames;PlzDiagFrameHistory history;PlzDiagTiming timing[PLZ_DIAG_TIMING_COUNT];PlzDiagCore core[PLZ_DIAG_CPU_CORES];PlzDiagTemperature temperature[PLZ_DIAG_TEMP_COUNT];PlzDiagGpu gpu;bool captured;} PlzDiagHardware;
typedef enum {PLZ_DIAG_THEME_UNKNOWN,PLZ_DIAG_THEME_VALID,PLZ_DIAG_THEME_MISSING,PLZ_DIAG_THEME_INVALID,PLZ_DIAG_THEME_IO} PlzDiagTheme;
typedef enum {PLZ_DIAG_AUDIO_UNKNOWN,PLZ_DIAG_AUDIO_OFF,PLZ_DIAG_AUDIO_STARTING,PLZ_DIAG_AUDIO_PLAYING,PLZ_DIAG_AUDIO_UNAVAILABLE,PLZ_DIAG_AUDIO_ERROR} PlzDiagAudio;
typedef enum {PLZ_DIAG_BRERUN_UNKNOWN,PLZ_DIAG_BRERUN_FOUND,PLZ_DIAG_BRERUN_NOT_FOUND,PLZ_DIAG_BRERUN_UNAVAILABLE} PlzDiagBreRun;
typedef enum {PLZ_DIAG_ERR_NONE,PLZ_DIAG_ERR_SCAN_PARTIAL,PLZ_DIAG_ERR_ICON_FAILED,PLZ_DIAG_ERR_THEME_INVALID,PLZ_DIAG_ERR_AUDIO_UNAVAILABLE,PLZ_DIAG_ERR_AUDIO_ERROR,PLZ_DIAG_ERR_BRERUN_UNAVAILABLE,PLZ_DIAG_ERR_LAUNCH_REJECTED,PLZ_DIAG_ERR_CONFIG_IO,PLZ_DIAG_ERR_EXPORT_FAILED,PLZ_DIAG_ERR_COUNT} PlzDiagErrorCode;
typedef struct {PlzDiagErrorCode code;uint32_t occurrences;} PlzDiagError;
typedef struct {
 PlzDiagValue metrics[PLZ_DIAG_METRIC_COUNT];PlzDiagTiming timing[PLZ_DIAG_TIMING_COUNT];
 uint32_t frame_ring[PLZ_DIAG_FRAME_WINDOW],frame_count,frame_next;
 PlzDiagHardware hardware;
 bool resolution_known,cache_partial;unsigned width,height;PlzDiagTheme theme;PlzDiagAudio audio;PlzDiagBreRun brerun;
 PlzDiagError errors[PLZ_DIAG_ERRORS];size_t errors_count;
} PlzDiagnostics;
typedef enum {PLZ_DIAG_EXPORT_OK,PLZ_DIAG_EXPORT_INVALID,PLZ_DIAG_EXPORT_IO,PLZ_DIAG_EXPORT_FULL} PlzDiagExport;
void plz_diagnostics_init(PlzDiagnostics*d);
/* Counts indexed entries only. Does not claim freshness, metadata validation,
 * launch support, or read any names/path strings into diagnostics. */
void plz_diagnostics_library(PlzDiagnostics*d,const PlzLibrary*l);
bool plz_diagnostics_set(PlzDiagnostics*d,PlzDiagMetric metric,bool known,uint64_t value);
PlzDiagValue plz_diagnostics_get(const PlzDiagnostics*d,PlzDiagMetric metric);
bool plz_diagnostics_timing_get(const PlzDiagnostics*d,PlzDiagTimingKind kind,PlzDiagTiming*out);
bool plz_diagnostics_resolution(PlzDiagnostics*d,bool known,unsigned width,unsigned height);
bool plz_diagnostics_timing_add(PlzDiagnostics*d,PlzDiagTimingKind kind,uint64_t elapsed_us);
/* O(1) frame collection; capture sorts a fixed local copy only on opening
 * diagnostics/export. Capture freezes the workload before diagnostics UI. */
bool plz_diagnostics_frame_summary(const PlzDiagnostics*d,PlzDiagFrameSummary*out);
void plz_diagnostics_capture(PlzDiagnostics*d);
bool plz_diagnostics_core(PlzDiagnostics*d,unsigned core,PlzDiagCore sample);
bool plz_diagnostics_temperature(PlzDiagnostics*d,unsigned sensor,bool known,int32_t milli_celsius);
bool plz_diagnostics_gpu(PlzDiagnostics*d,PlzDiagGpu sample);
bool plz_diagnostics_theme(PlzDiagnostics*d,PlzDiagTheme state);
bool plz_diagnostics_audio(PlzDiagnostics*d,PlzDiagAudio state);
bool plz_diagnostics_brerun(PlzDiagnostics*d,PlzDiagBreRun state);
void plz_diagnostics_error(PlzDiagnostics*d,PlzDiagErrorCode code);
const char*plz_diagnostics_metric_name(PlzDiagMetric metric);
const char*plz_diagnostics_timing_name(PlzDiagTimingKind kind);
const char*plz_diagnostics_error_name(PlzDiagErrorCode code);
const char*plz_diagnostics_theme_name(PlzDiagTheme state);
const char*plz_diagnostics_audio_name(PlzDiagAudio state);
const char*plz_diagnostics_brerun_name(PlzDiagBreRun state);
void plz_diagnostics_value_text(PlzDiagValue value,char*out,size_t cap);
/* Fixed typed data only; never accepts arbitrary diagnostics strings. */
bool plz_diagnostics_format(const PlzDiagnostics*d,char*out,size_t cap);
/* User-triggered, collision-safe exclusive new file in dedicated Plaza config. */
PlzDiagExport plz_diagnostics_export(const PlzDiagnostics*d,const char*config_dir,char*out_name,size_t cap);
#endif
