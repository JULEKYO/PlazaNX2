# Search rebuild CPU profile

Scope: host build of the R68 library/search implementation, using its actual
`plz_library_view_search` entrypoint and `plz_search_panel_paint` renderer.
This is search interaction CPU time, **not** startup, whole-frame time,
or verified Switch 2 FPS. No filesystem, system APIs, live devices or user
data are used in the benchmark.

The previous search rebuild checked identical path admission independently
for the automatic-folder classification and for the selected search filter.
When a query did not match the original app name, that same name was
matched a second time if it had no alternate display name. Both are unnecessary work.
The revised search path checks the *unchanged* admission policy once per
candidate, calculates platform only where an automatic folder can appear,
and performs an additional name match only for a genuinely distinct display
name pointer. Folder counts, hidden/favorite rules, protected/internal paths,
sorting, actual app identity, metadata and input semantics remain unchanged.
Ordinary home view also calculates each generated-folder platform once.

## Reproduction

```sh
make bench-search-rebuild
make build-host/test_search
./build-host/test_search
```

For baseline comparison, compile the same benchmark with the earlier
`src/app/library_view.c` from R68 (c0e22db71098ae5f7381b31e21129ba8a4ed19f5)
substituted; all other translation units and the fixture stay identical. Both
executables use `cc -O2 -std=c11 -pedantic -Wall -Wextra -Werror`. Repeat
baseline/candidate/candidate/baseline/baseline/candidate, using per-thread CPU
time to avoid conflating scheduled pauses with CPU work.

The workload covers 500 and 4,096 entries, all eight search filters, 12
queries (including empty, absent, original and aliased names, Polish accents,
decomposed Unicode and Japanese), mixed synthetic homebrew, installed and
inventory entries, user and automatic folders, hidden entries, favorites,
recent activity and protected emulator-core names. Each run has 1,152 search
rebuilds, 48 sampled complete 1920×1080 paints and six additional full paints
after typing and selecting via actual panel commands. No game is launched.

| Entries | R68 CPU ms/event (3 runs) | Revised CPU ms/event (3 runs) | Median reduction |
| --- | --- | --- | --- |
| 500 | 0.389 / 0.407 / 0.433 | 0.240 / 0.274 / 0.234 | 41.0% |
| 4096 | 3.965 / 4.309 / 4.357 | 2.374 / 2.684 / 1.745 | 44.9% |

All six runs produced matching checksums of the complete row indices, counts,
selected item and controller-selected identity, and sampled raster bytes.
500-entry rows/pixels: `2ed9d314b03debcf` / `329b36f602624939`.
4096-entry rows/pixels: `c5deddef132df777` / `0a2df9e5faf5d7db`.
Paint timing alone varied across runs; no GPU or raster acceleration claim is
made. The production change is exclusively reduced CPU query/rebuild work.

The extended focused search regression passed against both R68 and the revised
implementation: every filter excludes private, blocked and internal emulator
entries even when aliased, favorited, hidden or recorded as recent. Invalid
paths remain invalid, legitimate generic core-directory apps remain discoverable,
and both original Japanese names and Polish aliases resolve correctly.
