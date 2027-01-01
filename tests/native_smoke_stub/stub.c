/* Host-only dummy adapter callbacks. Executes the real session, not a GPU. */
#include "switch.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static PrintConsole console;
static unsigned loops,updates;
PrintConsole *consoleInit(PrintConsole *p) {
    (void)p;
    console.consoleInitialised = !getenv("PLZ_TEST_INIT_FAIL");
    return &console;
}
void consoleExit(PrintConsole *p) {
    assert(p==&console);
    printf("HOST_STUB_EXIT updates=%u\n",updates);
    p->consoleInitialised=false;
}
void consoleUpdate(PrintConsole *p) {assert(p==&console&&p->consoleInitialised);updates++;}
void consoleClear(void) {}
void padConfigureInput(unsigned n,unsigned styles) {assert(n==1&&styles==HidNpadStyleSet_NpadStandard);}
void padInitializeDefault(PadState *pad) {pad->frame=0;}
void padUpdate(PadState *pad) {pad->frame++;}
u64 padGetButtonsDown(PadState *pad) {
    return pad->frame==15?HidNpadButton_X:pad->frame==30?HidNpadButton_Down:pad->frame==45?HidNpadButton_Plus:0;
}
bool appletMainLoop(void) {return ++loops<100;}
