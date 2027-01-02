/* SPDX-License-Identifier: ISC — synthetic-only standalone benchmark. */
#ifndef PLZ_LAB_BENCHMARK_H
#define PLZ_LAB_BENCHMARK_H
#include "menu_view.h"
#define PLZ_LAB_ENTRIES 500u
#define PLZ_LAB_ART 24u
#define PLZ_LAB_SAMPLES 120u
#define PLZ_LAB_TOTAL (PLZ_STYLE_COUNT*PLZ_LAB_SAMPLES)
typedef enum {PLZ_LAB_IDLE,PLZ_LAB_WARMUP,PLZ_LAB_MEASURE,PLZ_LAB_DONE,PLZ_LAB_CANCELLED,PLZ_LAB_INVALID,PLZ_LAB_UNAVAILABLE} PlzLabPhase;
typedef struct {unsigned count,slow60,slow30;uint64_t mean_ns,p50_ns,p95_ns,p99_ns,max_ns;double fps,low1_fps;} PlzLabSummary;
typedef struct {PlzLabPhase phase;unsigned style,frame;uint64_t last_ns,samples[PLZ_STYLE_COUNT][PLZ_LAB_SAMPLES];PlzLabSummary result[PLZ_STYLE_COUNT+1];} PlzLabBenchmark;
typedef struct PlzLabFixture PlzLabFixture;
PlzLabFixture*plz_lab_fixture_new(void);
void plz_lab_fixture_free(PlzLabFixture*);
const uint8_t*plz_lab_fixture_art(const PlzLabFixture*,unsigned index,unsigned*w,unsigned*h);
const uint8_t*plz_lab_fixture_wall(const PlzLabFixture*,unsigned*w,unsigned*h);
void plz_lab_start(PlzLabBenchmark*);
void plz_lab_cancel(PlzLabBenchmark*);
bool plz_lab_running(const PlzLabBenchmark*);
size_t plz_lab_selection(unsigned frame);
/* After each successful present return, pass actual monotonic nanoseconds.
 * Warm-up excluded, wrong/missing/nonmonotonic samples invalidate entire run. */
bool plz_lab_presented(PlzLabBenchmark*,uint64_t ns);
/* Standalone nearest-rank summary, 1% low=reciprocal mean slowest ceil(1%). */
bool plz_lab_summary(const uint64_t*ns,unsigned count,PlzLabSummary*out);
bool plz_lab_scene_paint(const PlzLabFixture*,const PlzLabBenchmark*,const PlzPaint*,const char*backend,int width,int height);
void plz_lab_result_paint(const PlzLabBenchmark*,const PlzPaint*,const char*backend,int width,int height);
#endif
