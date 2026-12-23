#include <time.h>
#include "common.h"
#include "netloader.h"
#include "plaza.h"
#include "plaza_org.h"
#include "plaza_media.h"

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
static uint8_t *plazaWallpaper;
static color_t plazaText,plazaCard,plazaAccent,plazaBg;
static void plazaColors(void){
    const color_t accents[]={MakeColor(47,165,204,255),MakeColor(111,107,223,255),MakeColor(38,171,126,255),MakeColor(220,99,137,255),themeCurrent.highlightColor};
    const color_t backgrounds[]={MakeColor(222,239,244,255),MakeColor(235,235,235,255),MakeColor(247,248,249,255),MakeColor(217,222,228,255),MakeColor(228,236,241,255)};
    unsigned style=plazaPrefs.style;
    plazaAccent=accents[plazaPrefs.palette];plazaBg=backgrounds[style];plazaText=MakeColor(39,51,59,255);plazaCard=MakeColor(253,254,255,255);
    if(style==PLAZA_SWITCH&&plazaPrefs.palette==0)plazaAccent=MakeColor(0,164,154,255);
    if(style==PLAZA_SWITCH2&&plazaPrefs.palette==0)plazaAccent=MakeColor(0,151,192,255);
    if(style==PLAZA_3DS&&plazaPrefs.palette==0)plazaAccent=MakeColor(79,187,190,255);
    if(plazaPrefs.palette==4){plazaBg=themeCurrent.backgroundColor;plazaText=themeCurrent.textColor;plazaCard=themeCurrent.borderColor;}
    if(plazaPrefs.dark){plazaBg=MakeColor(27,32,39,255);plazaCard=MakeColor(49,56,66,255);plazaText=MakeColor(242,246,250,255);}
}
static void plazaRect(int x,int y,int w,int h,color_t c){if(w>0&&h>0)renderRect(x,y,x+w,y+h,c.abgr);}
static void plazaRound(int x,int y,int w,int h,int radius,color_t c){
    if(radius>h/2)radius=h/2;
    if(radius>w/2)radius=w/2;
    plazaRect(x,y+radius,w,h-2*radius,c);
    for(int i=0;i<radius;){
        int j=radius-i-1,inset=radius-(int)sqrt((double)(radius*radius-j*j)),end=i+1;
        while(end<radius){int k=radius-end-1;if(radius-(int)sqrt((double)(radius*radius-k*k))!=inset)break;end++;}
        plazaRect(x+inset,y+i,w-2*inset,end-i,c);plazaRect(x+inset,y+h-end,w-2*inset,end-i,c);i=end;
    }
}
static color_t plazaBlend(color_t a,color_t b,int t){return MakeColor((a.r*(255-t)+b.r*t)/255,(a.g*(255-t)+b.g*t)/255,(a.b*(255-t)+b.b*t)/255,255);}
static void plazaGradient(int x,int y,int w,int h,color_t top,color_t bottom){
    if(w<=0||h<=0)return;
    const int bands=12;
    for(int i=0;i<bands;i++){int y0=h*i/bands,y1=h*(i+1)/bands;plazaRect(x,y+y0,w,y1-y0,plazaBlend(top,bottom,i*255/(bands-1)));}
}
static int plazaRadius(void){
    switch(plazaPrefs.style){case PLAZA_SWITCH:return 3;case PLAZA_SWITCH2:return 16;case PLAZA_3DS:return 13;case PLAZA_WII:return 18;default:return 20;}
}
static void plazaGlossTile(PlazaRect r,bool active,bool empty){
    int radius=plazaRadius();unsigned style=plazaPrefs.style;
    color_t rim=active?plazaAccent:plazaBlend(plazaCard,plazaText,style==PLAZA_SWITCH?35:55);
    int border=active?4:2;
    if(style==PLAZA_WIIU||style==PLAZA_WII||style==PLAZA_3DS)
        plazaRound(r.x,r.y+4,r.w,r.h,radius,MakeColor(32,44,55,43));
    plazaRound(r.x,r.y,r.w,r.h,radius,rim);
    color_t base=empty?plazaBlend(plazaCard,plazaBg,150):plazaCard;
    plazaRound(r.x+border,r.y+border,r.w-2*border,r.h-2*border,radius-border>0?radius-border:1,base);
    if(plazaPrefs.gloss && (style==PLAZA_WIIU||style==PLAZA_WII||style==PLAZA_3DS)){
        color_t shine=plazaPrefs.dark?plazaBlend(base,MakeColor(255,255,255,255),55):MakeColor(255,255,255,255);
        color_t shade=plazaBlend(base,plazaAccent,plazaPrefs.gloss==2?44:22);
        int inset=radius+2;
        plazaGradient(r.x+inset,r.y+border+1,r.w-inset*2,r.h/3,shine,base);
        plazaGradient(r.x+inset,r.y+r.h-r.h/4-border,r.w-inset*2,r.h/4,base,shade);
        if(plazaPrefs.gloss==2)plazaRect(r.x+inset,r.y+border+2,r.w-inset*2,2,shine);
    }
}
static void plazaCenter(u32 font,int x,int y,color_t col,const char *s){DrawText(font,GetTextXCoordinate(font,x,s,'c'),y,col,s);}
static void plazaSavePrefs(void){mkdir("sdmc:/config",0777);mkdir("sdmc:/config/plazanx2",0777);plazaSaved=plazaSave(PLAZA_PREFS_PATH,&plazaPrefs);}
static bool plazaOrgPage,plazaChoosing;
static unsigned plazaWallpaperGen=~0u;
static char plazaMoveFrom[PLAZA_ORG_PATH_MAX],plazaMovePath[PLAZA_ORG_PATH_MAX];
static char plazaDest[64][PLAZA_ORG_PATH_MAX];static unsigned plazaDestCount,plazaDestIndex;
static void plazaReloadWallpaper(void){
    unsigned gen=plazaMediaGeneration(PLAZA_MEDIA_WALLPAPER);if(gen==plazaWallpaperGen)return;plazaWallpaperGen=gen;
    if(plazaWallpaper)FreeImageBuffer(plazaWallpaper);
    plazaWallpaper=NULL;
    char path[PLAZA_MEDIA_PATH_MAX];if(!plazaMediaPath(PLAZA_MEDIA_WALLPAPER,path,sizeof path))return;
    FILE *f=fopen(path,"rb");if(!f)return;
    long n=fseek(f,0,SEEK_END)==0?ftell(f):-1;
    if(n>0&&n<=8*1024*1024&&fseek(f,0,SEEK_SET)==0){
        uint8_t *raw=malloc((size_t)n),*out=malloc(1280*720*3);
        if(raw&&out&&fread(raw,1,(size_t)n,f)==(size_t)n&&assetsLoadJpgFromMemory(raw,(size_t)n,out,IMAGE_MODE_RGB24,1280,720)){plazaWallpaper=out;out=NULL;}free(raw);free(out);
    }fclose(f);
}
void menuPlazaStartup(void){
    mkdir("sdmc:/config",0777);mkdir("sdmc:/config/plazanx2",0777);
    plazaLoad(PLAZA_PREFS_PATH,&plazaPrefs);plazaOrgLoad(PLAZA_ORG_CONFIG);plazaMediaInit("sdmc:/config/plazanx2");
    plazaReloadWallpaper();
}
void menuPlazaExit(void){if(plazaWallpaper)FreeImageBuffer(plazaWallpaper);
    plazaWallpaper=NULL;}
