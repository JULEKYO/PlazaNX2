#include <switch.h>
#include <string.h>
#include <stdio.h>
#include <physfs.h>

#include "../common/common.h"
#include "nx_graphics.h"
#include "nx_touch.h"
#include "../common/plaza.h"

#ifdef __SWITCH2__
#include <switch2/runtime/dynlink.h>

// The string that explains a program's load result, or StrId_Max for a
// result without one. The loader writes the details, such as a missing
// library's name, to sdmc:/kaihen/nro-cleanup.txt.
static StrId loadResultExplanation(Result result) {
    switch (result) {
    case DYNLINK_RESULT_NOT_LINKED:         return StrId_LoadResult_NotLinked;
    case DYNLINK_RESULT_LIBRARY_NOT_FOUND:  return StrId_LoadResult_LibraryNotFound;
    case DYNLINK_RESULT_LIBRARY_NOT_LOADED: return StrId_LoadResult_LibraryNotLoaded;
    case DYNLINK_RESULT_UNDEFINED_SYMBOL:   return StrId_LoadResult_UndefinedSymbol;
    case DYNLINK_RESULT_BAD_RELOCATION:     return StrId_LoadResult_BadRelocation;
    case DYNLINK_RESULT_PRELOAD_NOT_LOADED: return StrId_LoadResult_PreloadNotLoaded;
    case DYNLINK_RESULT_NO_RUNTIME_LIBRARY: return StrId_LoadResult_NoRuntimeLibrary;
    default:                                return StrId_Max;
    }
}
#endif

// Define the desired framebuffer resolution (here we set it to 720p).
#ifdef __SWITCH2__
// Switch 2 draws at the window's size, which follows the console's default
// resolution (switch2/ouncevk_platform.c); graphicsInit does not use these.
#define FB_WIDTH  1920
#define FB_HEIGHT 1080
#else
#define FB_WIDTH  1280
#define FB_HEIGHT 720
#endif

uint8_t* g_framebuf;
u32 g_framebuf_width;

PadState g_pad;
PadRepeater g_pad_repeater;

bool menuUpdateErrorScreen(void);

#ifdef PERF_LOG
u64 g_tickdiff_frame=0;
#endif

#ifdef ENABLE_AUDIO
void audio_initialize(void);
void audio_exit(void);
void audio_update(void);
void audio_click(void);
#endif

extern u32 __nx_applet_exit_mode;

#ifdef __SWITCH2__
/* Small per-run breadcrumbs: no loader/NAND writes, and no open FILE when
 * returning to the NRO loader. The last line identifies a stalled phase. */
static void exitTrace(bool first, const char *phase) {
    FILE *f=fopen("sdmc:/config/plazanx2/exit.log",first?"w":"a");
    if (f) { fprintf(f,"%s\n",phase); fclose(f); }
}
#else
#define exitTrace(first,phase) ((void)0)
#endif

