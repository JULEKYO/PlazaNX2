/* SPDX-License-Identifier: ISC */
#ifndef PLZ_DIAGNOSTICS_VIEW_H
#define PLZ_DIAGNOSTICS_VIEW_H
#include "diagnostics.h"
#include "menu_view.h"
#define PLZ_DIAGNOSTICS_PAGES 10u
typedef enum {PLZ_DIAG_ACTION_NONE,PLZ_DIAG_ACTION_BACK,PLZ_DIAG_ACTION_EXPORT,PLZ_DIAG_ACTION_REFRESH_LIBRARY,PLZ_DIAG_ACTION_REPAIR_ARTWORK,PLZ_DIAG_ACTION_THEME_SETTINGS,PLZ_DIAG_ACTION_AUDIO_SETTINGS} PlzDiagAction;
typedef struct {unsigned page,recovery_selected;PlzDiagExport export_status;bool export_attempted,monitor;} PlzDiagnosticsView;
void plz_diagnostics_view_monitor(PlzDiagnosticsView*v);
void plz_diagnostics_view_init(PlzDiagnosticsView*v);
void plz_diagnostics_view_page(PlzDiagnosticsView*v,int direction);
void plz_diagnostics_view_move(PlzDiagnosticsView*v,int direction);
PlzDiagAction plz_diagnostics_view_accept(const PlzDiagnosticsView*v);
PlzDiagAction plz_diagnostics_view_touch(PlzDiagnosticsView*v,int x,int y);
void plz_diagnostics_view_paint(const PlzDiagnosticsView*v,const PlzDiagnostics*d,const PlzPaint*p,PlzStyle style,const PlzCustomColors*pal);
#endif
