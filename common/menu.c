#include <time.h>
#include "common.h"
#include "netloader.h"
#include "plaza.h"
#include "plaza_org.h"
#include "plaza_media.h"
#ifdef __SWITCH2__
#include "plaza_nup_scan.h"
#include "plaza_theme.h"
#include "plaza_theme_image.h"
#include "../switch2/vector_assets.h"
#endif

#ifndef __SWITCH__
#include "switch/runtime/nxlink.h"
#endif

double menuTimer;

char rootPathBase[PATH_MAX];
char rootPath[PATH_MAX+8];

uint8_t *folder_icon_large, *folder_icon_small;
uint8_t *invalid_icon_large, *invalid_icon_small;
uint8_t *theme_icon_large, *theme_icon_small;

void computeFrontGradient(color_t baseColor, int height);

void menuLoadFileassoc(void);

char *menuGetRootPath(void) {
    return rootPath;
}

char *menuGetRootBasePath(void) {
    return rootPathBase;
}

static void launchMenuEntryConfirmed(void* arg) {
    launchMenuEntry((menuEntry_s*)arg);
}

void launchMenuEntryTask(menuEntry_s* arg) {
    menuEntry_s* me = arg;
    if (me->type == ENTRY_TYPE_FOLDER)
        menuScan(me->path);
        //changeDirTask(me->path);
    else if(me->type == ENTRY_TYPE_THEME)
        launchApplyThemeTask(me);
    else if (launchMenuEntryNeedsPlatformWarning(me))
        menuCreateConfirmMsgBox(780, 300, textGetString(StrId_Switch1Warning), launchMenuEntryConfirmed, me);
    else
        launchMenuEntry(me);
}

void toggleStarState(menuEntry_s* arg) {
    menuEntry_s* me = arg;
    if (me->starred) {
        if (fileExists(me->starpath))
            remove(me->starpath);
    } else {
        if (!fileExists(me->starpath)) {
            FILE* f  = fopen(me->starpath, "w");
            if (f) fclose(f);
        }
    }
    me->starred = fileExists(me->starpath);
    //todo: error handling/message?

    menuReorder();
    menu_s* menu = menuGetCurrent();
    menuEntry_s* meSearch = menu->firstEntry;
    menu->curEntry = -1;
    int i = 0;
    while (menu->curEntry < 0) {
        if (me == meSearch)
            menu->curEntry = i;
        else {
            meSearch = meSearch->next;
            i++;
        }
    }
}

static enum
{
    HBMENU_DEFAULT,
    HBMENU_NETLOADER_ACTIVE,
    HBMENU_NETLOADER_ERROR,
    HBMENU_NETLOADER_SUCCESS,
    HBMENU_THEME_MENU,
} hbmenu_state = HBMENU_DEFAULT;

void launchMenuNetloaderTask() {
    if(hbmenu_state == HBMENU_DEFAULT)
        workerSchedule(netloaderTask, NULL);
}

void launchMenuBackTask() {
    if (hbmenu_state != HBMENU_NETLOADER_ACTIVE && menuIsConfirmMsgBoxOpen()) {
        menuCloseMsgBox();
        return;
    }

    if(hbmenu_state == HBMENU_NETLOADER_ACTIVE) {
        netloaderSignalExit();
    }
    else if(hbmenu_state == HBMENU_THEME_MENU) {
        hbmenu_state = HBMENU_DEFAULT;
        menuScan(rootPath);
    }
    else {
        menuScan("..");
    }

}

void menuHandleAButton(void) {
    menu_s* menu = menuGetCurrent();

    if (hbmenu_state != HBMENU_NETLOADER_ACTIVE && menuIsConfirmMsgBoxOpen()) {
        menuConfirmMsgBox();
    }
    else if (hbmenu_state != HBMENU_NETLOADER_ACTIVE && menuIsMsgBoxOpen()) {
        menuCloseMsgBox();
    }
    else if (menu->nEntries > 0 && (hbmenu_state == HBMENU_DEFAULT || hbmenu_state == HBMENU_THEME_MENU))
    {
        int i;
        menuEntry_s* me;
        for (i = 0, me = menu->firstEntry; i != menu->curEntry; i ++, me = me->next);
        launchMenuEntryTask(me);
        //workerSchedule(launchMenuEntryTask, me);
    }
}

void menuHandleXButton(void) {
    menu_s* menu = menuGetCurrent();

    if (menu->nEntries > 0 && hbmenu_state == HBMENU_DEFAULT) {
        int i;
        menuEntry_s* me;
        for (i = 0, me = menu->firstEntry; i != menu->curEntry; i ++, me = me->next);
        toggleStarState(me);
    }
}

void menuStartupCommon(void) {
    FreeImageBuffer(folder_icon_large);
    FreeImageBuffer(folder_icon_small);
    FreeImageBuffer(invalid_icon_large);
    FreeImageBuffer(invalid_icon_small);
    FreeImageBuffer(theme_icon_large);
    FreeImageBuffer(theme_icon_small);

    ThemeLayoutObject *layoutobj = &themeCurrent.layoutObjects[ThemeLayoutId_MenuActiveEntryIcon];
    ThemeLayoutObject *layoutobj2 = &themeCurrent.layoutObjects[ThemeLayoutId_MenuListIcon];
    assetsDataEntry *data = NULL;

    assetsGetData(AssetId_folder_icon, &data);
    folder_icon_large = downscaleImg(data->buffer, layoutobj->imageSize[0], layoutobj->imageSize[1], layoutobj->size[0], layoutobj->size[1], data->imageMode);
    folder_icon_small = downscaleImg(data->buffer, layoutobj->imageSize[0], layoutobj->imageSize[1], layoutobj2->size[0], layoutobj2->size[1], data->imageMode);
    #ifdef __SWITCH2__
    // The resized copies are drawn from the asset's vector too.
    renderAliasImageVector(folder_icon_large, data->buffer);
    renderAliasImageVector(folder_icon_small, data->buffer);
    #endif
    assetsGetData(AssetId_invalid_icon, &data);
    invalid_icon_large = downscaleImg(data->buffer, layoutobj->imageSize[0], layoutobj->imageSize[1], layoutobj->size[0], layoutobj->size[1], data->imageMode);
    invalid_icon_small = downscaleImg(data->buffer, layoutobj->imageSize[0], layoutobj->imageSize[1], layoutobj2->size[0], layoutobj2->size[1], data->imageMode);
    #ifdef __SWITCH2__
    renderAliasImageVector(invalid_icon_large, data->buffer);
    renderAliasImageVector(invalid_icon_small, data->buffer);
    #endif
    if(themeGlobalPreset == THEME_PRESET_DARK)
        assetsGetData(AssetId_theme_icon_dark, &data);
    else
        assetsGetData(AssetId_theme_icon_light, &data);
    theme_icon_large = downscaleImg(data->buffer, layoutobj->imageSize[0], layoutobj->imageSize[1], layoutobj->size[0], layoutobj->size[1], data->imageMode);
    theme_icon_small = downscaleImg(data->buffer, layoutobj->imageSize[0], layoutobj->imageSize[1], layoutobj2->size[0], layoutobj2->size[1], data->imageMode);
    #ifdef __SWITCH2__
    renderAliasImageVector(theme_icon_large, data->buffer);
    renderAliasImageVector(theme_icon_small, data->buffer);
    #endif

    layoutobj = &themeCurrent.layoutObjects[ThemeLayoutId_FrontWave];
    computeFrontGradient(themeCurrent.frontWaveColor, layoutobj->size[1]);
}

void menuThemeSelectCurrentEntry(void) {
    menu_s* menu = menuGetCurrent();
    char themePath[PATH_MAX] = {0};
    GetThemePathFromConfig(themePath, PATH_MAX);
    if (themePath[0]==0) menu->curEntry = 0;
    else {
        int i;
        menuEntry_s* me;
        for (i = 0, me = menu->firstEntry; me != NULL; i ++, me = me->next) {
            if (strcmp(me->path, themePath)==0) {
                menu->curEntry = i;
                break;
            }
        }
    }
}

void launchApplyThemeTask(menuEntry_s* arg) {
    const char* themePath = arg->path;
    menu_s* menu = menuGetCurrent();
    SetThemePathToConfig(themePath);
    themeStartup(themeGlobalPreset);
    menuStartupCommon();
    menuLoadFileassoc();
    if (hbmenu_state == HBMENU_THEME_MENU) { // Normally this should never be used outside of theme-menu.
        themeMenuScan(menu->dirname);
        menuThemeSelectCurrentEntry();
    } else menuScan(menu->dirname);
}

bool menuIsNetloaderActive(void) {
    return hbmenu_state == HBMENU_NETLOADER_ACTIVE;
}

#ifdef __SWITCH2__
// Switch 2 draws image buffers as cached GPU textures (switch2/render.h).
static void drawImage(int x, int y, int width, int height, const uint8_t *image, ImageMode mode) {
    enum RenderImageFormat format = mode == IMAGE_MODE_RGB24 ? RenderImageFormat_Rgb24 : RenderImageFormat_Rgba32;
    renderImage(image, x, y, width, height, format, 0xffffffffu);
}

// Draws an image_width x image_height image at width x height, scaled on the GPU.
static void drawImageScaled(int x, int y, int width, int height, const uint8_t *image, int image_width, int image_height, ImageMode mode) {
    enum RenderImageFormat format = mode == IMAGE_MODE_RGB24 ? RenderImageFormat_Rgb24 : RenderImageFormat_Rgba32;
    renderImageScaled(image, image_width, image_height, x, y, width, height, format, 0xffffffffu);
}

static void drawIcon(int x, int y, int width, int height, const uint8_t *image, color_t color) {
    renderImage(image, x, y, width, height, RenderImageFormat_AlphaMask, color.abgr | 0xff000000u);
}
#else
//Draws an RGB888 or RGBA8888 image.
static void drawImage(int x, int y, int width, int height, const uint8_t *image, ImageMode mode) {
    int tmpx, tmpy;
    int pos;
    color_t current_color;

    for (tmpy=0; tmpy<height; tmpy++) {
        for (tmpx=0; tmpx<width; tmpx++) {
            switch (mode) {
                case IMAGE_MODE_RGB24:
                    pos = ((tmpy*width) + tmpx) * 3;
                    current_color = MakeColor(image[pos+0], image[pos+1], image[pos+2], 255);
                    break;

                case IMAGE_MODE_RGBA32:
                    pos = ((tmpy*width) + tmpx) * 4;
                    current_color = MakeColor(image[pos+0], image[pos+1], image[pos+2], image[pos+3]);
                    break;
            }

            DrawPixel(x+tmpx, y+tmpy, current_color);
        }
    }
}

//Draws an RGBA8888 image masked by the passed color.
static void drawIcon(int x, int y, int width, int height, const uint8_t *image, color_t color) {
    int tmpx, tmpy;
    int pos;
    color_t current_color;

    for (tmpy=0; tmpy<height; tmpy++) {
        for (tmpx=0; tmpx<width; tmpx++) {
            pos = ((tmpy*width) + tmpx) * 4;
            current_color = MakeColor(color.r, color.g, color.b, image[pos+3]);
            DrawPixel(x+tmpx, y+tmpy, current_color);
        }
    }
}
#endif

