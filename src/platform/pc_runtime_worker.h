/* SPDX-License-Identifier: ISC */
#ifndef PLZ_PC_RUNTIME_WORKER_H
#define PLZ_PC_RUNTIME_WORKER_H
#include "pc_runtime.h"
typedef struct PlzRuntimeWorker PlzRuntimeWorker;
typedef enum {PLZ_RTW_IDLE,PLZ_RTW_WORKING,PLZ_RTW_REVIEW_READY,PLZ_RTW_OPEN_READY,PLZ_RTW_FAILED} PlzRuntimeWorkerState;
typedef struct {PlzRuntimeWorkerState state;uint64_t generation;PlzRuntimeResult result;PlzRuntimeReview review;} PlzRuntimeWorkerStatus;
PlzRuntimeWorker*plz_runtime_worker_open(const char*sd_root);
/* Native menu only submits descriptor IDs with known paths. No blocking I/O. */
bool plz_runtime_worker_review(PlzRuntimeWorker*w,PlzRuntimeKind k);
bool plz_runtime_worker_confirm(PlzRuntimeWorker*w,const PlzRuntimeReview*review);
PlzRuntimeWorkerStatus plz_runtime_worker_status(PlzRuntimeWorker*w);
void plz_runtime_worker_cancel(PlzRuntimeWorker*w);
/* Call on genuine exit/reload. Current bounded read checks cancellation. */
void plz_runtime_worker_close(PlzRuntimeWorker*w);
#endif
