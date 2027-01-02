# Synthetic motion-compensated halfway-frame laboratory (D6)

**Not frame generation for Plaza or other games.** This is a separate original GLES 3 shader proof using two synthetic, independently rendered endpoint frames (RGBA8 color + exact visible object masks) and an explicitly known translation vector for one opaque rectangle. It has no system/game capture, external frame hook, compositor interception, motion-estimation, optical flow, general temporal runtime, gameplay input, system modification or overclock. It now includes only a bounded logical synthetic cadence presenter. It cannot infer motion or recover pixels hidden in both inputs. There is no claim of FSR, DLSS, universal framegen or higher displayed FPS. Leave the existing production renderer and scaler untouched.

## Method

- Scene shader renders two actual frames at positions p0 and p1, and independently produces the reference at halfway. The static background has checker/grid texture; the moving object has high-contrast color texture; optional stationary purple slab occludes it. The comparison shader cannot read the midpoint reference.
- Direct blend uses `(A+B)/2` at unchanged coordinates. Motion compensation samples both known projected foreground positions `p-d/2` and `p+d/2` when object masks agree. Static background/occluder is copied only from a directly visible endpoint. If projected masks disagree, or an occlusion/edge cannot be resolved from available pixels, the output copies original A at that pixel and paints a separate red fallback flag. Unknown, wrong, odd/fractional, out-of-range motion globally falls back to original A with every pixel red. Scene metadata validates that supplied vector exactly matches the generated two frames; it is not guessed from image contents.
- The synthetic proof accepts integer-even translation (exact half-pixel integer positions), one object, fixed opaque colors, static background and optional known stationary occluder. Rotation, scaling/deformation, noise, transparency, multiple moving objects, camera cuts, unknown masks, occlusion hidden in both frames and arbitrary real-world flow are not supported. The flag is not a generic occlusion detector or confidence estimate for external video. It detects only inconsistent available coverage under this synthetic model.
- Five targets (A/B/reference/blend/compensated), two RGBA8 attachments per target, bounded 160x90–1920x1080. At 1280x720 total color/mask attachment storage is 35.16 MiB (includes reference and diagnostic outputs). No per-frame CPU pixel copy except test readback. Test renders output grid via actual `glBlitFramebuffer`. Init fails if target allocations, framebuffer completeness, two draw buffers or shader link fail. This isolated app owns its GL context and state.

## Actual host results

Mesa llvmpipe 25.0.7 software driver, OpenGL ES 3.2, 1280×720. MAE = mean absolute difference per RGB channel, range 0–255, against separately rendered midpoint. All output alpha verified opaque. `dx/dy` pixels:

| Scene | Blend MAE | Compensated MAE | Changed output pixels | Fallback pixels | Error outside fallback |
|---|---:|---:|---:|---:|---:|
| Static | 0.00000 | 0.00000 | 0 | 0 | 0 |
| +320 / 0 | 5.90074 | **0.00000** | 0 | 0 | 0 |
| -180 / +96 | 5.98129 | **0.00000** | 0 | 0 | 0 |
| +320 / 0, slab | 4.88275 | **0.29731** | 2,528 | 15,264 | 0 |
| -640 / 0, edge crossing | 7.00420 | **4.67410** | 36,864 | 36,864 | 0 |

For the clean translated case, blend produces 82,944 wrong pixels; motion-compensated result is byte-identical to independently rendered reference. The slab/edge cases visibly leave unresolved missing geometry: fallbacks are not correct reconstructed content. No unflagged errors in these finite test cases, not a proof for arbitrary images. Invalid/unknown/odd/mismatched vector is byte-identical to original A; all pixels flagged.

Timing from `host-results.txt`: warmed 24 interpolation-only draws (input frames already rendered, no readback inside timed loop, explicit `glFinish()` after batch): simple blend **0.823 ms**, motion-compensated **3.628 ms** per draw. This is host software rendering, not GPU-only timer, device FPS, or end-to-end rendering cost. Motion compensation is over four times slower here; it does not improve frame rate. A real game needs native engine motion vectors, depth/visibility, previous and current frame integration, disocclusion logic, latency/queue management and device-specific budget validation. Do not integrate into production based on this proof.

