/* SPDX-License-Identifier: ISC */
#pragma once
#include <stdbool.h>
typedef enum {
    PLAZA_SHORTCUT_NONE=0,
    PLAZA_SHORTCUT_CREATE,
    PLAZA_SHORTCUT_REVEAL,
    PLAZA_SHORTCUT_HIDE
} PlazaFolderShortcut;
/* Only stick-click rising edges are accepted: a held/repeated ZL cannot
 * accidentally repeat an irreversible filesystem action. Simultaneous
 * stick clicks are consumed, but intentionally perform no action. */
static inline PlazaFolderShortcut plazaShortcutPick(bool leftClick,bool rightClick,bool zlHeld) {
    if(leftClick==rightClick)return PLAZA_SHORTCUT_NONE;
    if(leftClick)return PLAZA_SHORTCUT_CREATE;
    return zlHeld?PLAZA_SHORTCUT_HIDE:PLAZA_SHORTCUT_REVEAL;
}
