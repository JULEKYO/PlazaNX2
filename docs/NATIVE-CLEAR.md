# Own-menu native background clear fusion
The experimental native-resolution GLES menu previously cleared the entire framebuffer, then always shaded a full-screen opaque background rectangle. On the existing own main-menu path, the exact 16:9 complete EGL surface is now eligible for one deferred clear. The very first full logical rectangle (0,0,1280,720, opaque color, zero radius) supplies the clear color and is not submitted as a quad. No lookahead palette assumptions: unexpected first rectangle, text, image, overlay, or no draws falls back to the original clear before rendering. Subsequent rectangles/images/text, foreground native resolution, hitboxes, animation, blend order and GPU batching are unchanged. Non-16:9 uses the original immediate clear to preserve the bars. Modal views, CPU renderer, offscreen lab and all external rendering paths are unchanged. The caller passes the actual complete EGL surface dimensions obtained at window creation, never a cropped region; other clients should use the existing ordinary begin API.

## Measured host evidence
`tests/test_native_clear.c` exercises the **production** `plz_gpu_begin_menu` API against the original `plz_gpu_begin`. It presents 72 exact full RGBA comparisons: six real menu styles × four actual-sized EGL pbuffers (1920×1080, 1280×720, 1280×960, 1920×900) × stock/custom palette, transparent wallpaper and custom grid/accessibility. Native aspect removes exactly one quad; non-16:9 removes none. An additional six tests verify unexpected first draws and empty frames, then explicitly assert that a later full-screen rect cannot be fused. No pixel differences, no extra pass, no resampling.

Five alternating paired rounds of 24 actual 1080p own-menu frames per path, warm-up and boundary glFinish only, Mesa software renderer. Times include CPU submission and host software rendering, not real GPU elapsed queries:
- Wii-inspired median 5.668→4.433ms (-21.8%).
- DS-inspired 4.912→4.024ms (-18.1%).
- 3DS-inspired 5.089→4.190ms (-17.7%).
- Wii U-inspired 5.319→3.802ms (-28.5%).
- Switch-inspired 3.844→2.681ms (-30.3%).
- Switch 2-inspired 3.421→2.309ms (-32.5%).
These are host workload measurements, not Switch 2 FPS guarantees. Physical stock-clock verification of device frame times, temperature and input remains necessary. The own-menu optimization is not an upscaler, interpolation, or modification of any other application.

GPU CI runs the exact-pixel checks with `--verify-only`; timing is deliberately not a CI assertion. Reproduce with Khronos EGL/GLES registry include paths and Mesa:

```sh
cc -std=c11 -O2 -Wall -Wextra -Werror -pedantic \
  -I"$GL_HEADERS" -I"$EGL_HEADERS" -Isrc/ui -Isrc/core \
  src/ui/gpu_paint.c src/ui/menu_view.c src/ui/home_toolbar.c \
  src/core/library.c tests/test_native_clear.c \
  -Wl,-l:libEGL.so.1 -Wl,-l:libGLESv2.so.2 -o /tmp/plz-native-clear
EGL_PLATFORM=surfaceless /tmp/plz-native-clear
```