static void drawEntry(menuEntry_s* me, int off_x, int is_active) {
    ThemeLayoutObject *layoutobj = &themeCurrent.layoutObjects[ThemeLayoutId_MenuList];
    int x, y;
    int start_y = layoutobj->posStart[1];//*(n % 2);
    int end_y = start_y + layoutobj->size[1];
    int start_x = off_x;//(n / 2);
    int end_x = start_x + layoutobj->size[0];
    int j;

    const uint8_t *smallimg = NULL;
    const uint8_t *largeimg = NULL;
    const char *strptr = NULL;
    char tmpstr[1024];

    int border_start_x, border_end_x;
    int border_start_y, border_end_y;
    color_t border_color = themeCurrent.borderColor;

    int shadow_start_y, shadow_y;
    int shadow_inset;
    color_t shadow_color;
    uint8_t shadow_alpha_base = 80;
    float highlight_multiplier;
    int shadow_size = 4;

    if (is_active) {
        highlight_multiplier = fmax(0.0, fabs(fmod(menuTimer, 1.0) - 0.5) / 0.5);
        border_color = MakeColor(themeCurrent.highlightColor.r + (themeCurrent.highlightGradientEdgeColor.r - themeCurrent.highlightColor.r) * highlight_multiplier, themeCurrent.highlightColor.g + (themeCurrent.highlightGradientEdgeColor.g - themeCurrent.highlightColor.g) * highlight_multiplier, themeCurrent.highlightColor.b + (themeCurrent.highlightGradientEdgeColor.b - themeCurrent.highlightColor.b) * highlight_multiplier, 255);
        border_start_x = start_x-6;
        border_end_x = end_x+6;
        border_start_y = start_y-5;
        border_end_y = end_y+5;
    }
    else {
        border_start_x = start_x-4;
        border_end_x = end_x+4;
        border_start_y = start_y-3;
        border_end_y = end_y+3;
    }

    //{
        for (x=border_start_x; x<border_end_x; x+=4) {
            Draw4PixelsRaw(x, end_y    , border_color);
            Draw4PixelsRaw(x, start_y-1, border_color);
            Draw4PixelsRaw(x, end_y  +1, border_color);
            Draw4PixelsRaw(x, start_y-2, border_color);
            Draw4PixelsRaw(x, end_y  +2, border_color);
            Draw4PixelsRaw(x, start_y-3, border_color);
            Draw4PixelsRaw(x, end_y  +3, border_color);

            if (is_active) {
                Draw4PixelsRaw(x, start_y-3, border_color);
                Draw4PixelsRaw(x, end_y  +3, border_color);
                Draw4PixelsRaw(x, start_y-4, border_color);
                Draw4PixelsRaw(x, end_y  +4, border_color);
                Draw4PixelsRaw(x, start_y-5, border_color);
                Draw4PixelsRaw(x, end_y  +5, border_color);
                shadow_start_y = 6;
            }
            else {
                shadow_start_y = 4;
            }

            for (shadow_y=shadow_start_y; shadow_y < shadow_start_y+shadow_size; shadow_y++) {
                shadow_color = MakeColor(0, 0, 0, shadow_alpha_base * (1.0 - (float)(shadow_y - shadow_start_y) / ((float)shadow_size)));
                shadow_inset =(shadow_y-shadow_start_y);

                if (x >= border_start_x + shadow_inset && x < border_end_x - shadow_inset) {
                    for (j=0; j<4; j++) DrawPixel(x+j, end_y  +shadow_y, shadow_color);
                }
            }
        }

        for (y=border_start_y; y<border_end_y; y++) {
            DrawPixelRaw(start_x  , y, border_color);
            DrawPixelRaw(end_x    , y, border_color);
            DrawPixelRaw(start_x-1, y, border_color);
            DrawPixelRaw(end_x  +1, y, border_color);
            DrawPixelRaw(start_x-2, y, border_color);
            DrawPixelRaw(end_x  +2, y, border_color);
            DrawPixelRaw(start_x-3, y, border_color);
            DrawPixelRaw(end_x  +3, y, border_color);
            DrawPixelRaw(start_x-4, y, border_color);

            if (is_active) {
                DrawPixelRaw(end_x  +4, y, border_color);
                DrawPixelRaw(start_x-5, y, border_color);
                DrawPixelRaw(end_x  +5, y, border_color);
                DrawPixelRaw(start_x-6, y, border_color);
            }
        }
    //}

    for (y=start_y; y<end_y; y++) {
        for (x=start_x; x<end_x; x+=4) {
            Draw4PixelsRaw(x, y, themeCurrent.borderColor);
        }
    }

    ImageMode iconmode = IMAGE_MODE_RGB24;
    bool entryicon = false;

    if (me->icon_gfx_small && me->icon_gfx) {
        smallimg = me->icon_gfx_small;
        largeimg = me->icon_gfx;
        iconmode = me->icon_mode;
        entryicon = true;
    }
    else if (me->type == ENTRY_TYPE_FOLDER) {
        smallimg = folder_icon_small;
        largeimg = folder_icon_large;
    }
    else if (me->type == ENTRY_TYPE_THEME){
        smallimg = theme_icon_small;
        largeimg = theme_icon_large;
    }
    else {
        smallimg = invalid_icon_small;
        largeimg = invalid_icon_large;
    }

    if (smallimg) {
        layoutobj = &themeCurrent.layoutObjects[ThemeLayoutId_MenuListIcon];
#ifdef __SWITCH2__
        // The small icon is downscaled for a 720p screen and looks blocky once
        // the menu is scaled for 1080p or 4K: scale the large icon instead.
        const ThemeLayoutObject *largeobj = &themeCurrent.layoutObjects[ThemeLayoutId_MenuActiveEntryIcon];
        if (entryicon)
            drawImageScaled(start_x + layoutobj->posStart[0], start_y + layoutobj->posStart[1], layoutobj->size[0], layoutobj->size[1], largeimg, largeobj->size[0], largeobj->size[1], iconmode);
        else
            drawImage(start_x + layoutobj->posStart[0], start_y + layoutobj->posStart[1], layoutobj->size[0], layoutobj->size[1], smallimg, iconmode);
#else
        (void)entryicon;
        drawImage(start_x + layoutobj->posStart[0], start_y + layoutobj->posStart[1], layoutobj->size[0], layoutobj->size[1], smallimg, iconmode);
#endif
    }

    layoutobj = &themeCurrent.layoutObjects[ThemeLayoutId_MenuActiveEntryIcon];
    if (is_active && largeimg && layoutobj->visible) {
        drawImage(layoutobj->posStart[0], layoutobj->posStart[1], layoutobj->size[0], layoutobj->size[1], largeimg, iconmode);

        shadow_start_y = layoutobj->posStart[1]+layoutobj->size[1];
        border_start_x = layoutobj->posStart[0];
        border_end_x = layoutobj->posStart[0]+layoutobj->size[0];

        for (shadow_y=shadow_start_y; shadow_y <shadow_start_y+shadow_size; shadow_y++) {
            for (x=border_start_x; x<border_end_x; x++) {
                shadow_color = MakeColor(0, 0, 0, shadow_alpha_base * (1.0 - (float)(shadow_y - shadow_start_y) / ((float)shadow_size)));
                shadow_inset =(shadow_y-shadow_start_y);

                if (x >= border_start_x + shadow_inset && x <= border_end_x - shadow_inset) {
                    DrawPixel(x, shadow_y, shadow_color);
                }
            }
        }
    }

    if (me->type != ENTRY_TYPE_THEME)
        strptr = me->starred ? themeCurrent.labelStarOnText : "";
    else
        strptr = "";

    memset(tmpstr, 0, sizeof(tmpstr));
    snprintf(tmpstr, sizeof(tmpstr)-1, "%s%s", strptr, me->name);

    layoutobj = &themeCurrent.layoutObjects[ThemeLayoutId_MenuListName];
    DrawTextTruncate(layoutobj->font, start_x + layoutobj->posStart[0], start_y + layoutobj->posStart[1], themeCurrent.borderTextColor, tmpstr, layoutobj->size[0], "...");

    if (is_active) {
        layoutobj = &themeCurrent.layoutObjects[ThemeLayoutId_MenuActiveEntryName];
        if (layoutobj->visible) DrawTextTruncate(layoutobj->font, layoutobj->posStart[0], layoutobj->posStart[1], themeCurrent.textColor, tmpstr, layoutobj->size[0], "...");

        if (me->type != ENTRY_TYPE_FOLDER) {
            memset(tmpstr, 0, sizeof(tmpstr));
            snprintf(tmpstr, sizeof(tmpstr)-1, "%s: %s", textGetString(StrId_AppInfo_Author), me->author);
            layoutobj = &themeCurrent.layoutObjects[ThemeLayoutId_MenuActiveEntryAuthor];
            if (layoutobj->visible) DrawText(layoutobj->font, layoutobj->posStart[0], layoutobj->posStart[1], themeCurrent.textColor, tmpstr);

            memset(tmpstr, 0, sizeof(tmpstr));
            snprintf(tmpstr, sizeof(tmpstr)-1, "%s: %s", textGetString(StrId_AppInfo_Version), me->version);
            layoutobj = &themeCurrent.layoutObjects[ThemeLayoutId_MenuActiveEntryVersion];
            if (layoutobj->visible) DrawText(layoutobj->font, layoutobj->posStart[0], layoutobj->posStart[1], themeCurrent.textColor, tmpstr);

            if (me->type != ENTRY_TYPE_THEME && me->abi_revision < NRO_ABI_CURRENT_REVISION) {
                strptr = textGetString(StrId_RecompileWarning);
                layoutobj = &themeCurrent.layoutObjects[ThemeLayoutId_MenuActiveEntryRecompileWarning];
                if (layoutobj->visible) DrawText(layoutobj->font, layoutobj->posStart[0], layoutobj->posStart[1], themeCurrent.attentionTextColor, strptr);
            }
        }
    }
}

color_t frontWaveGradient[720];

void computeFrontGradient(color_t baseColor, int height) {
    int y;
    int alpha;
    float dark_mult, dark_sub = 75;
    color_t color;

    if (height < 0 || height > 720) return;

    for (y=0; y<720; y++) {
        alpha = y - (720 - height);

        if (alpha < 0)
            color = baseColor;
        else {
            dark_mult = clamp((float)(alpha - 50) / (float)height, 0.0, 1.0);
            color = MakeColor(baseColor.r - dark_sub * dark_mult, baseColor.g - dark_sub * dark_mult, baseColor.b - dark_sub * dark_mult, 255);
        }

        frontWaveGradient[y] = color;
    }
}

void menuStartupPath(void) {
    char tmp_path[PATH_MAX+28];

    #ifdef __SWITCH__
    strncpy(rootPathBase, "sdmc:", sizeof(rootPathBase)-1);
    #else
    getcwd(rootPathBase, sizeof(rootPathBase));
    #endif
    snprintf(rootPath, sizeof(rootPath)-1, "%s%s%s", rootPathBase, DIRECTORY_SEPARATOR, "switch");

    struct stat st = {0};

    if (stat(rootPath, &st) == -1) {
        mkdir(rootPath, 0755);
    }

    snprintf(tmp_path, sizeof(tmp_path)-1, "%s/config/nx-hbmenu/themes", rootPathBase);
    if (stat(tmp_path, &st) == -1) {
        snprintf(tmp_path, sizeof(tmp_path)-1, "%s/config", rootPathBase);
        mkdir(tmp_path, 0755);

        snprintf(tmp_path, sizeof(tmp_path)-1, "%s/config/nx-hbmenu", rootPathBase);
        mkdir(tmp_path, 0755);

        snprintf(tmp_path, sizeof(tmp_path)-1, "%s/config/nx-hbmenu/themes", rootPathBase);
        mkdir(tmp_path, 0755);
    }

    snprintf(tmp_path, sizeof(tmp_path)-1, "%s/config/nx-hbmenu/fileassoc", rootPathBase);
    if (stat(tmp_path, &st) == -1) {
        mkdir(tmp_path, 0755);
    }
}

void menuLoadFileassoc(void) {
    char tmp_path[PATH_MAX+28];

    memset(tmp_path, 0, sizeof(tmp_path)-1);
    snprintf(tmp_path, sizeof(tmp_path)-1, "%s/config/nx-hbmenu/fileassoc", rootPathBase);
    menuFileassocScan(tmp_path);
}

void menuStartup(void) {
    menuLoadFileassoc();

    menuScan(rootPath);

    menuStartupCommon();
}

void themeMenuStartup(void) {
    if(hbmenu_state != HBMENU_DEFAULT) return;
    hbmenu_state = HBMENU_THEME_MENU;
    char tmp_path[PATH_MAX+25];

    snprintf(tmp_path, sizeof(tmp_path)-1, "%s%s%s%s%s%s%s", rootPathBase, DIRECTORY_SEPARATOR, "config", DIRECTORY_SEPARATOR, "nx-hbmenu" , DIRECTORY_SEPARATOR, "themes");

    themeMenuScan(tmp_path);
    menuThemeSelectCurrentEntry();
}

color_t waveBlendAdd(color_t a, color_t b, float alpha) {
    return MakeColor(a.r*(1.0f-alpha) + b.r*alpha, a.g*(1.0f-alpha) + b.g*alpha, a.b*(1.0f-alpha) + b.b*alpha, 255);
}

