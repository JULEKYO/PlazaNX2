/* SPDX-License-Identifier: ISC */
#ifndef PLZ_PC_RUNTIME_VIEW_H
#define PLZ_PC_RUNTIME_VIEW_H
#include "pc_runtime_worker.h"
#include "menu_view.h"
typedef enum {PLZ_RTV_CLOSED,PLZ_RTV_LIST,PLZ_RTV_DETAIL,PLZ_RTV_REVIEWING,PLZ_RTV_REVIEWED,PLZ_RTV_RECHECKING,PLZ_RTV_ERROR,PLZ_RTV_HANDOFF} PlzRuntimeViewStage;
typedef struct {PlzRuntimeViewStage stage;PlzRuntimeKind selected;uint64_t generation;PlzRuntimeReview reviewed;PlzRuntimeResult result;char notice[100];bool catalog_only,steam_requested;unsigned catalog_index;} PlzRuntimeView;
void plz_runtime_view_open(PlzRuntimeView*v);
/* Standalone metadata/compatibility inspection. No loader handoff. */
void plz_runtime_view_open_catalog(PlzRuntimeView*v);
bool plz_runtime_view_desktop_info(const PlzRuntimeView*);
void plz_runtime_catalog_command(PlzRuntimeView*,PlzRuntimeWorker*,int dx,int dy,int page,bool accept,bool back);
void plz_runtime_view_command(PlzRuntimeView*v,PlzRuntimeWorker*w,int dy,bool accept,bool back);
void plz_runtime_view_touch(PlzRuntimeView*v,PlzRuntimeWorker*w,int x,int y);
/* Returns true once only following explicit Open and matching worker result. */
bool plz_runtime_view_tick(PlzRuntimeView*v,PlzRuntimeWorker*w,PlzRuntimeReview*out);
void plz_runtime_view_failure(PlzRuntimeView*v,const char*notice);
void plz_runtime_view_paint(const PlzRuntimeView*v,const PlzPaint*p,PlzStyle style,const PlzCustomColors*pal);
#endif
