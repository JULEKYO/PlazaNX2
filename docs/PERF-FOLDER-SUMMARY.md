# Home folder summary projection CPU profile

The native Home painter lazily builds each visible folder's count and preview
when a new library/view projection invalidates cached summaries. The R71
summary implementation checked protected/internal path admission on **every**
entry, even if the entry was not a member of that folder. Each folder repeats
this work. Check the existing cheap membership predicate first; run the
**unchanged** admission predicate on every possible member. Hidden counts,
preview limit/order, favorite ordering, platform classification and selection
remain unchanged. No filesystem, cache, launch, or save behavior is changed.

## Host reproduction

```sh
make bench-folder-summary
make build-host/test_virtual_folders
./build-host/test_virtual_folders
```

The benchmark uses 500 or 4096 synthetic metadata-only entries and 15 logical
collections (12 user folders and three auto game categories) with mixed
installed titles, NUP inventory, homebrew, blocked archive paths and internal
emulator components. Folders and entries have deterministic identities,
hidden and favorite flags. No files are read or created. Each run traverses
all six actual native menu layouts, rendering sample full 1920×1080 pages with
the real menu and folder decoration primitives, using deterministic synthetic
color swatches as preview artwork. 1200 summary calls are measured per size;
paint time is excluded. No artwork is downloaded.

Baseline is the R71 `src/core/library.c` compiled with the same benchmark
and all other translation units identical. Both use `cc -O2 -std=c11
-pedantic -Wall -Wextra -Werror`. Run baseline/candidate/candidate/baseline/
baseline/candidate, timed using the current thread CPU clock.

| Entries | R71 ms/summary (3 runs) | Optimized ms/summary (3 runs) | Median reduction |
| --- | --- | --- | --- |
| 500 | 0.167 / 0.150 / 0.143 | 0.009 / 0.009 / 0.009 | 94.0% |
| 4096 | 1.441 / 1.232 / 1.234 | 0.081 / 0.089 / 0.073 | 93.4% |

All six runs produced identical summary count/preview identity and sampled
raster digests: 500 entries `08c2b2d501b4bc6b` /`7a433814c0d860a4`;
4096 entries `adb713a75db04ef7` /`004c5c2e8c04451e`.
The focused regression covers legacy/direct folder assignment of protected
archive and internal emulator core entries; neither may appear in visible,
hidden or preview counts even if favorited or hidden. Actual existing
ordinary visible/hidden/move/order/persistence behavior stays tested.

These are CPU timings of rebuilding one visible folder summary, not total
Home-frame CPU/GPU timings, startup, SD scan speed or measured Switch 2 FPS.
Already cached unchanged summaries do not pay this work per frame.