int main(int argc, char **argv)
{
    bool error_screen=0;
    Result lastret=0;
    Result rc=0;
    char msg[768];
    char errormsg[256];//Can't use StrId for these error messages since it would be unavailable if textInit fails.

    #ifdef PERF_LOG
    u64 start_tick=0;
    #endif

    padConfigureInput(8, HidNpadStyleSet_NpadStandard);
    padInitializeAny(&g_pad);
    padRepeaterInitialize(&g_pad_repeater, 20, 10);
    hidSetNpadHandheldActivationMode(HidNpadHandheldActivationMode_Single);
    touchInit();

    memset(errormsg, 0, sizeof(errormsg));

    appletLockExit();
    appletSetScreenShotPermission(AppletScreenShotPermission_Enable);

    ColorSetId theme = ColorSetId_Light;
    /* System appearance is optional: keep the light default if the
     * service is unavailable, rather than skipping mandatory startup
     * and entering graphics with uninitialized assets and fonts. */
    Result theme_rc = setsysInitialize();
    if (R_SUCCEEDED(theme_rc)) {
        setsysGetColorSetId(&theme);
        setsysExit();
    }

    if (R_SUCCEEDED(rc)) {
        rc = textInit();
        if (R_FAILED(rc)) {
            snprintf(errormsg, sizeof(errormsg)-1, "Error: textInit() failed: 2%03d-%04d", R_MODULE(rc), R_DESCRIPTION(rc));
        }
    }

    if (R_SUCCEEDED(rc)) menuStartupPath();

    if (R_SUCCEEDED(rc)) {
        if (!PHYSFS_init(argv[0])) {
            rc = 1;
            snprintf(errormsg, sizeof(errormsg)-1, "Error: PHYSFS_init() failed: %s", PHYSFS_getErrorByCode(PHYSFS_getLastErrorCode()));
        }
    }

    if (R_SUCCEEDED(rc)) {
        rc = assetsInit();
        if (R_FAILED(rc)) {
            snprintf(errormsg, sizeof(errormsg)-1, "Error: assetsInit() failed: 2%03d-%04d", R_MODULE(rc), R_DESCRIPTION(rc));
        }
    }

    if (R_SUCCEEDED(rc)) themeStartup((ThemePreset)theme);

    if (R_SUCCEEDED(rc)) powerInit();

    if (R_SUCCEEDED(rc)) {
        rc = netloaderInit();
        if (R_FAILED(rc)) {
            snprintf(errormsg, sizeof(errormsg)-1, "Error: netloaderInit() failed: 2%03d-%04d", R_MODULE(rc), R_DESCRIPTION(rc));
        }
    }

    if (R_SUCCEEDED(rc) && !workerInit()) {
        rc = 1;
        snprintf(errormsg, sizeof(errormsg)-1, "Error: workerInit() failed.");
    }

    if (R_SUCCEEDED(rc) && !statusInit()) {
        rc = 1;
        snprintf(errormsg, sizeof(errormsg)-1, "Error: statusInit() failed.");
    }

    #ifdef __SWITCH2__
    // Load persistent organization preferences before the first app scan.
    if (R_SUCCEEDED(rc)) menuPlazaStartup();
    #endif
    if (R_SUCCEEDED(rc)) menuStartup();

    if (R_SUCCEEDED(rc)) {
        if (!launchInit()) {
            rc = 2;
            snprintf(errormsg, sizeof(errormsg)-1, "Error: launchInit() failed.");
        }
    }

    if (R_SUCCEEDED(rc) && !fontInitialize()) {
        rc = 3;
        snprintf(errormsg, sizeof(errormsg)-1, "Error: fontInitialize() failed.");
    }

    #ifdef ENABLE_AUDIO
    if (R_SUCCEEDED(rc)) audio_initialize();
    #endif

    if (R_SUCCEEDED(rc)) {
        lastret = envGetLastLoadResult();

        if (R_FAILED(lastret)) {
            memset(msg, 0, sizeof(msg));
            snprintf(msg, sizeof(msg)-1, "%s\n2%03d-%04d", textGetString(StrId_LastLoadResult), R_MODULE(lastret), R_DESCRIPTION(lastret));

            #ifdef __SWITCH2__
            const StrId explanation = loadResultExplanation(lastret);
            if (explanation != StrId_Max) {
                const size_t used = strlen(msg);
                snprintf(msg + used, sizeof(msg) - 1 - used, "\n\n%s\nDetails: sdmc:/kaihen/nro-cleanup.txt", textGetString(explanation));
                // The box draws no text at all if the text does not fit.
                menuCreateMsgBox(900, 420, msg);
            }
            else
            #endif
            menuCreateMsgBox(780, 300, msg);
        }
    }

    if (R_FAILED(rc)) {
        error_screen = 1;
        if (!errormsg[0])
            snprintf(errormsg, sizeof(errormsg), "Startup failed: 2%03d-%04d",
                     R_MODULE(rc), R_DESCRIPTION(rc));
    }

    if (!error_screen) {
        graphicsInit(FB_WIDTH, FB_HEIGHT);
    }
    else {
        consoleInit(NULL);
        printf("%s\n", errormsg);
        printf("Press the + button to exit.\n");
    }

    while (appletMainLoop())
    {
        // Scan the gamepad. This should be done once for each frame
        padUpdate(&g_pad);
        padRepeaterUpdate(&g_pad_repeater, padGetButtons(&g_pad) & (
            HidNpadButton_AnyLeft | HidNpadButton_AnyUp | HidNpadButton_AnyRight | HidNpadButton_AnyDown | HidNpadButton_ZL | HidNpadButton_ZR
        ));

        if (!error_screen) {
            if (!uiUpdate()) break;
            g_framebuf = graphicsFrameBegin(&g_framebuf_width);
            #ifdef PERF_LOG
            start_tick = armGetSystemTick();
            #endif
            #ifndef __SWITCH2__ // Switch 2 clears in the GPU render pass
            memset(g_framebuf, 237, g_framebuf_width * FB_HEIGHT);
            #endif
            menuLoop();
            #ifdef ENABLE_AUDIO
            audio_update();
            #endif
        }
        else {
            if (menuUpdateErrorScreen()) break;
        }

        if (!error_screen) {
            graphicsFrameEnd();

            #ifdef PERF_LOG
            g_tickdiff_frame = armGetSystemTick() - start_tick;
            #endif
        }
        else {
            consoleUpdate(NULL);
        }
    }

    exitTrace(true,"exit: stopping background tasks");
    /* Join anything that can still load/free render buffers before touching
     * those resources; the final stop survives a queued netloader starting. */
    netloaderShutdown();
    workerExit();
    statusExit();

    exitTrace(false,"exit: stopping audio");
    #ifdef ENABLE_AUDIO
    audio_exit();
    #endif

    exitTrace(false,"exit: releasing menu and asset buffers");
    #ifdef __SWITCH2__
    menuPlazaExit();
    #endif
    menuReleaseEntries();
    fontExit();
    assetsExit();

    exitTrace(false,"exit: closing graphics");
    if (!error_screen) {
        graphicsExit();
    }
    else {
        consoleExit(NULL);
        #ifndef __SWITCH2__
        __nx_applet_exit_mode = 1;
        #endif
    }

    exitTrace(false,"exit: releasing services");
    launchExit();
    netloaderExit();
    powerExit();
    if (PHYSFS_isInit()) PHYSFS_deinit();
    appletUnlockExit();

    /* No forced applet/process exit on Switch 2: upstream hbloader resumes
     * sdmc:/hbmenu.nro after a child NRO returns. Ordinary app launches
     * have already requested their next NRO via envSetNextLoad. */
    exitTrace(false,"exit: returning to loader");

    return 0;
}

