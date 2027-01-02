/* SPDX-License-Identifier: ISC */
#ifndef PLZ_LOCAL_UPDATE_VIEW_H
#define PLZ_LOCAL_UPDATE_VIEW_H
#include "local_update.h"
#include "menu_view.h"
typedef struct PlzLocalUpdateWorker PlzLocalUpdateWorker;
typedef enum {PLZ_LUV_CLOSED,PLZ_LUV_INTRO,PLZ_LUV_PROBING,PLZ_LUV_REVIEW,PLZ_LUV_STAGING,PLZ_LUV_RESULT} PlzLocalUpdateStage;
typedef struct {PlzLocalUpdateStage stage;PlzLocalUpdateWorker*worker;PlzLuProbe probe;PlzLuResult result;PlzLuPhase phase;bool cancelled,read_only;PlzLuResult current_result;PlzLuImage current_image; } PlzLocalUpdateView;
void plz_local_update_open(PlzLocalUpdateView*v);
/* Opens a separate manual, read-only review; no stage/approval action exists. */
void plz_local_update_open_readonly(PlzLocalUpdateView*v);
void plz_local_update_close(PlzLocalUpdateView*v);
void plz_local_update_poll(PlzLocalUpdateView*v);
void plz_local_update_command(PlzLocalUpdateView*v,bool accept,bool back);
void plz_local_update_paint(const PlzLocalUpdateView*v,const PlzPaint*p,PlzStyle st,const PlzCustomColors*pal);
#endif
