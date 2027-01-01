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