#ifdef __SWITCH2__
// Switch 2 draws the same columns as upstream as GPU rectangles. Rows that
// upstream mixes with the existing pixel (the anti-aliased top edge, and
// every row with enableWaveBlending) blend on the GPU instead of reading the
// framebuffer back. Below them each column is one filled rectangle.
// Columns do not overlap, so all edge rows are drawn before all fills; this
// keeps the fills, which may use the gradient texture, in one draw.
typedef struct {
    float top_y;      // upstream's wave_top_y
    int fill_start_y; // first row of the filled rectangle
    int end_y;        // one past the last row upstream draws
} waveColumn_s;

static waveColumn_s waveColumnAt(int id, int x, float timer, int height, float phase, float speed) {
    waveColumn_s column;
    int y;

    column.top_y = approxSin(x*speed/1280.0+timer+phase) * 10.0 + height;

    // Upstream stops at 720, or for waves 0 and 1 after y > top + 30.
    column.end_y = 720;
    if (id != 2 && floorf(column.top_y + 30) + 1 < column.end_y)
        column.end_y = floorf(column.top_y + 30) + 1;

    // Upstream blends rows with alpha (y - top) below 1.0 when wave blending,
    // and anti-aliases rows below 0.3 otherwise; the rest are uniform.
    float edge_alpha = themeCurrent.enableWaveBlending ? 1.0 : 0.3;
    y = column.top_y;
    while (y < column.end_y && y - column.top_y < edge_alpha)
        y++;
    column.fill_start_y = y;

    return column;
}

static uint32_t waveAlpha(float coverage) {
    return (uint32_t)roundf(clamp(coverage, 0.0, 1.0) * 255.0f) << 24;
}

void drawWave(int id, float timer, color_t color, int height, float phase, float speed) {
    int x, y;
    float alpha;
    uint32_t rgb = color.abgr & 0xffffffu;
    waveColumn_s column;

    if (height < 0 || height > 720) return;
    height = 720 - height;

    for (x=0; x<1280; x++) {
        column = waveColumnAt(id, x, timer, height, phase, speed);

        for (y=column.top_y; y<column.fill_start_y; y++) {
            alpha = y-column.top_y;
            if (themeCurrent.enableWaveBlending)
                renderRect(x, y, x+1, y+1, rgb | waveAlpha(clamp(alpha, 0.0, 1.0) * 0.3));
            else // anti-aliasing
                renderRect(x, y, x+1, y+1, rgb | waveAlpha(1.0 - fabs(alpha)));
        }
    }

    for (x=0; x<1280; x++) {
        column = waveColumnAt(id, x, timer, height, phase, speed);

        if (themeCurrent.enableWaveBlending)
            renderRect(x, column.fill_start_y, x+1, column.end_y, rgb | waveAlpha(0.3));
        else if (id == 2)
            renderGradientRect(x, column.fill_start_y, x+1, column.end_y, &frontWaveGradient[0].abgr);
        else
            renderRect(x, column.fill_start_y, x+1, column.end_y, rgb | 0xff000000u);
    }
}
#else
void drawWave(int id, float timer, color_t color, int height, float phase, float speed) {
    int x, y;
    float wave_top_y, alpha, one_minus_alpha;
    color_t existing_color, new_color;

    if (height < 0 || height > 720) return;
    height = 720 - height;

    for (x=0; x<1280; x++) {
        wave_top_y = approxSin(x*speed/1280.0+timer+phase) * 10.0 + height;

        for (y=wave_top_y; y<720; y++) {
            if (id != 2 && y > wave_top_y + 30)
                break;

            alpha = y-wave_top_y;

            if (themeCurrent.enableWaveBlending) {
                existing_color = FetchPixelColor(x, y);
                new_color = waveBlendAdd(existing_color, color, clamp(alpha, 0.0, 1.0) * 0.3);
            }
            else if (alpha >= 0.3) {
                if (id == 2) {
                    new_color = frontWaveGradient[y];
                }
                else { // no anti-aliasing
                    new_color = color;
                }
            }
            else { // anti-aliasing
                existing_color = FetchPixelColor(x, y);
                alpha = fabs(alpha);
                one_minus_alpha = (1.0 - alpha);
                new_color = MakeColor(color.r * one_minus_alpha + existing_color.r * alpha, color.g * one_minus_alpha + existing_color.g * alpha, color.b * one_minus_alpha + existing_color.b * alpha, 255);
            }

            DrawPixelRaw(x, y, new_color);
        }
    }
}
#endif

void drawCharge() {
    char chargeString[5];
    uint32_t batteryCharge;
    bool isCharging;
    bool validPower;

    validPower = powerGetDetails(&batteryCharge, &isCharging);

    if (validPower)
    {
        batteryCharge = (batteryCharge > 100) ? 100 : batteryCharge;

        sprintf(chargeString, "%d%%", batteryCharge);

        ThemeLayoutObject *layoutobj = &themeCurrent.layoutObjects[ThemeLayoutId_BatteryCharge];

        if (layoutobj->visible) {
            int tmpX = GetTextXCoordinate(layoutobj->font, layoutobj->posStart[0], chargeString, 'r');
            DrawText(layoutobj->font, tmpX, layoutobj->posStart[1], themeCurrent.textColor, chargeString);
        }

        layoutobj = &themeCurrent.layoutObjects[ThemeLayoutId_BatteryIcon];
        assetsDataEntry *data = NULL;
        assetsGetData(AssetId_battery_icon, &data);
        if (layoutobj->visible) drawIcon(layoutobj->posStart[0], layoutobj->posStart[1], data->imageSize[0], data->imageSize[1], data->buffer, themeCurrent.textColor);

        layoutobj = &themeCurrent.layoutObjects[ThemeLayoutId_ChargingIcon];
        assetsGetData(AssetId_charging_icon, &data);
        if (isCharging && layoutobj->visible)
            drawIcon(layoutobj->posStart[0], layoutobj->posStart[1], data->imageSize[0], data->imageSize[1], data->buffer, themeCurrent.textColor);
    }
}

void drawNetwork(int tmpX, AssetId id) {
    ThemeLayoutObject *layoutobj = &themeCurrent.layoutObjects[ThemeLayoutId_NetworkIcon];
    assetsDataEntry *data = NULL;
    assetsGetData(id, &data);
    if (layoutobj->visible) drawIcon(layoutobj->posType ? tmpX + layoutobj->posStart[0] : layoutobj->posStart[0], layoutobj->posStart[1], data->imageSize[0], data->imageSize[1], data->buffer, themeCurrent.textColor);
}

u32 drawStatus() {
    bool netstatusFlag=0;
    bool temperatureFlag=0;
    s32 temperature=0;
    AssetId id;

    char tmpstr[32];

    time_t unixTime = time(NULL);
    struct tm* timeStruct = localtime((const time_t *)&unixTime);

    int hours = timeStruct->tm_hour;
    int minutes = timeStruct->tm_min;
    int seconds = timeStruct->tm_sec;

    snprintf(tmpstr, sizeof(tmpstr)-1, "%02d:%02d:%02d", hours, minutes, seconds);

    ThemeLayoutObject *layoutobj = &themeCurrent.layoutObjects[ThemeLayoutId_Status];

    u32 tmpX = GetTextXCoordinate(layoutobj->font, layoutobj->posStart[0], tmpstr, 'r');

    if (layoutobj->visible) DrawText(layoutobj->font, tmpX, layoutobj->posStart[1], themeCurrent.textColor, tmpstr);

    drawCharge();

    if (statusGet(&netstatusFlag, &id, &temperatureFlag, &temperature)) {
        if (netstatusFlag) drawNetwork(tmpX, id);
        if (temperatureFlag) {
            snprintf(tmpstr, sizeof(tmpstr)-1, "%d°C", temperature);
            DrawTextFromLayout(ThemeLayoutId_Temperature, themeCurrent.textColor, tmpstr);
        }
    }

    return tmpX;
}

void drawButtons(menu_s* menu, bool emptyDir, int *out_basePos) {
    ThemeLayoutObject *layoutobj = &themeCurrent.layoutObjects[ThemeLayoutId_ButtonA];
    int basePos[2]={0};

    basePos[0] = layoutobj->posStart[0];
    basePos[1] = layoutobj->posStart[1];

    #ifdef __SWITCH__
    if (strcmp( menu->dirname, "sdmc:/") != 0)
    #else
    if (strcmp( menu->dirname, "/") != 0)
    #endif
    {
        layoutobj = &themeCurrent.layoutObjects[ThemeLayoutId_ButtonBText];
        DrawTextFromLayoutRelative(ThemeLayoutId_ButtonBText, basePos[0], basePos[1], !emptyDir ? layoutobj->posStart : layoutobj->posEnd, basePos, themeCurrent.textColor, textGetString(StrId_Actions_Back), 'l');
        layoutobj = &themeCurrent.layoutObjects[ThemeLayoutId_ButtonB];
        DrawTextFromLayoutRelative(ThemeLayoutId_ButtonB, basePos[0], basePos[1], layoutobj->posStart, basePos, themeCurrent.textColor, themeCurrent.buttonBText, 'l');
    }

    if(hbmenu_state == HBMENU_DEFAULT)
    {
        layoutobj = &themeCurrent.layoutObjects[ThemeLayoutId_ButtonYText];
        DrawTextFromLayoutRelative(ThemeLayoutId_ButtonYText, basePos[0], basePos[1], layoutobj->posStart, basePos, themeCurrent.textColor, textGetString(StrId_NetLoader), 'r');
        layoutobj = &themeCurrent.layoutObjects[ThemeLayoutId_ButtonY];
        DrawTextFromLayoutRelative(ThemeLayoutId_ButtonY, basePos[0], basePos[1], layoutobj->posStart, basePos, themeCurrent.textColor, themeCurrent.buttonYText, 'l');
        layoutobj = &themeCurrent.layoutObjects[ThemeLayoutId_ButtonMText];
        DrawTextFromLayoutRelative(ThemeLayoutId_ButtonMText, basePos[0], basePos[1], layoutobj->posStart, basePos, themeCurrent.textColor, textGetString(StrId_ThemeMenu), 'r');
        layoutobj = &themeCurrent.layoutObjects[ThemeLayoutId_ButtonM];
        DrawTextFromLayoutRelative(ThemeLayoutId_ButtonM, basePos[0], basePos[1], layoutobj->posStart, basePos, themeCurrent.textColor, themeCurrent.buttonMText, 'l');
    }

    out_basePos[0] = basePos[0];
    out_basePos[1] = basePos[1];
}

void menuUpdateNetloader(netloaderState *netloader_state) {
    bool enable_progress = 0;
    float progress = 0;
    char netloader_displaytext[260];
    char textbody[256];

    memset(netloader_displaytext, 0, sizeof(netloader_displaytext));
    memset(textbody, 0, sizeof(textbody));

    u32 ip = gethostid();

    if (ip == INADDR_LOOPBACK)
        snprintf(textbody, sizeof(textbody)-1, "%s", textGetString(StrId_NetLoaderOffline));
    else {
        if (!netloader_state->sock_connected)
            snprintf(textbody, sizeof(textbody)-1, textGetString(StrId_NetLoaderActive), ip&0xFF, (ip>>8)&0xFF, (ip>>16)&0xFF, (ip>>24)&0xFF, NXLINK_SERVER_PORT);
        else {
            enable_progress = 1;
            progress = (float)netloader_state->filetotal / netloader_state->filelen;
            snprintf(textbody, sizeof(textbody)-1, textGetString(StrId_NetLoaderTransferring), netloader_state->filetotal/1024, netloader_state->filelen/1024);
        }
    }

    snprintf(netloader_displaytext, sizeof(netloader_displaytext)-1, "%s\n\n\n%s", textGetString(StrId_NetLoader), textbody);

    menuMsgBoxSetNetloaderState(1, netloader_displaytext, enable_progress, progress);
}