u64 menuGetKeysDown(void) {
    u64 keys = padGetButtonsDown(&g_pad);
    keys |= padRepeaterGetButtons(&g_pad_repeater);
    return keys;
}

//This is implemented here due to the hid code.
bool menuUpdate(void) {
    bool exitflag = 0;
    menu_s* menu = menuGetCurrent();
    u64 down = menuGetKeysDown();
    ThemeLayoutObject *layoutobj = &themeCurrent.layoutObjects[ThemeLayoutId_MenuListTiles];
    int entries_count = layoutobj->posEnd[0];

    handleTouch(menu);
#ifdef ENABLE_AUDIO
    if(down&(HidNpadButton_A|HidNpadButton_B|HidNpadButton_X|HidNpadButton_AnyLeft|HidNpadButton_AnyRight|HidNpadButton_AnyUp|HidNpadButton_AnyDown|HidNpadButton_L|HidNpadButton_R|HidNpadButton_StickL|HidNpadButton_StickR))audio_click();
#endif
#ifdef __SWITCH2__
    if (menuPlazaSettings()) {
        if (down & HidNpadButton_B) menuPlazaCancel();
        else if (down & HidNpadButton_L) menuPlazaTab(false);
        else if (down & HidNpadButton_R) menuPlazaTab(true);
        else if (down & HidNpadButton_AnyUp) menuPlazaSettingMove(-1);
        else if (down & HidNpadButton_AnyDown) menuPlazaSettingMove(1);
        else if (down & HidNpadButton_AnyLeft) menuPlazaSettingChange(-1);
        else if (down & (HidNpadButton_AnyRight|HidNpadButton_A)) menuPlazaSettingChange(1);
        return 0;
    }
    /* Dedicated organization shortcuts, using real rising edges, not repeats. */
    u64 clicks=padGetButtonsDown(&g_pad)&(HidNpadButton_StickL|HidNpadButton_StickR);
    if(clicks && !menuIsMsgBoxOpen()) {
        PlazaFolderShortcut action=plazaShortcutPick(
            !!(clicks&HidNpadButton_StickL),!!(clicks&HidNpadButton_StickR),
            !!(padGetButtons(&g_pad)&HidNpadButton_ZL));
        if(action==PLAZA_SHORTCUT_NONE||menuPlazaQuickFolder(action))return 0;
    }
    if ((down & HidNpadButton_L) && !menuIsMsgBoxOpen()) { menuPlazaTab(false); return 0; }
    if ((down & HidNpadButton_R) && !menuIsMsgBoxOpen()) { menuPlazaTab(true); return 0; }
#endif

    // A confirmation box takes only its two choices, and Plus to exit.
    if (menuIsConfirmMsgBoxOpen())
    {
        if (down & HidNpadButton_A)
            menuHandleAButton();
        else if (down & HidNpadButton_B)
            launchMenuBackTask();
        else if (down & HidNpadButton_Plus)
            exitflag = 1;
        return exitflag;
    }

    if (down & HidNpadButton_Y)
    {
        launchMenuNetloaderTask();
    }
    else if (down & HidNpadButton_X)
    {
        menuHandleXButton();
    }
    else if (down & HidNpadButton_A)
    {
        menuHandleAButton();
    }
    else if (down & HidNpadButton_B)
    {
        launchMenuBackTask();
    }
    else if(down & HidNpadButton_Minus){
        themeMenuStartup();
    }
    else if (down & HidNpadButton_Plus)
    {
        exitflag = 1;
    }
    else if (menu->nEntries > 0)
    {
#ifdef __SWITCH2__
        if (menuPlazaGrid()&&!menuIsMsgBoxOpen()) {
            int dx=!!(down&HidNpadButton_AnyRight)-!!(down&HidNpadButton_AnyLeft);
            int dy=!!(down&HidNpadButton_AnyDown)-!!(down&HidNpadButton_AnyUp);
            int pg=!!(down&HidNpadButton_ZR)-!!(down&HidNpadButton_ZL);
            menu->curEntry=plazaMove(&plazaPrefs,menu->curEntry,menu->nEntries,dx,dy,pg);
            return 0;
        }
#endif
        int move = 0;

        if (down & HidNpadButton_AnyLeft) move--;
        if (down & HidNpadButton_AnyRight) move++;
        if (down & (HidNpadButton_AnyDown | HidNpadButton_ZL)) move-=entries_count;
        if (down & (HidNpadButton_AnyUp | HidNpadButton_ZR)) move+=entries_count;

        int newEntry = menu->curEntry + move;
        if (newEntry < 0) newEntry = 0;
        if (newEntry >= menu->nEntries) newEntry = menu->nEntries-1;
        menu->curEntry = newEntry;
    }

    return exitflag;
}

bool menuUpdateErrorScreen(void) {
    bool exitflag = 0;
    u64 down = menuGetKeysDown();

    if (down & HidNpadButton_Plus)
    {
        exitflag = 1;
    }

    return exitflag;
}
