# Clean rewrite graphics smoke

This is a distinct, separate test NRO. It is not a root HBMenu replacement or an assertion of finished visual parity. The six menu styles are the new original `menu_view.c` drawing routines, rendered through an independent software RGBA8 raster. The actual native adapter uses the approved portable scanner, library, appearance editor and ordinary NRO-only launch request. It does not launch NUP files or invoke any unverified backend. Visual buttons in style layouts are artwork until corresponding controls are actually implemented; the letterboxed diagnostic bars state what really works.

## Rendering

- `src/ui/raster.c` consumes the actual `PlzPaint` rectangle/text callbacks with borrowed, stride-aware RGBA8 memory, integer rounded masks, aspect-preserving viewport, clipped per-panel text, measured truncation with ellipses and bilinear anti-aliased glyph sampling. It does not touch padding, own swapchain memory, or output a mock image.
- Compact `src/ui/plaza_font.inc` alpha masks derive from the installed licensed DejaVu Sans 2.37, SHA256 `57f73e11f51999432bf7ab22ce55b6f945d5eca1bf824404cfa9ec2e3718c84e`. `tools/generate_plaza_font.py` reproduces the subset with Pillow, including ASCII, Polish diacritics and bullet. Unsupported characters fall back to ?, and no proprietary Nintendo font or graphics are copied. The font license in `licenses/DEJAVU-FONT.txt` must accompany any distributed graphics artifact.
- The [reviewed libounce 20261127 framebuffer API](https://github.com/ouncebrew/libounce/blob/20261127/nx/include/switch/display/framebuffer.h) explicitly supports Switch 2 linear shadow buffers. The adapter opens the default window, creates a double RGBA8 framebuffer, requires linear mode, checks a real returned buffer/stride, pairs each successful begin with end and closes after freeing application state. No forced process exit or unverified graphics calls. This is a conservative software raster at 1280x720, with 1920x1080 host pixel validation. Do not promise 60 FPS or native display quality until real hardware profiling.

## Build and controls

Use the real pinned libounce toolchain described in SWITCH2-SMOKE.md:

```sh
make -f Makefile.graphics-switch2
sha256sum build/switch2-graphics/PlazaNX2-graphics-smoke.nro
```

Install only as a separate user-test NRO under an ordinary fresh SD `switch/` subdirectory; preserve working hbmenu.nro and loader. L/R navigates pages or scrolls; D-pad or stick navigates; MINUS searches; Y opens contextual tools; PLUS opens centralized Settings. Change style through Settings > Appearance. Settings > Advanced includes diagnostics and exit; Storage offers the read-only browser. On Home, open contextual Home arrangement to select automatic, manual or hybrid layout, then edit positions, undo or reset. Missing or unverified required game cards block a known physical-only launch and show Retry/Cancel inside Plaza; Retry rechecks, and Open requests the launch separately. Known physical identity is retained without modifying games or saves. A successful OS or ordinary NRO launch request does not prove that the downstream application runs. NUP remains read-only inventory unless a supported route is verified. Physical console acceptance is required for rendering, input, card detection, audio and game discovery.