#ifdef __SWITCH2__
/* PlazaNX2 layout on top of the original menu, launch, asset and GPU code. */
static bool plazaSettingsOpen,plazaSaved=true;
static unsigned plazaSettingRow;
static PlazaThemeImage plazaWallpaper, plazaThemeImages[PLAZA_THEME_SLOTS];
static unsigned plazaThemeGen=~0u;
static color_t plazaText,plazaCard,plazaAccent,plazaBg;
static void plazaColors(void){
    const color_t accents[]={MakeColor(47,165,204,255),MakeColor(111,107,223,255),MakeColor(38,171,126,255),MakeColor(220,99,137,255),themeCurrent.highlightColor};
    const color_t backgrounds[]={MakeColor(222,239,244,255),MakeColor(235,235,235,255),MakeColor(247,248,249,255),MakeColor(217,222,228,255),MakeColor(228,236,241,255),MakeColor(191,205,185,255)};
    unsigned style=plazaPrefs.style;
    plazaAccent=accents[plazaPrefs.palette];plazaBg=backgrounds[style];plazaText=MakeColor(39,51,59,255);plazaCard=MakeColor(253,254,255,255);
    if(style==PLAZA_SWITCH&&plazaPrefs.palette==0)plazaAccent=MakeColor(0,164,154,255);
    if(style==PLAZA_SWITCH2&&plazaPrefs.palette==0)plazaAccent=MakeColor(0,151,192,255);
    if(style==PLAZA_3DS&&plazaPrefs.palette==0)plazaAccent=MakeColor(79,187,190,255);
    if(style==PLAZA_DS&&plazaPrefs.palette==0)plazaAccent=MakeColor(56,112,89,255);
    if(plazaPrefs.palette==4){plazaBg=themeCurrent.backgroundColor;plazaText=themeCurrent.textColor;plazaCard=themeCurrent.borderColor;}
    if(plazaPrefs.dark){plazaBg=MakeColor(27,32,39,255);plazaCard=MakeColor(49,56,66,255);plazaText=MakeColor(242,246,250,255);}
}
static void plazaRect(int x,int y,int w,int h,color_t c){if(w>0&&h>0)renderRect(x,y,x+w,y+h,c.abgr);}
static void plazaRound(int x,int y,int w,int h,int radius,color_t c){
    renderRoundedRect(x,y,w,h,radius,c.abgr);
}
static color_t plazaBlend(color_t a,color_t b,int t){return MakeColor((a.r*(255-t)+b.r*t)/255,(a.g*(255-t)+b.g*t)/255,(a.b*(255-t)+b.b*t)/255,255);}
static void plazaGradient(int x,int y,int w,int h,color_t top,color_t bottom){
    if(w<=0||h<=0)return;
    renderSmoothGradient(x,y,w,h,top.abgr,bottom.abgr);
}
static int plazaRadius(void){
    switch(plazaPrefs.style){case PLAZA_SWITCH:return 3;case PLAZA_SWITCH2:return 16;case PLAZA_3DS:return 13;case PLAZA_WII:return 18;case PLAZA_DS:return 0;default:return 20;}
}
static void plazaGlossTile(PlazaRect r,bool active,bool empty){
    int radius=plazaRadius();unsigned style=plazaPrefs.style;
    color_t rim=active?plazaAccent:plazaBlend(plazaCard,plazaText,style==PLAZA_SWITCH?35:55);
    int border=active?4:2;
    if(style==PLAZA_DS){
        plazaRect(r.x,r.y,r.w,r.h,active?plazaAccent:rim);
        plazaRect(r.x+border,r.y+border,r.w-2*border,r.h-2*border,empty?plazaBlend(plazaCard,plazaBg,150):plazaCard);
        if(active){plazaRect(r.x,r.y,10,3,plazaText);plazaRect(r.x+r.w-10,r.y+r.h-3,10,3,plazaText);}
        return;
    }
    if(style==PLAZA_WIIU){border=active?5:3;plazaRound(r.x-1,r.y+5,r.w+2,r.h+1,radius+1,MakeColor(45,76,100,35));}
    else if(style==PLAZA_WII||style==PLAZA_3DS)plazaRound(r.x,r.y+4,r.w,r.h,radius,MakeColor(32,44,55,43));
    plazaRound(r.x,r.y,r.w,r.h,radius,rim);
    color_t base=empty?plazaBlend(plazaCard,plazaBg,150):plazaCard;
    plazaRound(r.x+border,r.y+border,r.w-2*border,r.h-2*border,radius-border>0?radius-border:1,base);
    if(plazaPrefs.gloss && (style==PLAZA_WIIU||style==PLAZA_WII||style==PLAZA_3DS)){
        color_t shine=plazaPrefs.dark?plazaBlend(base,MakeColor(255,255,255,255),55):MakeColor(255,255,255,255);
        color_t shade=plazaBlend(base,plazaAccent,plazaPrefs.gloss==2?44:22);
        int inset=radius+2;
        if(style==PLAZA_WIIU){plazaRound(r.x+border+1,r.y+border+1,r.w-2*border-2,r.h-2*border-2,radius-border,plazaBlend(base,plazaAccent,15));}
        plazaGradient(r.x+inset,r.y+border+1,r.w-inset*2,r.h/3,shine,base);
        plazaGradient(r.x+inset,r.y+r.h-r.h/4-border,r.w-inset*2,r.h/4,base,shade);
        if(plazaPrefs.gloss==2)plazaRect(r.x+inset,r.y+border+2,r.w-inset*2,2,shine);
    }
}
static void plazaCenter(u32 font,int x,int y,color_t col,const char *s){DrawText(font,GetTextXCoordinate(font,x,s,'c'),y,col,s);}
static void plazaSavePrefs(void){mkdir("sdmc:/config",0777);mkdir("sdmc:/config/plazanx2",0777);plazaSaved=plazaSave(PLAZA_PREFS_PATH,&plazaPrefs);}
static bool plazaOrgPage,plazaChoosing,plazaNupPage;
enum {PLAZA_NUP_DISPLAY_LIMIT=128,PLAZA_ORG_ROWS=7};
typedef struct {char path[PLAZA_NUP_PATH_MAX];uint64_t size;PlazaNupKind kind;} PlazaNupEntry;
static PlazaNupEntry plazaNupEntries[PLAZA_NUP_DISPLAY_LIMIT];
static PlazaNupScan *plazaNupScanner;
static PlazaNupProgress plazaNupProgress=PLAZA_NUP_CANCELLED;
static PlazaNupStats plazaNupLast;
static unsigned plazaNupCount,plazaNupSelected;
static bool plazaNupFailed;
static void plazaRecordNup(const PlazaNupCandidate *c,void *arg){
    (void)arg;
    if(plazaNupCount>=PLAZA_NUP_DISPLAY_LIMIT)return;
    PlazaNupEntry *e=&plazaNupEntries[plazaNupCount++];
    snprintf(e->path,sizeof e->path,"%s",c->path);e->size=c->size_bytes;e->kind=c->kind;
}
static void plazaStopNup(void){
    if(plazaNupScanner){plazaNupCancel(plazaNupScanner);plazaNupDestroy(plazaNupScanner);plazaNupScanner=NULL;}
}
static void plazaStartNup(void){
    plazaStopNup();plazaNupCount=plazaNupSelected=0;plazaNupLast=(PlazaNupStats){0};
    PlazaNupOptions opt={.exclude=plazaNupExcludeBackendData,.candidate=plazaRecordNup};
    plazaNupScanner=plazaNupBegin("sdmc:/",&opt);plazaNupFailed=!plazaNupScanner;
    plazaNupProgress=plazaNupScanner?PLAZA_NUP_RUNNING:PLAZA_NUP_PARTIAL;
}
static void plazaTickNup(void){
    if(!plazaNupScanner)return;
    plazaNupProgress=plazaNupStep(plazaNupScanner,8);
    plazaNupLast=plazaNupStats(plazaNupScanner);
    if(plazaNupProgress!=PLAZA_NUP_RUNNING){plazaNupDestroy(plazaNupScanner);plazaNupScanner=NULL;}
}
static const char *plazaNupStatusText(PlazaNupKind k){
    switch(k){case PLAZA_NUP_HEADER_V1:return "v1 header only";case PLAZA_NUP_MALFORMED:return "Malformed";case PLAZA_NUP_UNSUPPORTED:return "Unsupported";case PLAZA_NUP_READ_ERROR:return "Read error";case PLAZA_NUP_SPLIT_UNVERIFIED:return "Split / unverified";default:return "Unverified";}
}
static unsigned plazaWallpaperGen=~0u;
static bool plazaThemeHadBackground;
static char plazaMoveFrom[PLAZA_ORG_PATH_MAX],plazaMovePath[PLAZA_ORG_PATH_MAX];
static char plazaDest[64][PLAZA_ORG_PATH_MAX];static unsigned plazaDestCount,plazaDestIndex;
static void plazaReleaseImage(PlazaThemeImage *img){if(img->pixels)FreeImageBuffer(img->pixels);*img=(PlazaThemeImage){0};}
static void plazaReloadWallpaper(void){
    unsigned gen=plazaMediaGeneration(PLAZA_MEDIA_WALLPAPER);bool themed=plazaThemeImages[PLAZA_THEME_BG].pixels!=NULL;
    if(gen==plazaWallpaperGen&&themed==plazaThemeHadBackground)return;
    plazaWallpaperGen=gen;plazaThemeHadBackground=themed;
    plazaReleaseImage(&plazaWallpaper);if(themed)return;
    char path[PLAZA_MEDIA_PATH_MAX];if(plazaMediaPath(PLAZA_MEDIA_WALLPAPER,path,sizeof path))plazaThemeImageLoad(path,&plazaWallpaper,4096,3840u*2160u);
}
static void plazaReloadTheme(void){
    unsigned gen=plazaThemeGeneration();if(gen==plazaThemeGen)return;plazaThemeGen=gen;
    for(unsigned i=0;i<PLAZA_THEME_SLOTS;i++)plazaReleaseImage(&plazaThemeImages[i]);
    char path[PLAZA_THEME_PATH_MAX];
    for(unsigned i=0;i<PLAZA_THEME_SLOTS;i++)if(plazaThemePath(i,path,sizeof path)){
        unsigned max=i==PLAZA_THEME_BG?4096:i>=PLAZA_THEME_SETTINGS?512:1024;
        plazaThemeImageLoad(path,&plazaThemeImages[i],max,i==PLAZA_THEME_BG?3840u*2160u:max*max);
    }
    plazaReloadWallpaper();
}
static bool plazaDrawThemeImage(unsigned slot,int x,int y,int w,int h,bool cover){
    PlazaThemeImage *img=&plazaThemeImages[slot];if(!img->pixels||w<=0||h<=0)return false;
    /* Preserve source aspect ratio: contain icons, cover wallpaper/tile art. */
    if(cover){renderImageCover(img->pixels,img->w,img->h,x,y,w,h,RenderImageFormat_Rgba32,0xffffffffu);}
    else {int dw=w,dh=h;if((int64_t)w*img->h>(int64_t)h*img->w)dw=(int)((int64_t)h*img->w/img->h);else dh=(int)((int64_t)w*img->h/img->w);
        drawImageScaled(x+(w-dw)/2,y+(h-dh)/2,dw,dh,img->pixels,img->w,img->h,IMAGE_MODE_RGBA32);}
    return true;
}
void menuPlazaStartup(void){
    mkdir("sdmc:/config",0777);mkdir("sdmc:/config/plazanx2",0777);
    plazaLoad(PLAZA_PREFS_PATH,&plazaPrefs);plazaOrgLoad(PLAZA_ORG_CONFIG);plazaMediaInit("sdmc:/config/plazanx2");
    plazaThemeInit("sdmc:/config/plazanx2");plazaReloadTheme();plazaStartNup();
}
void menuPlazaExit(void){plazaStopNup();plazaReleaseImage(&plazaWallpaper);for(unsigned i=0;i<PLAZA_THEME_SLOTS;i++)plazaReleaseImage(&plazaThemeImages[i]);}
bool menuPlazaGrid(void){return hbmenu_state==HBMENU_DEFAULT&&plazaPrefs.layout==0;}
bool menuPlazaSettings(void){return hbmenu_state==HBMENU_DEFAULT&&plazaSettingsOpen;}
void menuPlazaToggle(void){if(hbmenu_state!=HBMENU_DEFAULT||menuIsMsgBoxOpen())return;plazaSettingsOpen=!plazaSettingsOpen;plazaChoosing=plazaNupPage=false;plazaOrgPage=false;plazaSettingRow=0;if(!plazaSettingsOpen)plazaSavePrefs();}
void menuPlazaTab(bool org){if(hbmenu_state!=HBMENU_DEFAULT||menuIsMsgBoxOpen())return;plazaSettingsOpen=true;plazaOrgPage=org;plazaChoosing=plazaNupPage=false;plazaSettingRow=0;}
void menuPlazaCancel(void){if(plazaNupPage){plazaNupPage=false;return;}if(plazaChoosing){plazaChoosing=false;return;}menuPlazaToggle();}
static menuEntry_s *plazaSelected(menu_s *m){menuEntry_s *e=m->firstEntry;for(int i=0;e&&i<m->curEntry;i++)e=e->next;return e;}
static void plazaRescan(void){
    menu_s *m=menuGetCurrent();int oldIndex=m->curEntry;
    menuEntry_s *selected=plazaSelected(m);
    char dir[PATH_MAX+1],selectedPath[PATH_MAX+8]={0};
    snprintf(dir,sizeof dir,"%s",m->dirname);
    if(selected)snprintf(selectedPath,sizeof selectedPath,"%s",selected->path);
    if(menuScan(dir))return;
    m=menuGetCurrent();
    int index=0;
    for(menuEntry_s *e=m->firstEntry;e;e=e->next,index++){
        if(selectedPath[0]&&!strcmp(e->path,selectedPath)){m->curEntry=index;return;}
    }
    m->curEntry=m->nEntries? (oldIndex<m->nEntries?oldIndex:m->nEntries-1):0;
}
static void plazaNotice(const char *msg){plazaSettingsOpen=plazaChoosing=false;menuCreateMsgBox(760,230,msg);}
static bool plazaVisitDest(const char *p,void *arg){(void)arg;if(plazaDestCount>=64)return false;if(strcmp(p,plazaMoveFrom)!=0&&strcmp(p,plazaMovePath)!=0){snprintf(plazaDest[plazaDestCount++],sizeof plazaDest[0],"%s",p);}return plazaDestCount<64;}
static void plazaCommitMove(void *ignored){(void)ignored;PlazaOrgResult result=plazaOrgMove(plazaMoveFrom,plazaMovePath,plazaDest[plazaDestIndex]);plazaRescan();menuCreateMsgBox(760,230,plazaOrgResultText(result));}
static void plazaChooseMove(void){
    if(plazaDestCount==0||plazaDestIndex>=plazaDestCount)return;
    char msg[512];snprintf(msg,sizeof msg,"Move selected homebrew to\n%.310s ?\nExisting files will not be overwritten.",plazaDest[plazaDestIndex]);plazaSettingsOpen=plazaChoosing=false;menuCreateConfirmMsgBox(900,310,msg,plazaCommitMove,NULL);
}
static void plazaFolderAction(int row){
    menu_s *m=menuGetCurrent();menuEntry_s *entry=plazaSelected(m);
    if(row==1){plazaNotice("Physical app moves are disabled. Virtual folders are being developed; backend saves remain untouched.");return;}
    if((row==0||row==2)&&!plazaOrgCanOrganize(m->dirname)){plazaNotice("Open a directory under sdmc:/switch first.");return;}
    if(row==0){
        SwkbdConfig k;char name[256]={0};if(R_FAILED(swkbdCreate(&k,0))){plazaNotice("Keyboard not available.");return;}
        swkbdConfigMakePresetDefault(&k);swkbdConfigSetHeaderText(&k,"New homebrew folder");swkbdConfigSetGuideText(&k,"Enter a folder name");swkbdConfigSetStringLenMax(&k,64);swkbdConfigSetStringLenMin(&k,1);Result rc=swkbdShow(&k,name,sizeof name);swkbdClose(&k);
        if(R_SUCCEEDED(rc)&&name[0]){PlazaOrgResult r=plazaOrgCreateFolder(m->dirname,name);plazaRescan();plazaNotice(plazaOrgResultText(r));}
    }else if(row==1){
        if(!entry||!plazaOrgSelectedObject(m->dirname,entry->path,plazaMovePath,sizeof plazaMovePath)){plazaNotice("Select an NRO or its package folder first.");return;}
        if(strlen(m->dirname)>=sizeof plazaMoveFrom||strlen(entry->path)>=sizeof plazaMovePath){plazaNotice("Path is too long.");return;}
        strcpy(plazaMoveFrom,m->dirname);strcpy(plazaMovePath,entry->path);plazaDestCount=plazaDestIndex=0;plazaOrgWalkFolders(plazaVisitDest,NULL,64);if(!plazaDestCount){plazaNotice("Create a destination folder first.");return;}plazaChoosing=true;
    }else if(row==2){
        if(!entry||entry->type!=ENTRY_TYPE_FOLDER){plazaNotice("Select a folder first. Reveal hidden folders to unhide them.");return;}
        PlazaOrgResult r=plazaOrgSetHidden(entry->path,!plazaOrgIsHidden(entry->path));plazaRescan();plazaNotice(plazaOrgResultText(r));
    }else if(row==3){plazaOrgSetSort((plazaOrgGetSort()+1)%PLAZA_SORT_COUNT);plazaSaved=plazaOrgSave(PLAZA_ORG_CONFIG);plazaRescan();}
    else if(row==4){plazaOrgSetReveal(!plazaOrgGetReveal());plazaSaved=plazaOrgSave(PLAZA_ORG_CONFIG);plazaRescan();}
    else if(row==5)plazaRescan();
    else if(row==6)plazaNupPage=true;
}
bool menuPlazaQuickFolder(PlazaFolderShortcut action){
    if(hbmenu_state!=HBMENU_DEFAULT||menuIsMsgBoxOpen()||menuPlazaSettings())return false;
    switch(action){
    case PLAZA_SHORTCUT_CREATE:plazaFolderAction(0);return true;
    case PLAZA_SHORTCUT_REVEAL:plazaFolderAction(4);return true;
    case PLAZA_SHORTCUT_HIDE:plazaFolderAction(2);return true;
    default:return false;
    }
}
void menuPlazaSettingMove(int direction){if(!menuPlazaSettings())return;if(plazaNupPage){if(direction<0&&plazaNupSelected)plazaNupSelected--;else if(direction>0&&plazaNupSelected+1<plazaNupCount)plazaNupSelected++;return;}if(plazaChoosing){if(direction<0&&plazaDestIndex)plazaDestIndex--;else if(direction>0&&plazaDestIndex+1<plazaDestCount)plazaDestIndex++;return;}unsigned rows=plazaOrgPage?PLAZA_ORG_ROWS:PLAZA_APPEARANCE_ROWS;plazaSettingRow=(plazaSettingRow+rows+(direction<0?-1:1))%rows;}
void menuPlazaSettingChange(int direction){
    if(!menuPlazaSettings())return;
    if(plazaNupPage){plazaStartNup();return;}
    if(plazaChoosing){plazaChooseMove();return;}
    if(plazaOrgPage){plazaFolderAction(plazaSettingRow);return;}
    if(plazaSettingRow<=9){plazaChange(&plazaPrefs,plazaSettingRow,direction);plazaSavePrefs();}
    else if(plazaSettingRow<=12){PlazaMediaKind kind=plazaSettingRow==10?PLAZA_MEDIA_WALLPAPER:plazaSettingRow==11?PLAZA_MEDIA_MUSIC:PLAZA_MEDIA_SFX;plazaSaved=plazaMediaCycle(kind,direction);if(kind==PLAZA_MEDIA_WALLPAPER&&!plazaPrefs.wallpaper){plazaPrefs.wallpaper=1;plazaSavePrefs();}plazaReloadWallpaper();}
    else if(plazaSettingRow==13){plazaSaved=plazaMediaRefresh();plazaReloadWallpaper();}
    else if(plazaSettingRow==14){plazaSaved=plazaThemeCycle(direction);plazaReloadTheme();}
    else if(plazaSettingRow==15){
        SwkbdConfig k;char name[96]={0};if(R_FAILED(swkbdCreate(&k,0))){plazaNotice("Keyboard not available.");return;}
        swkbdConfigMakePresetDefault(&k);swkbdConfigSetHeaderText(&k,"New custom theme");swkbdConfigSetStringLenMax(&k,64);swkbdConfigSetStringLenMin(&k,1);
        Result rc=swkbdShow(&k,name,sizeof name);swkbdClose(&k);
        if(R_SUCCEEDED(rc)&&name[0]){plazaSaved=plazaThemeCreate(name);plazaReloadTheme();if(!plazaSaved)plazaNotice("Could not create theme. Use a unique name.");}
    }else if(plazaSettingRow<16+PLAZA_THEME_SLOTS){
        if(!strcmp(plazaThemeName(),"Built-in")){plazaNotice("Create or select a custom theme first.");return;}
        plazaSaved=plazaThemeSlotCycle(plazaSettingRow-16,direction);plazaReloadTheme();
    }else{plazaSaved=plazaThemeRefresh();plazaReloadTheme();}
}
void menuPlazaTouch(int x,int y,bool swipe,int direction){
    if(menuIsMsgBoxOpen()||hbmenu_state!=HBMENU_DEFAULT)return;
    menu_s *m=menuGetCurrent();
    if(menuPlazaSettings()){
        if(swipe)return;
        if(x>995&&x<1180&&y<120){menuPlazaCancel();return;}
        if(y>=112&&y<163){if(x>=235&&x<625)menuPlazaTab(false);else if(x>=650&&x<1045)menuPlazaTab(true);return;}
        if(plazaNupPage){
            if(x>=260&&x<1020&&y>=575&&y<610){plazaStartNup();return;}
            if(x>=260&&x<1020&&y>=216&&y<216+8*43){unsigned i=plazaNupSelected/8*8+(unsigned)(y-216)/43;if(i<plazaNupCount)plazaNupSelected=i;}
            return;
        }
        if(plazaChoosing){unsigned first=plazaDestIndex/8*8;if(x>=260&&x<1020&&y>=194&&y<194+8*48){unsigned i=first+(y-194)/48;if(i<plazaDestCount){if(i==plazaDestIndex)plazaChooseMove();else plazaDestIndex=i;}}return;}
        if(!plazaOrgPage&&y>=165&&y<190){menuPlazaSettingMove(-1);return;}
        if(!plazaOrgPage&&y>=577&&y<606){menuPlazaSettingMove(1);return;}
        if(x>=260&&x<1020&&y>=194&&y<194+(plazaOrgPage?PLAZA_ORG_ROWS*54:PLAZA_APPEARANCE_VISIBLE*47)){
            unsigned first=plazaOrgPage?0:plazaSettingsFirst(plazaSettingRow);
            plazaSettingRow=first+(unsigned)(y-194)/(plazaOrgPage?54:47);menuPlazaSettingChange(x<640?-1:1);}return;
    }
    if(!menuPlazaGrid())return;
    if(swipe){m->curEntry=plazaMove(&plazaPrefs,m->curEntry,m->nEntries,0,0,direction);return;}
    int action=plazaActionHit(&plazaPrefs,x,y);
    switch(action){
    case PLAZA_ACTION_SETTINGS:menuPlazaTab(false);return;
    case PLAZA_ACTION_LIBRARY:menuPlazaTab(true);return;
    case PLAZA_ACTION_CREATE:menuPlazaQuickFolder(PLAZA_SHORTCUT_CREATE);return;
    case PLAZA_ACTION_REVEAL:menuPlazaQuickFolder(PLAZA_SHORTCUT_REVEAL);return;
    case PLAZA_ACTION_HIDE:menuPlazaQuickFolder(PLAZA_SHORTCUT_HIDE);return;
    case PLAZA_ACTION_BACK:launchMenuBackTask();return;
    case PLAZA_ACTION_OPEN:if(m->nEntries)menuHandleAButton();return;
    default:break;
    }
    int i=plazaHit(&plazaPrefs,m->curEntry,m->nEntries,x,y);
    if(i>=0){if(i==m->curEntry)menuHandleAButton();else m->curEntry=i;}
}
static void plazaDrawSettings(void){
    plazaRect(0,0,1280,720,MakeColor(10,30,40,120));plazaRound(228,92,824,565,22,plazaCard);
    plazaRound(250,110,370,50,12,!plazaOrgPage?plazaAccent:plazaBg);plazaRound(646,110,370,50,12,plazaOrgPage?plazaAccent:plazaBg);
    plazaCenter(interuiregular18,435,142,!plazaOrgPage?MakeColor(255,255,255,255):plazaText,"L   Appearance");plazaCenter(interuiregular18,831,142,plazaOrgPage?MakeColor(255,255,255,255):plazaText,"R   Library");
    if(plazaNupPage){
        const char *state=plazaNupFailed?"Cannot open SD":plazaNupProgress==PLAZA_NUP_RUNNING?"Scanning":plazaNupProgress==PLAZA_NUP_COMPLETE?"Complete":plazaNupProgress==PLAZA_NUP_LIMIT?"Limit reached":"Partial / stopped";
        char stats[160];snprintf(stats,sizeof stats,"%s  |  %llu NUP candidates / %llu entries  |  %llu errors",state,(unsigned long long)plazaNupLast.candidates,(unsigned long long)plazaNupLast.entries_seen,(unsigned long long)plazaNupLast.io_errors);
        DrawTextTruncate(interuiregular14,260,184,plazaText,stats,760,"...");
        DrawText(interuiregular14,260,204,plazaText,"Read-only inventory; no claim of game compatibility");
        unsigned first=plazaNupSelected/8*8;
        for(unsigned j=0;j<8&&first+j<plazaNupCount;j++){
            unsigned i=first+j;int y=216+43*j;PlazaNupEntry *e=&plazaNupEntries[i];color_t tc=i==plazaNupSelected?MakeColor(255,255,255,255):plazaText;
            plazaRound(260,y,760,40,4,i==plazaNupSelected?plazaAccent:plazaBg);
            DrawTextTruncate(interuiregular14,270,y+24,tc,e->path,535,"...");
            DrawTextTruncate(interuiregular14,815,y+24,tc,plazaNupStatusText(e->kind),195,"...");
        }
        plazaRound(260,575,760,35,6,plazaAccent);plazaCenter(interuiregular14,640,598,MakeColor(255,255,255,255),"A / tap: rescan SD");
        DrawText(interuiregular14,260,625,plazaText,"Open compatible backend-generated NRO shortcuts in normal library.");
        if(plazaNupLast.candidates>PLAZA_NUP_DISPLAY_LIMIT)DrawText(interuiregular14,260,645,plazaText,"First 128 entries displayed; scan totals above.");
    }else if(plazaChoosing){
        DrawText(interuiregular18,260,184,plazaText,"Choose destination (A confirms in next step)");unsigned first=plazaDestIndex/8*8;
        for(unsigned j=0;j<8&&first+j<plazaDestCount;j++){unsigned i=first+j;int y=194+48*j;plazaRound(260,y,760,42,10,i==plazaDestIndex?plazaAccent:plazaBg);DrawTextTruncate(interuiregular14,276,y+27,i==plazaDestIndex?MakeColor(255,255,255,255):plazaText,plazaDest[i],714,"...");}
        char info[64];snprintf(info,sizeof info,"%u/%u  |  Up/Down: select   A: move   B: cancel",plazaDestIndex+1,plazaDestCount);DrawText(interuiregular14,260,621,plazaText,info);
    }else{
        const char *names[]={"Menu style","Layout","Icon size / columns","Rows","Grid spacing","Accent","Colour mode","Gloss / shine","App labels","Music volume","Wallpaper","Music track","Click SFX","Refresh media","Custom theme","New custom theme","Theme background","Folder artwork","Empty slot artwork","Tile artwork","Selected tile artwork","Settings icon","Library icon","New folder icon","Reveal icon","Hide icon","Refresh themes"};
        const char *colors[]={"Sky blue","Indigo","Mint","Rose","Theme colours"};
        const char *sizes[]={"XL (4 columns)","Large (5 columns)","Medium (6 columns)","Small (7 columns)","XS (8 columns)"};
        const char *rowsText[]={"Automatic","1 row","2 rows","3 rows"},*spacing[]={"Compact","Normal","Wide"},*gloss[]={"Matte","Soft","Glossy"};
        char vol[16];snprintf(vol,sizeof vol,"%u%%",plazaPrefs.volume);
        const char *values[]={plazaStyleName(plazaPrefs.style),plazaPrefs.layout?"Original classic":"Styled grid",sizes[plazaPrefs.columns-4],rowsText[plazaPrefs.rows],spacing[plazaPrefs.spacing],colors[plazaPrefs.palette],plazaPrefs.dark?"Dark":"Light",gloss[plazaPrefs.gloss],plazaPrefs.names?"Show":"Hide",vol,plazaMediaName(PLAZA_MEDIA_WALLPAPER),plazaMediaName(PLAZA_MEDIA_MUSIC),plazaMediaName(PLAZA_MEDIA_SFX),"Rescan",plazaThemeName(),"Create",plazaThemeSlotName(0),plazaThemeSlotName(1),plazaThemeSlotName(2),plazaThemeSlotName(3),plazaThemeSlotName(4),plazaThemeSlotName(5),plazaThemeSlotName(6),plazaThemeSlotName(7),plazaThemeSlotName(8),plazaThemeSlotName(9),"Rescan"};
        const char *orgNames[]={"New folder","Physical move (disabled)","Hide / unhide selected folder","Sort homebrew","Show hidden folders","Refresh apps","NUP discovery (read-only)"};const char *sorts[]={"A to Z","Z to A","Author"};const char *orgValues[]={"Create","Disabled","Toggle","",plazaOrgGetReveal()?"Yes":"No","Rescan","View scan"};orgValues[3]=sorts[plazaOrgGetSort()];
        unsigned rows=plazaOrgPage?PLAZA_ORG_ROWS:PLAZA_APPEARANCE_VISIBLE,first=plazaOrgPage?0:plazaSettingsFirst(plazaSettingRow);
        int stride=plazaOrgPage?54:47;
        for(unsigned j=0;j<rows;j++){unsigned i=first+j;int y=194+stride*j;plazaRound(260,y,760,stride-5,10,i==plazaSettingRow?plazaAccent:plazaBg);color_t tc=i==plazaSettingRow?MakeColor(255,255,255,255):plazaText;
            DrawTextTruncate(interuiregular18,278,y+30,tc,plazaOrgPage?orgNames[i]:names[i],380,"...");DrawTextTruncate(interuiregular14,700,y+30,tc,plazaOrgPage?orgValues[i]:values[i],290,"...");}
        if(!plazaOrgPage){char page[40];snprintf(page,sizeof page,"%u / %u",plazaSettingRow+1,PLAZA_APPEARANCE_ROWS);plazaCenter(interuiregular14,640,184,plazaText,first?"^  More settings  ^":"Appearance");plazaCenter(interuiregular14,640,598,plazaText,page);}
        DrawText(interuiregular14,260,615,plazaText,plazaSaved?"A / Left / Right: change   B: close":"Could not save preferences. Current session still works.");
        DrawText(interuiregular14,260,640,plazaText,plazaOrgPage?"Folders are limited to /switch. No file overwrite.":"Theme art: /config/plazanx2/themes/images/ (.png/.jpg).");
    }
    plazaRound(995,38,172,46,16,plazaAccent);plazaCenter(interuiregular18,1081,67,MakeColor(255,255,255,255),"Close (B)");
}
/* Original code-drawn styles; no Nintendo system assets embedded. */
static void plazaLabel(int x,int y,int width,u32 font,color_t color,const char *label){
    uint32_t w=0,h=0;GetTextDimensions(font,label,&w,&h);
    if(w<=(unsigned)width)DrawText(font,x+(width-(int)w)/2,y,color,label);
    else DrawTextTruncate(font,x,y,color,label,(uint32_t)width,"...");
}
static void plazaDrawAction(PlazaAction action){
    static const char *names[]={"Settings","Library","New folder","Hidden","Hide / show","B  Back","A  Open"};
    static const char *glyphs[]={"L","R","+","R3","-","B","A"};
    PlazaRect r=plazaActionRect(&plazaPrefs,action);
    unsigned style=plazaPrefs.style;
    bool enabled=action==PLAZA_ACTION_REVEAL&&plazaOrgGetReveal();
    color_t white=MakeColor(255,255,255,255);
    if(style==PLAZA_DS){
        color_t face=action==PLAZA_ACTION_OPEN||enabled?plazaAccent:plazaCard;
        plazaRect(r.x,r.y,r.w,r.h,plazaBlend(plazaText,plazaBg,70));
        plazaRect(r.x+2,r.y+2,r.w-4,r.h-4,face);
        plazaCenter(interuiregular18,r.x+r.w/2,r.y+r.h/2+6,action==PLAZA_ACTION_OPEN||enabled?white:plazaText,names[action]);
        return;
    }
    if(action==PLAZA_ACTION_BACK||action==PLAZA_ACTION_OPEN){
        int radius=style==PLAZA_SWITCH?23:style==PLAZA_SWITCH2?22:14;
        color_t c=action==PLAZA_ACTION_OPEN?plazaAccent:plazaCard;
        plazaRound(r.x,r.y,r.w,r.h,radius,c);
        plazaCenter(interuiregular18,r.x+r.w/2,r.y+29,action==PLAZA_ACTION_OPEN?white:plazaText,names[action]);return;
    }
    int size=style==PLAZA_3DS?42:style==PLAZA_WIIU?66:style==PLAZA_WII?59:70;
    int x=r.x+(r.w-size)/2,y=r.y+3;
    int radius=style==PLAZA_WIIU?16:style==PLAZA_3DS?9:size/2;
    color_t face=enabled?plazaAccent:plazaCard,ink=enabled?white:plazaAccent;
    if(style==PLAZA_WIIU||style==PLAZA_WII||style==PLAZA_3DS){
        plazaRound(x,y+3,size,size,radius,plazaBlend(plazaBg,plazaText,55));
        plazaRound(x,y,size,size,radius,plazaBlend(face,plazaAccent,60));
        plazaRound(x+2,y+2,size-4,size-4,radius-2,face);
        if(plazaPrefs.gloss){int inset=style==PLAZA_WII?12:9;plazaGradient(x+inset,y+4,size-inset*2,size/3,plazaBlend(face,white,130),face);}
    }else{
        plazaRound(x,y,size,size,radius,plazaBlend(plazaBg,plazaText,38));
        plazaRound(x+2,y+2,size-4,size-4,radius-2,face);
    }
    /* These icons express Plaza's actions, not the original system service logos. */
    int cx=x+size/2,cy=y+size/2;
    int sz=size*3/5;
    if(plazaDrawThemeImage(PLAZA_THEME_SETTINGS+action,cx-sz/2,cy-sz/2,sz,sz,false)){}
    else if(vectorActionDraw((unsigned)action,cx-sz/2,cy-sz/2,sz,ink.abgr)){}
    else if(action==PLAZA_ACTION_SETTINGS){
        int q=size/4;plazaRound(cx-q,cy-q,q*2,q*2,q,ink);
        for(int i=0;i<8;i++){double a=i*0.78539816339;int sx=cx+(int)(cos(a)*(q+3)),sy=cy+(int)(sin(a)*(q+3));plazaRound(sx-3,sy-3,6,6,2,ink);}
        plazaRound(cx-q/2,cy-q/2,q,q,q/2,face);
    }else if(action==PLAZA_ACTION_LIBRARY){
        for(int i=0;i<3;i++){plazaRound(cx-size/4,cy-11+8*i,size/2,5,2,ink);}
    }else if(action==PLAZA_ACTION_CREATE){
        plazaRound(cx-size/4,cy-size/7,size/2,size/3,4,ink);plazaRound(cx-size/4,cy-size/4,size/5,size/5,3,ink);
        plazaRect(cx-2,cy-3,4,size/5,face);plazaRect(cx-size/10,cy+size/16,size/5,4,face);
    }else if(action==PLAZA_ACTION_REVEAL||action==PLAZA_ACTION_HIDE){
        plazaRound(cx-size/4,cy-size/8,size/2,size/4,size/8,ink);plazaRound(cx-5,cy-5,10,10,5,face);
        if(action==PLAZA_ACTION_HIDE){for(int i=-size/5;i<=size/5;i+=2)plazaRect(cx+i,cy+i,3,3,ink);}
    }else plazaCenter(interuimedium30,cx,cy+10,ink,glyphs[action]);
    plazaLabel(r.x,r.y+size+20,r.w,interuiregular14,plazaText,names[action]);
    if(r.h>=90&&style!=PLAZA_3DS){
        const char *key=action==PLAZA_ACTION_CREATE?"L3":action==PLAZA_ACTION_HIDE?"ZL+R3":glyphs[action];
        plazaLabel(r.x,r.y+size+35,r.w,interuiregular14,plazaBlend(plazaText,plazaBg,72),key);
    }
}
static void plazaDrawGrid(menu_s *m){
    plazaColors();
    unsigned style=plazaPrefs.style;bool modern=style==PLAZA_SWITCH||style==PLAZA_SWITCH2;
    color_t white=MakeColor(255,255,255,255),line=plazaBlend(plazaBg,plazaText,48);
    plazaRect(0,0,1280,720,plazaBg);
    bool wallpaperDrawn=plazaDrawThemeImage(PLAZA_THEME_BG,0,0,1280,720,true);
    if(!wallpaperDrawn && plazaPrefs.wallpaper && strcmp(plazaMediaName(PLAZA_MEDIA_WALLPAPER),"None")){
        if(plazaWallpaper.pixels){renderImageCover(plazaWallpaper.pixels,plazaWallpaper.w,plazaWallpaper.h,0,0,1280,720,RenderImageFormat_Rgba32,0xffffffffu);wallpaperDrawn=true;}
        else{assetsDataEntry *wall=NULL;assetsGetData(AssetId_background_image,&wall);if(wall&&wall->buffer&&wall->imageSize[0]&&wall->imageSize[1]){drawImageScaled(0,0,1280,720,wall->buffer,wall->imageSize[0],wall->imageSize[1],wall->imageMode);wallpaperDrawn=true;}}
    }
    int capacity=plazaCapacity(&plazaPrefs),start=plazaPageStart(&plazaPrefs,m->curEntry,m->nEntries),pages=m->nEntries?(m->nEntries+capacity-1)/capacity:1;
    menuEntry_s *selected=plazaSelected(m);const char* title=selected?selected->name:"No homebrew found";
    char info[64],clock[24]="--:--",date[32]="";snprintf(info,sizeof info,"%d / %d",start/capacity+1,pages);
    time_t now=time(NULL);struct tm t;if(localtime_r(&now,&t)){strftime(clock,sizeof clock,"%H:%M",&t);strftime(date,sizeof date,"%a %d/%m",&t);}
    if(modern){
        if(!wallpaperDrawn)plazaRect(0,0,1280,720,plazaBg);
        /* Switch: sparse status row with rounded profile bubble, large artwork row, circle command strip. */
        int bubble=style==PLAZA_SWITCH2?58:54;
        plazaRound(42,27,bubble,bubble,bubble/2,plazaCard);plazaRound(42+12,27+12,bubble-24,bubble-24,(bubble-24)/2,plazaAccent);
        plazaCenter(interuiregular18,42+bubble/2,27+bubble/2+6,white,"P");
        DrawText(interuiregular18,116,62,plazaText,"PlazaNX2");
        color_t oldText=themeCurrent.textColor;themeCurrent.textColor=plazaText;drawStatus();themeCurrent.textColor=oldText;
        if(plazaPrefs.names)plazaLabel(70,136,1140,interuimedium30,plazaAccent,title);
        plazaRect(48,642,1184,1,line);
        plazaCenter(interuiregular14,640,675,plazaText,info);
        plazaCenter(interuiregular14,640,696,plazaText,"X Favorite   Y Netloader   Minus Themes   + Exit");
    }else if(style==PLAZA_WII){
        /* 4x3 channel banners, scanline-like backdrop, curved dock and real local clock. */
        if(!wallpaperDrawn){plazaGradient(0,0,1280,520,plazaCard,plazaBg);for(int y=0;y<520;y+=5)plazaRect(0,y,1280,1,plazaBlend(plazaBg,plazaCard,128));}
        plazaRound(0,527,1280,250,42,plazaAccent);plazaRound(0,532,1280,250,41,plazaCard);
        plazaGradient(45,542,1190,95,plazaCard,plazaBlend(plazaBg,plazaCard,100));
        plazaCenter(interuimedium30,640,583,plazaText,clock);plazaCenter(interuiregular18,640,610,plazaText,date);
        plazaLabel(290,636,570,interuiregular18,plazaText,title);
        plazaCenter(interuiregular14,640,682,plazaText,info);
        plazaCenter(interuiregular14,640,703,plazaText,"PlazaNX2   |   ZL/ZR Page   |   + Exit");
    }else if(style==PLAZA_DS){
        /* Two separate display regions: detail/status above, selection below. */
        color_t bezel=plazaBlend(plazaText,plazaBg,45),screen=plazaBlend(plazaCard,plazaBg,65);
        plazaRect(108,20,1064,278,bezel);plazaRect(116,28,1048,262,screen);
        for(int y=30;y<290;y+=10)plazaRect(118,y,1044,1,plazaBlend(screen,plazaBg,85));
        plazaRect(138,49,194,194,bezel);plazaRect(143,54,184,184,plazaCard);
        const ThemeLayoutObject *detailIcon=&themeCurrent.layoutObjects[ThemeLayoutId_MenuActiveEntryIcon];
        if(selected){
            const uint8_t *detail=selected->icon_gfx;ImageMode mode=selected->icon_mode;
            if(!detail){detail=selected->type==ENTRY_TYPE_FOLDER?folder_icon_large:invalid_icon_large;mode=IMAGE_MODE_RGB24;}
            if(detail&&detailIcon->size[0]>0&&detailIcon->size[1]>0)drawImageScaled(153,64,164,164,detail,detailIcon->size[0],detailIcon->size[1],mode);
        }
        DrawText(interuiregular18,353,79,plazaAccent,"APPLICATION INFO");
        DrawTextTruncate(interuimedium30,353,127,plazaText,title,738,"...");
        DrawText(interuiregular18,353,171,plazaText,selected?(selected->type==ENTRY_TYPE_FOLDER?"Folder":"Homebrew application"):"Library empty");
        if(selected&&selected->starred)DrawText(interuiregular18,353,207,plazaAccent,"Favourite");
        DrawText(interuiregular18,353,255,plazaText,date);
        plazaCenter(interuimedium30,1020,255,plazaText,clock);
        plazaRect(108,310,1064,346,bezel);plazaRect(116,318,1048,330,screen);
        plazaCenter(interuiregular14,1020,79,plazaText,"PLAZA NX2  /  DUAL SCREEN");
        plazaCenter(interuiregular14,640,678,plazaText,info);
        plazaCenter(interuiregular14,640,699,plazaText,"D-pad select  |  ZL/ZR page  |  X favourite");
    }else if(style==PLAZA_3DS){
        /* Recessed software tray with compact upper tool palette, selection display and bottom OPEN bar. */
        if(!wallpaperDrawn)plazaGradient(0,0,1280,720,plazaCard,plazaBlend(plazaBg,plazaText,18));
        plazaRound(154,133,972,439,20,plazaBlend(plazaBg,plazaText,52));
        plazaRound(159,138,962,429,17,plazaBlend(plazaBg,plazaCard,127));
        for(int y=153;y<560;y+=22)plazaRect(170,y,940,1,MakeColor(255,255,255,75));
        plazaRound(628,18,613,65,13,plazaCard);
        DrawTextTruncate(interuimedium30,646,54,plazaText,title,438,"...");
        plazaCenter(interuiregular14,1170,45,plazaText,clock);
        plazaCenter(interuiregular14,1170,66,plazaText,date);
        plazaGradient(0,578,1280,65,plazaCard,plazaBg);
        plazaCenter(interuiregular18,640,607,plazaText,"HOME MENU    |    PlazaNX2");
        plazaCenter(interuiregular14,640,631,plazaText,info);
        plazaRect(34,646,1212,2,line);
        plazaCenter(interuiregular14,640,682,plazaText,"X Favorite   Y Netloader   Minus Themes   + Exit");
    }else{
        /* Wii U GamePad-inspired glass plaza, three rows, dock of glossy rounded-square actions. */
        if(!wallpaperDrawn){
            plazaGradient(0,0,1280,720,white,plazaBlend(plazaBg,plazaAccent,35));
            for(int i=0;i<5;i++){int x=80+240*i;plazaRound(x,72+45*(i%2),180,180,90,MakeColor(255,255,255,28));}
            if(plazaPrefs.dark)plazaRect(0,0,1280,720,MakeColor(10,20,35,180));
        }
        plazaRound(34,24,64,64,19,plazaCard);plazaRound(43,34,46,46,16,plazaAccent);plazaCenter(interuimedium30,66,66,white,"P");
        DrawText(interuiregular18,114,60,plazaText,"PlazaNX2");
        plazaRound(305,26,670,62,24,plazaBlend(plazaCard,plazaText,22));
        plazaRound(308,29,664,56,22,plazaCard);
        plazaLabel(321,65,638,interuimedium30,plazaText,title);
        plazaCenter(interuiregular14,1170,49,plazaText,clock);plazaCenter(interuiregular14,1170,73,plazaText,info);
        plazaRound(218,546,844,110,28,plazaBlend(plazaBg,plazaText,37));
        plazaRound(222,549,836,103,26,plazaCard);
        plazaGradient(262,551,756,43,plazaBlend(plazaCard,white,170),plazaCard);
        plazaCenter(interuiregular14,640,690,plazaText,"X Favorite   Y Netloader   Minus Themes   + Exit");
    }
    const ThemeLayoutObject *icon=&themeCurrent.layoutObjects[ThemeLayoutId_MenuActiveEntryIcon];
    menuEntry_s *me=m->firstEntry;for(int i=0;me&&i<start;i++)me=me->next;
    for(int j=0;j<capacity;j++){
        int index=start+j;PlazaRect r=plazaTile(&plazaPrefs,j);bool active=index==m->curEntry&&me;
        if(!me&&modern)continue;
        if(modern){
            int radius=style==PLAZA_SWITCH2?14:1;
            if(active)plazaRound(r.x-5,r.y-5,r.w+10,r.h+10,radius+4,plazaAccent);
            else plazaRound(r.x,r.y,r.w,r.h,radius,line);
            plazaRound(r.x+1,r.y+1,r.w-2,r.h-2,radius,plazaCard);
        }else plazaGlossTile(r,active,!me);
        if(!me){plazaDrawThemeImage(PLAZA_THEME_EMPTY,r.x+6,r.y+6,r.w-12,r.h-12,false);continue;}
        plazaDrawThemeImage(active?PLAZA_THEME_SELECTED:PLAZA_THEME_TILE,r.x+3,r.y+3,r.w-6,r.h-6,true);
        const uint8_t *img=me->icon_gfx;ImageMode mode=me->icon_mode;
        if(!img){img=me->type==ENTRY_TYPE_FOLDER?folder_icon_large:invalid_icon_large;mode=IMAGE_MODE_RGB24;}
        PlazaRect ir=plazaIcon(&plazaPrefs,r);
        /* Use untouched app icons; only the outer case is styled. */
        if(me->type==ENTRY_TYPE_FOLDER&&plazaDrawThemeImage(PLAZA_THEME_FOLDER,ir.x,ir.y,ir.w,ir.h,false)){}
        else if(img&&icon->size[0]>0&&icon->size[1]>0)drawImageScaled(ir.x,ir.y,ir.w,ir.h,img,icon->size[0],icon->size[1],mode);
        if(plazaPrefs.names&&!modern){
            if(style==PLAZA_WII&&r.w-r.h>32)plazaLabel(ir.x+ir.w+5,r.y+r.h/2+5,r.x+r.w-ir.x-ir.w-12,interuiregular14,plazaText,me->name);
            else plazaLabel(r.x+5,r.y+r.h-6,r.w-10,interuiregular14,plazaText,me->name);
        }
        if(plazaOrgGetReveal()&&me->type==ENTRY_TYPE_FOLDER&&plazaOrgIsHidden(me->path))DrawText(interuiregular14,r.x+6,r.y+19,plazaAccent,"HIDDEN");
        if(me->starred)DrawText(interuiregular18,r.x+6,r.y+20,plazaAccent,themeCurrent.labelStarOnText);
        me=me->next;
    }
    for(int i=0;i<PLAZA_ACTION_COUNT;i++)plazaDrawAction(i);
    if(menuPlazaSettings())plazaDrawSettings();
}
bool menuPlazaClassicTouch(int x,int y){
    if(hbmenu_state!=HBMENU_DEFAULT||!plazaPrefs.layout||menuIsMsgBoxOpen())return false;
    if(y>=25&&y<75&&x>=550&&x<734){menuPlazaTab(false);return true;}
    if(y>=25&&y<75&&x>=740&&x<914){menuPlazaTab(true);return true;}
    return false;
}
static void plazaClassicHint(void){
    if(hbmenu_state!=HBMENU_DEFAULT||!plazaPrefs.layout)return;
    plazaColors();plazaRound(550,25,184,50,12,plazaCard);plazaCenter(interuiregular18,642,57,plazaText,"L  Appearance");
    plazaRound(740,25,174,50,12,plazaCard);plazaCenter(interuiregular18,827,57,plazaText,"R  Library");
}
#endif

