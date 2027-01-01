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

Install only as a separate user-test NRO under an ordinary fresh SD `switch/` subdirectory; preserve working hbmenu.nro and loader. L/R cycles six styles; D-pad or stick navigates; ZL/ZR changes page; Y or MINUS opens virtual library tools; PLUS opens Settings, including Appearance, Updates, Refresh library and Exit launcher. In color editor Up/Down chooses slot, L/R channel, Left/Right changes RGB, X resets slot, A saves to Plaza's own config directory, B cancels. No config file is written merely on launch. Settings → Exit launcher returns normally. In the main view A requests a fresh recognized ordinary NRO via the documented loader ABI, when available, and only on explicit press. A successful request means the loader accepted a next path; session and graphics are freed before returning from main. It does not prove the downstream application launches or returns. NUP is display-only inventory and cannot be launched. Status/clock/battery not invented. Real icon extraction, complete menus/tools, touch, theme artwork, audio integration and actual performance remain outstanding.

## Tests

`tests/test_raster.c` compiled and passed on Linux with strict C11 warnings and ASan/UBSan. Real RGBA pixels for all six layouts have distinct hashes; aspect letterbox, stride padding, clipping outside logical viewport, rounded corner and alpha samples, long/invalid UTF-8 glyph handling and custom color editor are tested. 1920x1080 host rendering also verified. Run with an output directory argument to save six genuine PPM pixel previews.

`python3 tests/test_native_graphics.py` compiles the actual clean session, graphics adapter, appearance editor, launcher and raster against recording stubs for platform APIs only. Tests verify graphics initialization/failure cleanup, matched begin/end and unchanged stride padding, color cancel/save, fresh NRO request and orderly cleanup, and unchanged synthetic SD file. These are control-flow tests, not libounce compilation, emulator or console evidence.

No native compiler or actual GPU/display/loader was available in the work environment. Native libounce compile and physical launch/render/5× exit/reentry/attached application return all remain unverified. A hardware issue should be reported, not bypassed by modifying system software.

R11 adds the controller-driven category filter cycle (B), folder entry (A), and explicit favourite changes (X), written through the existing guarded library config. A recording-stub test verifies the actual persisted favourite flag. Game inventory is never sent to the NRO loader. The raster labels stay in designated bands.
