/* SPDX-License-Identifier: ISC */
#ifndef PLZ_STREAM_WORKER_H
#define PLZ_STREAM_WORKER_H
#include "stream_handoff.h"
#define PLZ_STREAM_ROWS 4u
typedef enum {PLZ_STREAM_WORK_IDLE,PLZ_STREAM_WORK_SCANNING,PLZ_STREAM_WORK_LIST,
 PLZ_STREAM_WORK_VERIFYING,PLZ_STREAM_WORK_PREPARED,PLZ_STREAM_WORK_FAILED} PlzStreamWorkState;
typedef struct {PlzStreamState state;PlzStreamCandidate candidate;} PlzStreamRow;
typedef struct {
 PlzStreamWorkState state;uint64_t generation;size_t checked,selected;
 PlzStreamRow rows[PLZ_STREAM_ROWS];PlzStreamHandoff prepared;
} PlzStreamSnapshot;
typedef struct PlzStreamWorker PlzStreamWorker;
/* No network or loading here, only bounded local NRO reads on native thread.
 * UI owns the worker, only explicit confirmation creates prepared handoff. */
PlzStreamWorker*plz_stream_worker_open(const char*sd_root);
bool plz_stream_worker_refresh(PlzStreamWorker*);
bool plz_stream_worker_confirm(PlzStreamWorker*,uint64_t generation,size_t index,bool confirmed);
void plz_stream_worker_poll(PlzStreamWorker*,PlzStreamSnapshot*);
bool plz_stream_worker_take(PlzStreamWorker*,uint64_t generation,PlzStreamHandoff*);
void plz_stream_worker_cancel(PlzStreamWorker*);
void plz_stream_worker_close(PlzStreamWorker*);
#endif
