/* SPDX-License-Identifier: ISC */
#ifndef PLZ_TRANSFER_VIEW_H
#define PLZ_TRANSFER_VIEW_H
#include "native_ftp_worker_switch2.h"
#include "menu_view.h"
typedef enum {PLZ_TRANSFER_VIEW_NONE,PLZ_TRANSFER_VIEW_ACT,PLZ_TRANSFER_VIEW_BACK,PLZ_TRANSFER_VIEW_REVEAL} PlzTransferViewAction;
void plz_transfer_view_paint(const PlzPaint*,PlzStyle,const PlzCustomColors*,const PlzNativeTransferSnapshot*,bool reveal,const char*notice);
PlzTransferViewAction plz_transfer_view_touch(int x,int y);
#endif
