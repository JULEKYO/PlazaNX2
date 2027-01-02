# Synthetic renderer benchmark (Phase F)

**Optional test only; never runs automatically and never reads the user's library.** This adds an explicit benchmark to the existing independent GPU lab and a separate serial CPU comparison NRO. No default Plaza renderer/settings change, file access, network, game/ROM paths, system tweaks, clock changes, capture, or overclock. Existing 24-entry interactive GPU lab behavior remains available.

## Controls and reproducibility

- Open `PlazaNX2-GPU-lab` (separate lab NRO). Existing D-pad/L/R selection and ZL/ZR styles still work. A starts the benchmark. The synthetic fixture is allocated/registered only on explicit start; allocation/registration failure shows unavailable and B returns to interactive mode without invalidating the old lab. A can retry. Artwork is kept immutable while the GPU cache is alive.
- While running, B cancels and discards all partial scores; + exits normally. On results, B returns to original interactive mode, A begins a fresh run. The separate CPU serial lab starts on an idle notice, same A/B/+ controls. There is deliberately no automatically saved CSV/log or screenshot. User can take a normal screen photo if desired.
- Both use the same `lab_benchmark.c` original in-memory fixture, with 500 unique fictional labels, 24 reusable synthetic 64×64 textures, one synthetic 640×360 wallpaper, occasional fictional folders/favourites, production stock layout and toolbar painters for all six styles. Only visible tiles render; 500 indexed results is not 500 simultaneous textures or a real SD scan. No actual user titles, photos, sensor data or network data.
- Six styles in fixed order Wii, DS, 3DS, Wii U, Switch, Switch 2. Repeat a fixed 120-frame sequence twice per style: 120 warm-up frames, 120 measured frames. The selection advances through fixed anchors `[0,17,53,127,249,499,498,300,72,5,220,0]`, with three local steps inside each 10-frame block. All styles reach index 499. Warm-up exercises the same pages before measurement; 1,440 frames total, 720 measured intervals. No artificial delays or forced game settings, no timing until the actual successful present returns. User input apart from cancel/exit is ignored during the fixed sequence.
- Native GPU calls `eglSwapInterval(1)` and times successive successful `eglSwapBuffers` returns, including intervening layout/paint/input/present work. Native CPU uses actual RGBA8 framebuffer begin/end and times successive `framebufferEnd` returns (void API; no fabricated status). The CPU proof deliberately uses serial raster, no worker or affinity modifications. These are **present-return intervals**, not verified physical scanout, not GPU-only timing, and not external-game FPS. Resolution shown is actual EGL surface size on GPU, chosen successfully created framebuffer size on CPU; prefer 1920x1080 with 1280x720 fallback. Compare only same console conditions/sizes. Actual physical results remain pending.
- Exact nanosecond interval collection, fixed-size style arrays. Nearest-rank p50/p95/p99: sorted `ceil(n*p)` with p=0.5/0.95/0.99; mean FPS from total interval time; 1% low FPS reciprocal mean of slowest ceil(1%*n) intervals. Counts exceed exact 1/60s and 1/30s thresholds (integer nanosecond values 16,666,667 and 33,333,334 onward respectively). Nonmonotonic/zero or measured >10s sample invalidates the run instead of silently dropping a stall; report unavailable, no score. Warm-up excluded. Results shown only after all 720 samples, per-style 120 and aggregate 720, with display-rounded FPS and milliseconds. No arbitrary estimated score or fake data.

## Build the two optional diagnostics

Use the project's existing official pinned Switch 2 libounce/OunceVK SDK. The GPU lab retains the existing target/output; the CPU proof has its own new target and no EGL dependency.

```sh
make -f Makefile.gpu-lab
make -f Makefile.cpu-benchmark-lab
```

Outputs `build/gpu-lab/PlazaNX2-GPU-lab.nro` and `build/cpu-benchmark-lab/PlazaNX2-CPU-Serial-Benchmark-Lab.nro`. Neither replaces hbmenu or normal Plaza. Use separate optional `/switch/` app folders if and when valid native build artifacts exist. The new target and revised GPU lab are not native-compiled/linked or physically tested here; both actual native entry points compile and run with host recording adapters. Do not equate this evidence with device verification.

## Host evidence

`tests/test_lab_benchmark.c` strict C11 runs actual stock menu painters and synthetic benchmark logic in a Mesa EGL pbuffer + serial memory raster. It checks exact known percentile/1%-low/threshold values, full 720 measured sample state, warm-up exclusion, cancel/invalid paths, and distinct actual first/last page pixels for six styles on both renderers, then runs the full 1,440 frames per renderer. Actual host logs and result screenshots: `HOST-BENCHMARK-RESULTS.txt`, `HOST-BENCHMARK-CPU.png`, `HOST-BENCHMARK-GPU.png`. Host CPU memory has no display/present swap, while Mesa llvmpipe is software GLES pbuffer with explicit `glFinish`; their throughput is **not comparable physical GPU or console FPS**. These images are the actual renderer result screens, not mockups. Host-run timings vary due to scheduling.

Host commands (normal host EGL/GLES3 development headers or Khronos registry includes; actual lab used `-I/tmp/plz-gl-registry/api -I/tmp/plz-egl-registry/api -Wl,-l:libEGL.so.1 -Wl,-l:libGLESv2.so.2`):

```sh
cc -D_POSIX_C_SOURCE=200809L -O2 -std=c11 -Wall -Wextra -Werror -pedantic \
 -Isrc/ui -Isrc/core src/ui/lab_benchmark.c src/ui/gpu_paint.c src/ui/raster.c \
 src/ui/menu_view.c src/ui/home_toolbar.c src/core/library.c tests/test_lab_benchmark.c \
 -lEGL -lGLESv2 -lm -o /tmp/plz-r54-bench
EGL_PLATFORM=surfaceless /tmp/plz-r54-bench /tmp/plz-r54-benchmark
```

ASan/UBSan with `--limited` runs full exact math/state and a bounded real scene subset across both backends/six styles; its synthetic clock deliberately produces no benchmark score/output files. Leak detection disabled due host environment ptrace restriction. Both strict and sanitizer pass. `tests/test_lab_benchmark_native.c` records actual GPU and CPU application entry points: interactive/idle → A start → B cancel (no score) → B return → A restart → + normal exit, nine real host presentations each. GPU fixture-failure first start returns unavailable then can retry; no automatic fixture creation. Native graphics/HID are recording-only; actual target linker/ABI and console performance remain unknown. No user files or real network used in test application.
