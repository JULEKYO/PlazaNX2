# Preview artwork

The menu contact sheet is a host-rendered image of the actual C layout and
RGBA software renderer. Sample entries are fictional, and the icons are
original monograms rather than extracted application artwork. It is not a
Switch 2 screenshot and does not demonstrate device performance.

To render the six individual surfaces:

```sh
mkdir -p preview
cc -std=c11 -O2 -Isrc/ui src/ui/menu_view.c src/ui/raster.c \
  tools/render_raster_preview.c -o preview/render_raster
./preview/render_raster preview
```

The six PPM outputs may be combined into a contact sheet.

The R38 settings contact sheet is captured directly from the native host
recording harness. It shows synthetic applications only, including its
live layout preview and scoped reset dialog. To reproduce the source
captures (the test creates temporary fixtures):

```sh
mkdir -p preview
PLZ_PREVIEW_DIR="$PWD/preview" python3 tests/test_native_graphics.py
```

[Settings contact sheet](r38-settings-preview.jpg)


## R41

The [six-style contact sheet](r41-six-styles.jpg) shows the actual current C
software renderer with 500 fictional entries and the default customizable
toolbar; it is not a hardware screenshot. Reproduce the individual surfaces:

```sh
mkdir -p preview
cc -std=c11 -O2 -Isrc/ui -Isrc/core src/ui/menu_view.c src/ui/raster.c \
  src/ui/home_toolbar.c src/core/library.c tools/render_r36_preview.c \
  -o preview/render_r41
./preview/render_r41 preview
```

## R43 optional library and Store

[Source-rendered Store and Emulator screens](r43-store-emulators.jpg) are
host captures from the tested original module renderers. The catalog capture
uses the official public HPAK index; the local package and ROMs are synthetic
test fixtures, not a downloaded commercial game library. These previews are
not device screenshots.

## R44

[Six styles](r44-six-styles.jpg) and [large text/contrast QA](r44-visual-qa.jpg) are actual host C render outputs. Test libraries contain fictional data, not commercial artwork. [Spatial scaling lab](r44-spatial-scale-lab.jpg) is a separate synthetic GLES experiment, not a feature of the launcher.

## R50 background operations
[Progress strip contact sheet](r50-progress-strip.png) captures actual host C
raster output across six styles, normal and maximum accessibility. Counts are
synthetic fixture values, not the user's console or SD contents.

## R52 representative first page
[All six styles, normal and large-text](r52-six-styles-first-page.jpg) are
actual host C raster outputs using explicitly fictional demo titles.
Missing artwork uses original category marks, not fabricated game covers;
provided real art remains unchanged. This is a host screenshot, not a
photograph of physical Switch 2.

## R54 theme validation
[Actual Themes settings captures](r54-themes-validation.jpg) show six
styles, normal and high-contrast large text, valid synthetic local PNG and
corrupt-reload fallback. These are host raster/recording captures, not
physical screenshots or actual user themes.
