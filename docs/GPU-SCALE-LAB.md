# Experimental cooperative Plaza UI scaling — isolated lab

This prototype scales **only Plaza's own synthetic UI**, not external homebrew, retail games, GameMaker runtime frames, streaming clients or other processes. The normal renderer and public default remain native resolution. No FSR/DLSS/XeSS/NIS claim, no frame generation, no new privileged API, no clocks or system settings, and no user assets/network/SD writes.

## Implementation

`src/ui/gpu_scale.h/.c` is a scoped GLES3 color FBO and a full-screen triangle composite. The native/default path is an exact bypass — no offscreen texture, shader dispatch, framebuffer query or resampling on unchanged native frames. Quality requests 85% linear internal resolution and Travel 70%; both preserve exact 16:9 integer multiples and clamp to at least 960×540 when output permits. Below that limit they fall back to native with an explicit status. Example 1920×1080 output: native 1920×1080, Quality 1632×918, Travel 1344×756. At 1280×720 output: Quality 1088×612, Travel 960×540 (75%, not the requested 70%). Native uses the existing painter's aspect logic; scaled content is rendered only to the 16:9 FBO, composited into the same active viewport and cleared letterbox/pillarbox as before. Pointer logic remains based on actual output size; no coordinate changes. The caller must pass the actual bound output framebuffer dimensions.

Texture is RGBA8, linear filtering, clamp-to-edge. Resize only at a mode/output change; release the color attachment when returning to native. Allocation/completeness failures revert to native, not a black UI. No readback, waits or synchronization in the scaling module's production draw path. A separate native mode still performs ordinary existing rendering and presentation. The fragment program implements original spatial bilinear sampling with optional local contrast sharpening `c + k*(c-neighbor_mean)`, bounded by sampled neighborhood extrema and preserving alpha. It does not reconstruct temporal detail or generate frames. `plz_gpu_scale_begin`/`finish` own temporary renderer state on the same GLES thread, restore the caller draw/read framebuffer bindings on finish, and expect the next painter's usual state setup. Do not try to attach to another process.

## Standalone opt-in mode, not the regular Plaza menu

`src/platform/gpu_scale_lab_switch2.c` is a separate synthetic test app. It defaults to native, uses A to cycle Native / Quality / Travel / exact 720p→1080p / 1080p→1440p / 1080p→2160p, B restores native, X changes local sharpening (0/25/50%), ZL/ZR switch the six stock styles, L/R page, + exits normally. It shows requested profile, actual active and output dimensions, explicit native fallback and measured synthetic UI presentation intervals, rendered presents and generated=0. Exact profile activates only if the actual EGL surface exactly matches the specified output and the source allocation is supported. It never substitutes a differently sized output. The app still requests its existing own 1080p/720p window, not a physical display mode. 1440p/2160p are consequently unavailable unless the actual app surface already reports those exact sizes. No persistent preferences or library/game access. `Makefile.gpu-scale-lab` builds a separate `PlazaNX2-GPU-scale-lab.nro` using existing official libounce/OunceVK SDK requirements. **Native device NRO compilation and physical Switch 2 execution not performed in this lab**; no production setting was integrated. Do not ship it as a guaranteed performance fix.

## Verified host evidence

Real EGL/GLES pbuffer, Mesa OpenGL ES 3.2 / llvmpipe LLVM 19.1.7 software renderer. Compiled and executed with strict warnings and ASan/UBSan (driver leak reporting disabled). Tests exercise the actual existing six-style GPU painter and current customizable default toolbar with synthetic fixtures only. Native bypass is byte-identical to direct rendering; non-16:9 viewport and pristine bars, same-size native fallback, distinct caller-owned draw/read framebuffer restoration, all six layouts, no GPU painter drops/error. High-contrast synthetic text at 1280×720:

