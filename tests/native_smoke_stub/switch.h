/* Host-only test doubles for adapter control flow, NEVER used in native build. */
#ifndef PLZ_HOST_SWITCH_STUB_H
#define PLZ_HOST_SWITCH_STUB_H
#include <stdbool.h>
#include <stdint.h>
typedef uint64_t u64;
typedef struct { bool consoleInitialised; } PrintConsole;
typedef struct { unsigned frame; } PadState;
enum { HidNpadStyleSet_NpadStandard = 1 };
#define HidNpadButton_X (UINT64_C(1)<<2)
#define HidNpadButton_Plus (UINT64_C(1)<<10)
#define HidNpadButton_Up (UINT64_C(1)<<13)
#define HidNpadButton_Down (UINT64_C(1)<<15)
PrintConsole *consoleInit(PrintConsole *p);
void consoleExit(PrintConsole *p);
void consoleUpdate(PrintConsole *p);
void consoleClear(void);
void padConfigureInput(unsigned n,unsigned styles);
void padInitializeDefault(PadState *pad);
void padUpdate(PadState *pad);
u64 padGetButtonsDown(PadState *pad);
bool appletMainLoop(void);
#endif
