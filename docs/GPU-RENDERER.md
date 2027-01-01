# Experimental GPU renderer

Plaza has a separate, optional GLES3 renderer through the official OunceVK/EGL package. The stable software NRO remains available. The experimental renderer opens the default native window directly through EGL and does not create a software framebuffer or upload a CPU-rendered full frame. It reuses the launcher drawing callbacks and layout geometry, caches immutable image textures with explicit lifetime notifications, uses bounded glyph atlas pages (Japanese and Latin), and maintains draw order and rounded clipping.

The host pixel tests use real Mesa EGL (software/llvmpipe on the cloud PC); they are not Switch 2 GPU measurements. They exercise six actual menu layouts, texture orientation/blending, mutable-source invalidation, bounds, and the 7,029-glyph Japanese table with bounded atlas eviction and upload caps. Native compilation and actual `GL_RENDERER`, FPS, per-core utilization, thermal readings, and correct behavior through style changes require physical device verification.

Build using the reviewed official ounce-devkit checkout and the signed, version-verified OunceVK package:

```sh
make -f Makefile.gpu-lab
make -f Makefile.graphics-switch2 PLZ_GPU_RENDERER=1
```

The first executable is an isolated synthetic GPU lab. The second runs the full launcher with the experimental GPU renderer; the ordinary software target is unchanged. Install as separate NROs, never as the current root `hbmenu.nro`. If EGL initialization or rendering fails, leave the original launcher in place and use the software test executable. No system, clock, fan or game-save changes are needed. Do not compare overclocked and stock results as if they were equivalent. Use stock clocks and record actual device FPS, per-core utilization and temperatures during several style switches and ordinary library navigation.

The optional diagnostic workflow checks the exact official packages, includes the package and pinned-source license notices, and retains short-lived test artifacts. It does not publish a release or claim public distribution compliance beyond the included notices. Relevant upstream source: https://github.com/ouncebrew/ouncevk/tree/97d70925dcd8ccab07f308e9dfd0ee5812e4a01c