`frame-interpolation-contact-sheet.png` shows actual rendered/read-back frames arranged and resized for visual comparison (not generated or composited substitute frames). Full-resolution reference, compensation and fallback-mask PNGs also provided. The user can visibly compare the double-image blend ghosting and flagged occlusion artifact. Actual input/reference/output PPMs are emitted by the test and can be re-created below.

## Reproduction

Install normal host EGL/GLES3 development headers/libraries or point the compiler at official Khronos registry headers. The lab test uses an EGL pbuffer, not native hardware, no network/capture:

```sh
cc -O2 -std=c11 -Wall -Wextra -Werror -pedantic \
  -Iextras/frame-interpolation-lab/src extras/frame-interpolation-lab/src/frame_interp_lab.c extras/frame-interpolation-lab/tests/test_frame_interp.c -lEGL -lGLESv2 -o /tmp/plz-frame-interp-test
EGL_PLATFORM=surfaceless /tmp/plz-frame-interp-test /tmp/plz-interp
python3 extras/frame-interpolation-lab/tests/contact_sheet.py /tmp/plz-interp
```

This lab ran using official registry include dirs and system shared library names `-Wl,-l:libEGL.so.1 -Wl,-l:libGLESv2.so.2`. Strict host actual GLES test and ASan/UBSan pass (LeakSanitizer disabled due ptrace environment). Standalone native adapter syntax-only checked against the existing recording declarations and actual SDK `nwindowSetDimensions` prototype. Native NRO **not built, linked, or executed** here.

## Optional native recipe, not automatic stock feature

The separate `Makefile.frame-interpolation-lab` uses official pinned libounce/OunceVK (existing SDK documented by Plaza), with actual GLES3 MRT/FBO operations only. Run only if target compilation/packaging is desired:

```sh
make -f Makefile.frame-interpolation-lab
```

Output `build/frame-interpolation-lab/PlazaNX2-Synthetic-Interpolation-Lab.nro`. Default is native/direct **1x** own synthetic scene on an actual 1280×720 EGL surface. A cycles 1x/2x/3x, B restores direct mode, X toggles stationary occluder, Y invalidates supplied vector, ZL switches the independent static comparison grid, + exits normally. If the EGL surface differs from 1280×720, live cadence is disabled and the HUD explicitly shows static-only mismatch. The six-panel grid still displays A, B, true halfway reference, blend, compensation, and red fallback mask. Native shader/FBO feature support and actual performance require physical test.

R66 optional continuous sequence: render A once, render each future B genuinely using the own scene shader; 2x draws one generated attempt at 1/2, 3x draws two at 1/3 and 2/3 using exact known integer motion. Present B and reuse it as next A. The future endpoint is required before generating, increasing scheduling/latency cost. Clean motion is exact relative to independent reference in the tested synthetic scenes; an unknown or mismatched vector returns original A with flagged mask, and occlusion can produce flagged wrong content. HUD explicitly identifies source draws, successful source presents and generated-attempt presents; timing is wall-clock completed present interval mean/worst/FPS including swap and HUD, not physical display refresh or GPU timer. Static grid is not a cadence measurement.

Strict host actual GLES sequence proof across four intervals: 1x/2x/3x each draws exactly five endpoints including initial A, then successful generated attempts 0/4/8 respectively. All clean fractions byte-match independent reference, unknown vector repeats A flagged. Actual native entry recorded 26 real EGL presents at 720p with all modes, and a mismatched 1080p fixture recorded 26 static-only presents with no cadence steps. Same limited motion model as above. Prior isolated 720p host timing measured direct intermediate render versus generation 2x 0.732→4.069ms, 3x 1.458→8.015ms per source interval (existing endpoints excluded; software renderer). Negative performance evidence, not genuine game FPS increase. No game files, external frames, capture, injection, system services or persistent writes. This standalone option does not alter production Plaza.