bool menuPlazaGrid(void){return hbmenu_state==HBMENU_DEFAULT&&plazaPrefs.layout==0;}
bool menuPlazaSettings(void){return hbmenu_state==HBMENU_DEFAULT&&plazaSettingsOpen;}
void menuPlazaToggle(void){if(hbmenu_state!=HBMENU_DEFAULT||menuIsMsgBoxOpen())return;plazaSettingsOpen=!plazaSettingsOpen;plazaChoosing=false;plazaOrgPage=false;plazaSettingRow=0;if(!plazaSettingsOpen)plazaSavePrefs();}
void menuPlazaTab(bool org){if(hbmenu_state!=HBMENU_DEFAULT||menuIsMsgBoxOpen())return;plazaSettingsOpen=true;plazaOrgPage=org;plazaChoosing=false;plazaSettingRow=0;}
void menuPlazaCancel(void){if(plazaChoosing){plazaChoosing=false;return;}menuPlazaToggle();}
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
    if((row==0||row==1||row==2)&&!plazaOrgCanOrganize(m->dirname)){plazaNotice("Open a directory under sdmc:/switch first.");return;}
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
void menuPlazaSettingMove(int direction){if(!menuPlazaSettings())return;if(plazaChoosing){if(direction<0&&plazaDestIndex)plazaDestIndex--;else if(direction>0&&plazaDestIndex+1<plazaDestCount)plazaDestIndex++;return;}unsigned rows=plazaOrgPage?6:PLAZA_APPEARANCE_ROWS;plazaSettingRow=(plazaSettingRow+rows+(direction<0?-1:1))%rows;}
void menuPlazaSettingChange(int direction){
    if(!menuPlazaSettings())return;
    if(plazaChoosing){plazaChooseMove();return;}
    if(plazaOrgPage){plazaFolderAction(plazaSettingRow);return;}
    if(plazaSettingRow<=9){plazaChange(&plazaPrefs,plazaSettingRow,direction);plazaSavePrefs();}
    else if(plazaSettingRow<=12){PlazaMediaKind kind=plazaSettingRow==10?PLAZA_MEDIA_WALLPAPER:plazaSettingRow==11?PLAZA_MEDIA_MUSIC:PLAZA_MEDIA_SFX;plazaSaved=plazaMediaCycle(kind,direction);if(kind==PLAZA_MEDIA_WALLPAPER&&!plazaPrefs.wallpaper){plazaPrefs.wallpaper=1;plazaSavePrefs();}plazaReloadWallpaper();}
    else{plazaSaved=plazaMediaRefresh();plazaReloadWallpaper();}
}
void menuPlazaTouch(int x,int y,bool swipe,int direction){
    if(menuIsMsgBoxOpen()||hbmenu_state!=HBMENU_DEFAULT)return;
    menu_s *m=menuGetCurrent();
    if(menuPlazaSettings()){
        if(swipe)return;
        if(x>995&&x<1180&&y<120){menuPlazaCancel();return;}
        if(y>=112&&y<163){if(x>=235&&x<625)menuPlazaTab(false);else if(x>=650&&x<1045)menuPlazaTab(true);return;}
        if(plazaChoosing){unsigned first=plazaDestIndex/8*8;if(x>=260&&x<1020&&y>=194&&y<194+8*48){unsigned i=first+(y-194)/48;if(i<plazaDestCount){if(i==plazaDestIndex)plazaChooseMove();else plazaDestIndex=i;}}return;}
        if(!plazaOrgPage&&y>=165&&y<190){menuPlazaSettingMove(-1);return;}
        if(!plazaOrgPage&&y>=577&&y<606){menuPlazaSettingMove(1);return;}
        if(x>=260&&x<1020&&y>=194&&y<194+(plazaOrgPage?6*54:PLAZA_APPEARANCE_VISIBLE*47)){
            unsigned first=plazaOrgPage?0:plazaSettingsFirst(plazaSettingRow);
            plazaSettingRow=first+(unsigned)(y-194)/(plazaOrgPage?54:47);menuPlazaSettingChange(x<640?-1:1);}return;
    }
    if(!menuPlazaGrid())return;
    if(swipe){m->curEntry=plazaMove(&plazaPrefs,m->curEntry,m->nEntries,0,0,direction);return;}
    if(x>=765&&x<937&&y>=25&&y<90){menuPlazaToggle();return;}
    if(y>=651&&y<689){
        if(x>=32&&x<208){menuPlazaQuickFolder(PLAZA_SHORTCUT_CREATE);return;}
        if(x>=220&&x<408){menuPlazaQuickFolder(PLAZA_SHORTCUT_REVEAL);return;}
        if(x>=420&&x<650){menuPlazaQuickFolder(PLAZA_SHORTCUT_HIDE);return;}
    }
    if(x>=32&&x<145&&y>=580&&y<642){launchMenuBackTask();return;}
    if(x>=1110&&x<1245&&y>=580&&y<642&&m->nEntries){menuHandleAButton();return;}
    int i=plazaHit(&plazaPrefs,m->curEntry,m->nEntries,x,y);
    if(i>=0){if(i==m->curEntry)menuHandleAButton();else m->curEntry=i;}
}
static void plazaDrawSettings(void){
    plazaRect(0,0,1280,720,MakeColor(10,30,40,120));plazaRound(228,92,824,565,22,plazaCard);
    plazaRound(250,110,370,50,12,!plazaOrgPage?plazaAccent:plazaBg);plazaRound(646,110,370,50,12,plazaOrgPage?plazaAccent:plazaBg);
    plazaCenter(interuiregular18,435,142,!plazaOrgPage?MakeColor(255,255,255,255):plazaText,"L   Appearance");plazaCenter(interuiregular18,831,142,plazaOrgPage?MakeColor(255,255,255,255):plazaText,"R   Library");
    if(plazaChoosing){
        DrawText(interuiregular18,260,184,plazaText,"Choose destination (A confirms in next step)");unsigned first=plazaDestIndex/8*8;
        for(unsigned j=0;j<8&&first+j<plazaDestCount;j++){unsigned i=first+j;int y=194+48*j;plazaRound(260,y,760,42,10,i==plazaDestIndex?plazaAccent:plazaBg);DrawTextTruncate(interuiregular14,276,y+27,i==plazaDestIndex?MakeColor(255,255,255,255):plazaText,plazaDest[i],714,"...");}
        char info[64];snprintf(info,sizeof info,"%u/%u  |  Up/Down: select   A: move   B: cancel",plazaDestIndex+1,plazaDestCount);DrawText(interuiregular14,260,621,plazaText,info);
    }else{
        const char *names[]={"Menu style","Layout","Icon size / columns","Rows","Grid spacing","Accent","Colour mode","Gloss / shine","App labels","Music volume","Wallpaper","Music track","Click SFX","Refresh media"};
        const char *colors[]={"Sky blue","Indigo","Mint","Rose","Theme colours"};
        const char *sizes[]={"XL (4 columns)","Large (5 columns)","Medium (6 columns)","Small (7 columns)","XS (8 columns)"};
        const char *rowsText[]={"Automatic","1 row","2 rows","3 rows"},*spacing[]={"Compact","Normal","Wide"},*gloss[]={"Matte","Soft","Glossy"};
        char vol[16];snprintf(vol,sizeof vol,"%u%%",plazaPrefs.volume);
        const char *values[]={plazaStyleName(plazaPrefs.style),plazaPrefs.layout?"Original classic":"Styled grid",sizes[plazaPrefs.columns-4],rowsText[plazaPrefs.rows],spacing[plazaPrefs.spacing],colors[plazaPrefs.palette],plazaPrefs.dark?"Dark":"Light",gloss[plazaPrefs.gloss],plazaPrefs.names?"Show":"Hide",vol,plazaMediaName(PLAZA_MEDIA_WALLPAPER),plazaMediaName(PLAZA_MEDIA_MUSIC),plazaMediaName(PLAZA_MEDIA_SFX),"Rescan"};
        const char *orgNames[]={"New folder","Move selected app / folder","Hide / unhide selected folder","Sort homebrew","Show hidden folders","Refresh apps"};const char *sorts[]={"A to Z","Z to A","Author"};const char *orgValues[]={"Create","Choose folder","Toggle","",plazaOrgGetReveal()?"Yes":"No","Rescan"};orgValues[3]=sorts[plazaOrgGetSort()];
        unsigned rows=plazaOrgPage?6:PLAZA_APPEARANCE_VISIBLE,first=plazaOrgPage?0:plazaSettingsFirst(plazaSettingRow);
        int stride=plazaOrgPage?54:47;
        for(unsigned j=0;j<rows;j++){unsigned i=first+j;int y=194+stride*j;plazaRound(260,y,760,stride-5,10,i==plazaSettingRow?plazaAccent:plazaBg);color_t tc=i==plazaSettingRow?MakeColor(255,255,255,255):plazaText;
            DrawTextTruncate(interuiregular18,278,y+30,tc,plazaOrgPage?orgNames[i]:names[i],380,"...");DrawTextTruncate(interuiregular14,700,y+30,tc,plazaOrgPage?orgValues[i]:values[i],290,"...");}
        if(!plazaOrgPage){char page[40];snprintf(page,sizeof page,"%u / %u",plazaSettingRow+1,PLAZA_APPEARANCE_ROWS);plazaCenter(interuiregular14,640,184,plazaText,first?"^  More settings  ^":"Appearance");plazaCenter(interuiregular14,640,598,plazaText,page);}
        DrawText(interuiregular14,260,615,plazaText,plazaSaved?"A / Left / Right: change   B: close":"Could not save preferences. Current session still works.");
        DrawText(interuiregular14,260,640,plazaText,plazaOrgPage?"Folders are limited to /switch. No file overwrite.":"Minus: original themes. Custom assets in /config/plazanx2/.");
    }
    plazaRound(995,38,172,46,16,plazaAccent);plazaCenter(interuiregular18,1081,67,MakeColor(255,255,255,255),"Close (B)");
}
static void plazaDrawGrid(menu_s *m){
    plazaColors();plazaRect(0,0,1280,720,plazaBg);
    bool wallpaperDrawn=false;
    if(plazaPrefs.wallpaper && strcmp(plazaMediaName(PLAZA_MEDIA_WALLPAPER),"None")){
        if(plazaWallpaper){drawImage(0,0,1280,720,plazaWallpaper,IMAGE_MODE_RGB24);wallpaperDrawn=true;}
        else{assetsDataEntry *wall=NULL;assetsGetData(AssetId_background_image,&wall);if(wall&&wall->buffer&&wall->imageSize[0]&&wall->imageSize[1]){drawImageScaled(0,0,1280,720,wall->buffer,wall->imageSize[0],wall->imageSize[1],wall->imageMode);wallpaperDrawn=true;}}
    }
    unsigned style=plazaPrefs.style;
    if(!wallpaperDrawn){
        if(style==PLAZA_3DS){
            /* Recessed software tray and pale rails, reminiscent of the handheld menu. */
            plazaRound(40,112,1200,447,17,plazaBlend(plazaBg,plazaText,25));
            plazaRound(44,116,1192,439,14,plazaBlend(plazaBg,plazaCard,140));
        }else if(style==PLAZA_WII){
            for(int y=116;y<556;y+=5)plazaRect(0,y,1280,1,plazaBlend(plazaBg,plazaCard,95));
        }else if(style==PLAZA_WIIU){
            plazaGradient(0,111,1280,450,plazaBg,plazaBlend(plazaBg,plazaAccent,29));
        }
    }
    if(style==PLAZA_WIIU||style==PLAZA_WII||style==PLAZA_3DS){
        plazaGradient(0,0,1280,108,plazaCard,plazaBlend(plazaBg,plazaAccent,40));
        plazaRect(0,104,1280,3,plazaAccent);
    }else{plazaRect(0,0,1280,108,plazaBg);plazaRect(44,103,1192,1,plazaBlend(plazaBg,plazaText,64));}
    if(style==PLAZA_WII){
        plazaRound(42,29,235,65,21,plazaCard);plazaCenter(interuimedium30,159,62,plazaText,"PlazaNX2");plazaCenter(interuiregular14,159,84,plazaText,"Wii Channels");
    }else if(style==PLAZA_3DS){
        plazaRound(45,28,246,64,12,plazaBlend(plazaBg,plazaCard,170));DrawText(interuimedium30,59,65,plazaText,"PlazaNX2");DrawText(interuiregular14,62,87,plazaText,"HOME   /   3DS");
    }else{
        DrawText(interuimedium30,56,66,plazaText,"PlazaNX2");DrawText(interuiregular14,59,90,plazaText,plazaStyleName(style));
    }
    char info[64];int capacity=plazaCapacity(&plazaPrefs),start=plazaPageStart(&plazaPrefs,m->curEntry,m->nEntries),pages=m->nEntries?(m->nEntries+capacity-1)/capacity:1;
    snprintf(info,sizeof info,"%d / %d",start/capacity+1,pages);plazaCenter(interuiregular18,640,74,plazaText,info);
    plazaRound(765,38,172,46,16,plazaAccent);plazaCenter(interuiregular18,851,67,MakeColor(255,255,255,255),"Settings (L)");
    color_t oldText=themeCurrent.textColor;themeCurrent.textColor=plazaText;drawStatus();themeCurrent.textColor=oldText;
    /* Original app metadata and image buffers; GPU scales the large icons. */
    const ThemeLayoutObject *icon=&themeCurrent.layoutObjects[ThemeLayoutId_MenuActiveEntryIcon];
    menuEntry_s *selected=NULL,*me=m->firstEntry;for(int i=0;me&&i<start;i++)me=me->next;
    for(int j=0;j<capacity;j++){
        int index=start+j;PlazaRect r=plazaTile(&plazaPrefs,j);bool active=index==m->curEntry&&me;
        /* Switch-style rows show occupied slots; channel and plaza styles retain empty spaces. */
        if(!me&&(style==PLAZA_SWITCH||style==PLAZA_SWITCH2))continue;
        plazaGlossTile(r,active,!me);
        if(!me)continue;
        const uint8_t *img=me->icon_gfx;ImageMode mode=me->icon_mode;
        if(!img){img=me->type==ENTRY_TYPE_FOLDER?folder_icon_large:invalid_icon_large;mode=IMAGE_MODE_RGB24;}
        PlazaRect ir=plazaIcon(&plazaPrefs,r);
        if(img&&icon->size[0]>0&&icon->size[1]>0)drawImageScaled(ir.x,ir.y,ir.w,ir.h,img,icon->size[0],icon->size[1],mode);
        if(plazaPrefs.names){
            int tx=r.x+8,ty=r.y+r.h-9;uint32_t font=interuiregular14,width=0,height=0;
            GetTextDimensions(font,me->name,&width,&height);
            if(width<=(unsigned)(r.w-16))tx=r.x+(r.w-width)/2;
            DrawTextTruncate(font,tx,ty,plazaText,me->name,r.w-16,"...");
        }
        if(plazaOrgGetReveal()&&me->type==ENTRY_TYPE_FOLDER&&plazaOrgIsHidden(me->path))DrawText(interuiregular14,r.x+8,r.y+24,plazaAccent,"HIDDEN");
        if(me->starred)DrawText(interuiregular18,r.x+8,r.y+24,plazaAccent,themeCurrent.labelStarOnText);
        if(active)selected=me;
        me=me->next;
    }
    if(!m->nEntries){plazaRound(365,270,550,100,18,plazaCard);plazaCenter(interuimedium30,640,311,plazaText,"No homebrew found");plazaCenter(interuiregular18,640,345,plazaText,"Copy NRO apps into your switch folder.");}
    if(style==PLAZA_WIIU||style==PLAZA_WII||style==PLAZA_3DS)plazaGradient(0,574,1280,146,plazaCard,plazaBlend(plazaBg,plazaAccent,26));else plazaRect(0,574,1280,146,plazaBg);
    plazaRect(44,574,1192,style==PLAZA_SWITCH||style==PLAZA_SWITCH2?1:3,plazaAccent);
    plazaRound(32,588,112,53,13,plazaBg);plazaCenter(interuiregular18,88,622,plazaText,"B Back");
    if(selected){DrawTextTruncate(interuimedium30,174,616,plazaText,selected->name,780,"...");char meta[400];snprintf(meta,sizeof meta,"%s%s%s",selected->author,selected->version[0]?"  |  ":"",selected->version);DrawTextTruncate(interuiregular14,176,645,plazaText,meta,775,"...");if(selected->abi_revision<NRO_ABI_CURRENT_REVISION&&selected->type!=ENTRY_TYPE_FOLDER)DrawText(interuiregular14,914,645,MakeColor(190,72,48,255),"Compatibility warning");}
    plazaRound(1110,588,135,53,13,plazaAccent);plazaCenter(interuiregular18,1177,622,MakeColor(255,255,255,255),"A Open");
    int shape=style==PLAZA_SWITCH?4:style==PLAZA_SWITCH2?17:style==PLAZA_WII?18:12;
    plazaRound(32,651,176,38,shape,plazaCard);plazaCenter(interuiregular14,120,675,plazaText,"+ Folder (L3)");
    plazaRound(220,651,188,38,shape,plazaOrgGetReveal()?plazaAccent:plazaCard);plazaCenter(interuiregular14,314,675,plazaOrgGetReveal()?MakeColor(255,255,255,255):plazaText,plazaOrgGetReveal()?"Hide hidden (R3)":"Show hidden (R3)");
    plazaRound(420,651,230,38,shape,plazaCard);plazaCenter(interuiregular14,535,675,plazaText,"Hide / Unhide (ZL+R3)");
    DrawTextTruncate(interuiregular14,685,675,plazaText,m->dirname,555,"...");
    DrawText(interuiregular14,34,709,plazaText,"X Favourite  |  Y Netloader  |  Minus Themes  |  ZL/ZR Page  |  Plus Exit");
    if(menuPlazaSettings())plazaDrawSettings();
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
    if (menuPlazaSettings()) { plazaColors(); plazaDrawSettings(); }
#endif
    menuDrawMsgBox();
}