| Preset | 18px glyph mask IoU / ink ratio | 24px IoU / ink ratio | 32px IoU / ink ratio |
| --- | --- | --- | --- |
| Quality | 0.759 / 0.968 | 0.867 / 0.953 | 0.913 / 0.971 |
| Travel | 0.694 / 1.008 | 0.865 / 0.984 | 0.911 / 0.972 |

Text has visible degradation in reduced modes, especially 18px; this is a bounded contrast/shape comparison against native pixels, not OCR or human-on-hardware validation. Screenshots are actual host-rendered synthetic frames, not generated concept art. Native is visibly sharper. The proof deliberately **does not recommend scaling the UI for performance** on the basis of software-renderer results.

Latest 12-frame warmed host benchmark (synthetic Switch 2-style menu, same renderer/state, synchronized only for the test with `glFinish`, no readbacks in measured loop):

| Preset | Internal / output | Linear scale | Additional RGBA color attachment | Host wall time/frame |
| --- | --- | --- | --- | --- |
| Native | 1920×1080 / 1920×1080 | 100% | 0 MiB | 4.068 ms |
| Quality | 1632×918 / 1920×1080 | 85% | 5.72 MiB | 12.209 ms |
| Travel | 1344×756 / 1920×1080 | 70% | 3.88 MiB | 11.824 ms |

The extra FBO and composite are slower on this host. Physical GPU cost, battery impact and performance have **not** been measured. Hardware A/B is required, with same scene, actual display refresh, cold/warm artwork, input latency, p95/p99 frame time and comparable power measurement. Do not enable reduced mode by default: if actual device does not improve frame pacing without losing text clarity, keep this experimental NRO only.

## Reproduction

Use existing Khronos GLES/EGL headers, Mesa runtime libraries and the repository's native recording declaration headers. For host proof, set `GL_HEADERS` and `EGL_HEADERS` to the respective Khronos registry `api/` directories and run from repository root:

```sh
cc -std=c11 -O2 -Wall -Wextra -Werror -pedantic \
  -I"$GL_HEADERS" -I"$EGL_HEADERS" -Isrc/ui -Isrc/core \
  src/ui/gpu_scale.c src/ui/gpu_paint.c src/ui/menu_view.c src/ui/home_toolbar.c \
  src/core/library.c tests/test_gpu_scale.c \
  -Wl,-l:libEGL.so.1 -Wl,-l:libGLESv2.so.2 -o /tmp/plz-scale-test
EGL_PLATFORM=surfaceless /tmp/plz-scale-test
```

Optional output prefix argument saves three actual synthetic PPM previews. The standalone app entry was additionally compiled and run against the same real host EGL/GLES pbuffer using recorded native SDK calls and a wrapper that replaces the window with the pbuffer: A/A/B/X selects the real FBO modes, 10 presentations, 4 native, 3 quality, 3 travel. This verifies actual entry code in a host harness, not the console.

On an authorized official ounce-devkit environment, the standalone NRO recipe is `make -f Makefile.gpu-scale-lab`. Keep separate from ordinary Plaza and HBMenu. Test NRO only, no game runtime or proprietary scaler.


## R66 exact output profile evidence
The existing standalone native entry was compiled against ordinary host recording declarations and exercised with four actual Mesa GLES pbuffer sizes (1280×720, 1920×1080, 2560×1440, 3840×2160). The controller cycled every profile and returned to Native; 10 real presents each. At 720p every exact request correctly fell back. At each other output, only its matching pair activated. The direct exact-pair test verified marker pixels, glyph masks, actual FBO sizes and no size substitution. 720p→1080p glyph IoU .897, 1080p→1440p .948, 1080p→2160p .945 versus native text; the output is **not** pixel-identical and some detail is lost. Actual Mesa host medians for complete own-menu draw, no readback inside timing, were 3.286→18.851ms, 6.226→33.144ms, 12.713→60.247ms respectively (native→scale+composite). Higher cost and reduced detail on software GLES are **negative** results, not a performance improvement. No production setting is enabled and no hardware output support is established. Use the independent native diagnostic NRO only to validate the actual reported surface and presentation timings on the console at stock clocks.
