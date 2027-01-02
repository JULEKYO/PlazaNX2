# ROM Collection view rebuild profile

The R69 ROM browsing view made two complete traversals of the same committed
catalog per query/refresh: one for category counts and one for the filtered
projection. Both called the same stable-ID preference lookup for every item.
These lookups validate a 64-character hexadecimal identity and then query the
existing preference hash table. The revised view commits the same two independent
outputs in one traversal. It does not change validation, scan scope, catalog
membership, sorting, preference storage, grid/list layout or launch code.

## Host reproduction

```sh
make bench-rom-rebuild
make build-host/test_rom_view
./build-host/test_rom_view
```

For baseline comparison, compile the same benchmark with the unchanged R69
`src/ui/rom_view.c` translation unit in place of its revised version. Use
`cc -O2 -std=c11 -pedantic -Wall -Wextra -Werror` for both. Run baseline,
candidate, candidate, baseline, baseline, candidate and measure only current
thread CPU time spent rebuilding the view.

The benchmark supplies 500 and 4,096 metadata-only entries through host linker
wrappers for the catalog count/row/stat accessors. No ROM file, BIOS, emulator
or loader is present or accessed. Stable IDs are generated as SHA-256 hashes of
synthetic paths, using normal distribution rather than artificial collisions.
All preferences use the actual in-memory production preference API. Entries
cover recognized and unidentified/malformed statuses, several consoles,
favorites and pins. Each run exercises All, Favorites, Pinned and remembered
NES categories, eight case-insensitive queries including Japanese text,
no-result cases, controller page navigation, grid/list modes and stable-ID
rebinds. It performs 1,152 timed events, follows all projected row identities
using actual controller commands, and samples 72 actual 1920×1080 paints in
all six styles. Paints and row digest traversal are excluded from rebuild time.

| Entries | R69 ms/event (3 runs) | Combined traversal ms/event (3 runs) | Median reduction |
| --- | --- | --- | --- |
| 500 | 0.244 / 0.202 / 0.225 | 0.132 / 0.128 / 0.119 | 43.1% |
| 4096 | 1.943 / 1.814 / 1.810 | 1.308 / 1.021 / 1.064 | 41.3% |

Per 1,152 measured events, preference lookups and catalog row accesses each
fell from 1,152,000 to 576,000 (500 entries) and from 9,437,184 to 4,718,592
(4096 entries), **exactly half**. Every run had identical complete row,
selection, layout state and raster checksums:
- 500 entries: rows `62cdd21d8db6e35d`, raster `3124ec50606c3870`.
- 4096 entries: rows `e5fc931a4352a42b`, raster `e10af16db3acf855`.

The focused test extends the existing real synthetic-header scanner fixture:
a preference snapshot replacement must update category counts, favorite
order and pinned membership while retaining the selected stable identity.
No launch is performed. The scan admission/fresh verification/loader paths
are untouched.

These are real host search/rebind CPU timings, **not** measured SD scan speed,
menu FPS or verified Switch 2 hardware performance.