void menuLoop(void) {
    menuEntry_s* me;
    menu_s* menu = NULL;
    int i;
    int x, y, endy = 720;
    int curPos[2]={0};
    netloaderState netloader_state;
    ThemeLayoutObject *layoutobj = NULL;

    memset(&netloader_state, 0, sizeof(netloader_state));
    netloaderGetState(&netloader_state);

    if(hbmenu_state == HBMENU_DEFAULT && netloader_state.activated) {
        hbmenu_state = HBMENU_NETLOADER_ACTIVE;

        menuCloseMsgBox();
        menuCreateMsgBox(780,300, "");
    } else if(hbmenu_state == HBMENU_NETLOADER_ACTIVE && !netloader_state.activated && !netloader_state.launch_app) {
        hbmenu_state = HBMENU_DEFAULT;
        menuScan(".");//Reload the menu since netloader may have deleted the NRO if the transfer aborted.

        menuCloseMsgBox();
        menuMsgBoxSetNetloaderState(0, NULL, 0, 0);
    }

    if (netloader_state.errormsg[0]) {
        menuCloseMsgBox();
        menuCreateMsgBox(780,300, netloader_state.errormsg);
    }

    if(hbmenu_state == HBMENU_NETLOADER_ACTIVE) {
        menuUpdateNetloader(&netloader_state);
    }

    menu = menuGetCurrent();
#ifdef __SWITCH2__
    if(hbmenu_state==HBMENU_DEFAULT)plazaTickNup();
    if (menuPlazaGrid()) { plazaDrawGrid(menu); menuDrawMsgBox(); return; }
#endif

    for (i=0; i<3; i++) {
        if (i==2) layoutobj = &themeCurrent.layoutObjects[ThemeLayoutId_BackWave];
        if (i==1) layoutobj = &themeCurrent.layoutObjects[ThemeLayoutId_MiddleWave];
        if (i==0) layoutobj = &themeCurrent.layoutObjects[ThemeLayoutId_FrontWave];
        if (layoutobj->visible && layoutobj->size[1] >= 0 && layoutobj->size[1] <= 720-10) {
            endy = 720 - layoutobj->size[1] + 10;
            break;
        }
    }

    for (y=0; y<endy; y++) {
        for (x=0; x<1280; x+=4) {// don't draw bottom pixels as they are covered by the waves
            Draw4PixelsRaw(x, y, themeCurrent.backgroundColor);
        }
    }

    layoutobj = &themeCurrent.layoutObjects[ThemeLayoutId_BackgroundImage];
    assetsDataEntry *data = NULL;
    assetsGetData(AssetId_background_image, &data);
    if (layoutobj->visible && data) drawImage(layoutobj->posStart[0], layoutobj->posStart[1], data->imageSize[0], endy < data->imageSize[1] ? endy : data->imageSize[1], data->buffer, data->imageMode);

    layoutobj = &themeCurrent.layoutObjects[ThemeLayoutId_BackWave];
    if (layoutobj->visible) drawWave(0, menuTimer, themeCurrent.backWaveColor, layoutobj->size[1], 0.0, 3.0);
    layoutobj = &themeCurrent.layoutObjects[ThemeLayoutId_MiddleWave];
    if (layoutobj->visible) drawWave(1, menuTimer, themeCurrent.middleWaveColor, layoutobj->size[1], 2.0, 3.5);
    layoutobj = &themeCurrent.layoutObjects[ThemeLayoutId_FrontWave];
    if (layoutobj->visible) drawWave(2, menuTimer, themeCurrent.frontWaveColor, layoutobj->size[1], 4.0, -2.5);
    menuTimer += 0.05;

    layoutobj = &themeCurrent.layoutObjects[ThemeLayoutId_Logo];
    if(themeGlobalPreset == THEME_PRESET_DARK)
        assetsGetData(AssetId_hbmenu_logo_dark, &data);
    else assetsGetData(AssetId_hbmenu_logo_light, &data);

    if (layoutobj->visible) {
        if (!themeCurrent.logoColor_set)
            drawImage(layoutobj->posStart[0], layoutobj->posStart[1], data->imageSize[0], data->imageSize[1], data->buffer, data->imageMode);
        else {
            drawIcon(layoutobj->posStart[0], layoutobj->posStart[1], data->imageSize[0], data->imageSize[1], data->buffer, themeCurrent.logoColor);
        }
    }

    DrawTextFromLayout(ThemeLayoutId_HbmenuVersion, themeCurrent.textColor, VERSION);
    u32 statusXPos = drawStatus();

    #ifdef __SWITCH__
    AppletType at = appletGetAppletType();
    layoutobj = &themeCurrent.layoutObjects[ThemeLayoutId_AttentionText];
    if (at != AppletType_Application && at != AppletType_SystemApplication && layoutobj->visible) {
        const char* appletMode = textGetString(StrId_AppletMode);
        u32 x_pos = GetTextXCoordinate(layoutobj->font, statusXPos, appletMode, 'r');
        DrawText(layoutobj->font, layoutobj->posType ? x_pos + layoutobj->posStart[0] : layoutobj->posStart[0], layoutobj->posStart[1], themeCurrent.attentionTextColor, appletMode);
    }
    const char* loaderInfo = envGetLoaderInfo();
    layoutobj = &themeCurrent.layoutObjects[ThemeLayoutId_LoaderInfo];
    if (loaderInfo && layoutobj->visible) {
        u32 x_pos = layoutobj->posStart[0];
        char* spacePos = strchr(loaderInfo, ' ');
        if (spacePos) {
            char tempbuf[64] = {0};
            size_t tempsize = spacePos - loaderInfo + 1;
            if (tempsize > sizeof(tempbuf)-1) tempsize = sizeof(tempbuf)-1;
            memcpy(tempbuf, loaderInfo, tempsize);
            x_pos = GetTextXCoordinate(layoutobj->font, layoutobj->posEnd[0], tempbuf, 'r');
        }
        DrawText(layoutobj->font, x_pos, layoutobj->posStart[1], themeCurrent.textColor, loaderInfo);
    }
    #endif

    #ifdef PERF_LOG_DRAW//Seperate from the PERF_LOG define since this might affect perf.
    extern u64 g_tickdiff_frame;

    char tmpstr[64];

    snprintf(tmpstr, sizeof(tmpstr)-1, "%lu", g_tickdiff_frame);
    DrawTextFromLayout(ThemeLayoutId_LogInfo, themeCurrent.textColor, tmpstr);
    #endif

    if (menu->nEntries==0 || hbmenu_state == HBMENU_NETLOADER_ACTIVE)
    {
        if (hbmenu_state == HBMENU_NETLOADER_ACTIVE) {
            if (netloader_state.launch_app) {
                hbmenu_state = HBMENU_DEFAULT;
                menuCloseMsgBox();
                menuMsgBoxSetNetloaderState(0, NULL, 0, 0);
                menuCreateMsgBox(240,240,  textGetString(StrId_Loading));
                launchMenuEntryTask(netloader_state.me);
            }
        } else {
            DrawTextFromLayout(ThemeLayoutId_InfoMsg, themeCurrent.textColor, textGetString(StrId_NoAppsFound_Msg));
        }
        drawButtons(menu, true, curPos);
    }
    else
    {
        static int v = 0;
        layoutobj = &themeCurrent.layoutObjects[ThemeLayoutId_MenuListTiles];
        int entries_count = layoutobj->posEnd[0];
        layoutobj = &themeCurrent.layoutObjects[ThemeLayoutId_MenuList];

        // Gentle Realign only when not manually moving
        if (menu->slideSpeed == 0) {
            if (menu->nEntries > entries_count) {
                int wanted_x = clamp(-menu->curEntry * layoutobj->posEnd[0], -(menu->nEntries - entries_count) * layoutobj->posEnd[0], 0);
                menu->xPos += v;
                v += (wanted_x - menu->xPos) / 3;
                v /= 2;
            }
            else {
                menu->xPos = v = 0;
            }
        }
        else {
            menu->xPos += menu->slideSpeed;

            if (abs(menu->slideSpeed) > 2) {
                // Slow down way faster when outside the normal bounds
                if (menu->xPos > 0 || menu->xPos < -(menu->nEntries) * layoutobj->posEnd[0]) {
                    menu->slideSpeed *= .5f;
                }
                else {
                    menu->slideSpeed *= .9f;
                }
            }
            else {
                menu->slideSpeed = 0;
            }

            menu->curEntry = clamp(roundf(-((float) menu->xPos / layoutobj->posEnd[0])), 0, menu->nEntries);
        }

        menuEntry_s *active_entry = NULL;

        // Draw menu entries
        for (me = menu->firstEntry, i = 0; me; me = me->next, i ++) {
            int entry_start_x = layoutobj->posStart[0] + i * layoutobj->posEnd[0];
            int entry_draw_x = entry_start_x + menu->xPos;

            int screen_width = 1280;
            if (entry_start_x >= (screen_width - menu->xPos))
                break;

            int is_active = i==menu->curEntry;

            if (is_active)
                active_entry = me;

            if (!is_active && entry_draw_x < -(layoutobj->posStart[0] + layoutobj->posEnd[0]))
                continue;

            drawEntry(me, entry_draw_x, is_active);
        }

        layoutobj = &themeCurrent.layoutObjects[ThemeLayoutId_MenuTypeMsg];
        int getX=0;

        if (layoutobj->visible) {
            getX = GetTextXCoordinate(layoutobj->font, layoutobj->posStart[0], textGetString(StrId_ThemeMenu), 'r');

            if(hbmenu_state == HBMENU_THEME_MENU) {
                DrawText(layoutobj->font, getX, layoutobj->posStart[1], themeCurrent.textColor, textGetString(StrId_ThemeMenu));
            } else {
                //DrawText(interuiregular18, getX, 30 + 26 + 32 + 10, themeCurrent.textColor, textGetString(StrId_ThemeMenu));
                //DrawText(fontscale7, getX - 40,  30 + 26 + 32 + 10, themeCurrent.textColor, themeCurrent.buttonMText);
            }
        }

        if(active_entry != NULL) {
            const char *buttonstr = "";

            if (active_entry->type == ENTRY_TYPE_THEME)
                buttonstr = textGetString(StrId_Actions_Apply);
            else if (active_entry->type != ENTRY_TYPE_FOLDER)
                buttonstr = textGetString(StrId_Actions_Launch);
            else
                buttonstr = textGetString(StrId_Actions_Open);

            layoutobj = &themeCurrent.layoutObjects[ThemeLayoutId_ButtonAText];
            DrawTextFromLayoutRelative(ThemeLayoutId_ButtonAText, curPos[0], curPos[1], layoutobj->posStart, curPos, themeCurrent.textColor, buttonstr, 'l');
            layoutobj = &themeCurrent.layoutObjects[ThemeLayoutId_ButtonA];
            DrawTextFromLayoutRelative(ThemeLayoutId_ButtonA, curPos[0], curPos[1], layoutobj->posStart, curPos, themeCurrent.textColor, themeCurrent.buttonAText, 'l');
        }

        drawButtons(menu, false, curPos);

        if (active_entry && active_entry->type != ENTRY_TYPE_THEME) {
            const char *buttonstr = "";
            if (active_entry->starred)
                buttonstr = textGetString(StrId_Actions_Unstar);
            else
                buttonstr = textGetString(StrId_Actions_Star);

            layoutobj = &themeCurrent.layoutObjects[ThemeLayoutId_ButtonXText];
            DrawTextFromLayoutRelative(ThemeLayoutId_ButtonXText, curPos[0], curPos[1], layoutobj->posStart, curPos, themeCurrent.textColor, buttonstr, 'r');
            layoutobj = &themeCurrent.layoutObjects[ThemeLayoutId_ButtonX];
            DrawTextFromLayoutRelative(ThemeLayoutId_ButtonX, curPos[0], curPos[1], layoutobj->posStart, curPos, themeCurrent.textColor, themeCurrent.buttonXText, 'l');
        }

    }

    layoutobj = &themeCurrent.layoutObjects[ThemeLayoutId_MenuPath];
    if (layoutobj->visible) DrawTextTruncate(layoutobj->font, layoutobj->posStart[0], layoutobj->posStart[1], themeCurrent.textColor, menu->dirname, layoutobj->size[0], "...");

#ifdef __SWITCH2__
    plazaClassicHint();
    if (menuPlazaSettings()) { plazaColors(); plazaDrawSettings(); }
#endif
    menuDrawMsgBox();
}
