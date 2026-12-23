/* SPDX-License-Identifier: ISC */
#include <assert.h>
#include "plaza_shortcuts.h"
int main(void){
    for(int zl=0;zl<=1;zl++){
        assert(plazaShortcutPick(false,false,zl)==PLAZA_SHORTCUT_NONE);
        assert(plazaShortcutPick(true,true,zl)==PLAZA_SHORTCUT_NONE);
        assert(plazaShortcutPick(true,false,zl)==PLAZA_SHORTCUT_CREATE);
        assert(plazaShortcutPick(false,true,zl)==(zl?PLAZA_SHORTCUT_HIDE:PLAZA_SHORTCUT_REVEAL));
    }
}
