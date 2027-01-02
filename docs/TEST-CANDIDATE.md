# Current test candidate (2027-01-02)

**A diagnostic, not V1.0 release.** Hardware verification remains open. Test as a separate launcher and keep the original launcher and game saves intact. No system changes, update installation, network services or valuable game-save launches are needed for this test.

## Verified artifacts

| Candidate | SHA-256 of downloaded ZIP |
|---|---|
| [R70 clean SD-ready CPU](https://github.com/JULEKYO/PlazaNX2/actions/runs/53291491192/artifacts/18463576200) | `a6d653a64e888d366a0bb016c490c33ef7f0358bac9a1ec3288ea95e8d57674a` |
| [R70 optional CPU/GPU diagnostics](https://github.com/JULEKYO/PlazaNX2/actions/runs/53291491225/artifacts/18463945807) | `dbe4eabaff4fe32af0a903320c4fb811a9415f61f5ad63acbcff046119c06f84` |

GitHub Actions retains these artifacts for one day; a GitHub login may be required to download them. See the [CPU workflow](https://github.com/JULEKYO/PlazaNX2/actions/runs/53291491192) and [GPU workflow](https://github.com/JULEKYO/PlazaNX2/actions/runs/53291491225) for exact source and logs. Both archives correspond to `4fdef356b9606277fa366042941dcc1324917016` and were independently checked against commit, checksum, archive integrity and native executable manifests. Their CPU NRO bytes are identical (SHA-256 `1d5735e1b52f20a7b1900925002bc054149c77ffd1824dafd138bdeeb5bc46eb`). This is **compilation and package verification, not execution on a console**.

## First test: clean launcher

1. Back up your existing SD data and preserve the original launcher. Extract the clean ZIP and copy only `switch/Plaza-NX2/` to the corresponding directory on the SD card, backing up any files with matching names before replacing them. Do not copy over configuration or save files. The archive contains neither.
2. Open Plaza-NX2 as an ordinary separate application in your existing environment. If it crashes, stop and record the screen/error. No changes to the root launcher are required.
3. At stock clocks, check the following. Record **PASS**, **FAIL** or **NOT RUN**:

| Check | Result |
|---|---|
| First start and second cached start, library visible while background indexing continues | |
| All six styles, including DS with more than four entries; L/R navigation and visible page indicators | |
| D-pad reaches toolbar and settings; B goes back rather than unexpectedly exiting | |
| Search, folders on Home, favourites, manual tile movement and persistence after restart | |
| Long names, Japanese text, missing/corrupt artwork, targeted icon reload | |
| Large text, high contrast, custom theme preview and settings persistence | |
| Background music and effects without gaps during menu switching | |
| Long browsing with no recurring freezes or noticeable temperature increase | |
| Theme Studio: your own local wallpaper preview, Cancel, Apply and restart | |
| Emulator Collection: pin two categories, restart, unpin one (no game launch required) | |
| Music and Steam Library: official sign-in page QR and Back; account linking not implemented | |
| System Monitor: explicit anonymous performance report export | |

## Optional controlled rendering comparison

Only after the ordinary launcher is stable, extract the **two benchmark app folders** from the optional diagnostic archive: `switch/Plaza-NX2-CPU-Benchmark-Lab/` and `switch/Plaza-NX2-GPU-lab/`. Do not install the other diagnostic components for this test. Each benchmark uses the same fictional 500-entry fixture, six layouts and 720 measured frame intervals, without a real SD library scan. At the same screen mode and stock clocks, start with A and wait for the results; B cancels. Photograph or record the result screen. See [benchmark methodology](LAB-BENCHMARK.md).

These are present-return interval measurements from two controlled renderers. They do not measure other games, prove hardware scanout rate, or replace a normal launcher performance test.

| Result | CPU serial | GPU lab |
|---|---:|---:|
| Mean FPS | | |
| 1% low FPS | | |
| p95 interval (ms) | | |
| p99 interval (ms) | | |
| Screen mode and resolution | | |

For real Plaza navigation performance, enable the developer overlay and separately measure idle, style/tab switching, scrolling, and folders/search using [hardware acceptance](HARDWARE-ACCEPTANCE.md). Report mean FPS, frame-time percentiles, CPU per core and temperature when available; the target is stable 60 FPS without overclocking. Unavailable sensor values should remain N/A. Do not share paths, game saves, personal IDs or sensitive console data.

## Evidence available today

- [Six styles (actual desktop rendering)](media/r52-six-styles-first-page.jpg)
- [Local theme validation and accessibility (desktop)](media/r54-themes-validation.jpg)
- [CPU benchmark screenshot](HOST-BENCHMARK-CPU.png) / [GLES benchmark screenshot](HOST-BENCHMARK-GPU.png): actual host-rendered result screens, **not console performance**.
- R70: 338 recorded host UI lifecycles and 242 actual Mesa GLES lifecycles passed. Both native CPU and GPU workflows passed. Physical operation remains untested.
