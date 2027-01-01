# Time Capsule: curated offline history

A self-contained, read-only archive of dated Switch 2 homebrew project milestones. This is a curated snapshot as of 2027-01-01 UTC, not a complete history or installation guide. It makes no claim that a described homebrew release works on every console or firmware. Release notes are provider-reported facts; Plaza source commits are code milestones, not hardware acceptance or published releases.

The module embeds original short factual summaries and public primary-source citations. It contains no third-party screenshots, copyrighted prose, music, firmware, game data, keys, saves, exploit payloads or binaries. There is no network, clock, filesystem or service access in the archive or its UI. Citation URLs are displayed in full, not opened automatically. No user or account information is needed.

## Dated source records

Dates and times below are **UTC publication timestamps** displayed in the original upstream GitHub release HTML `relative-time datetime` property, not inferred from tag names. For the four Plaza rows, the UTC time is the public GitHub commit record retrieved directly from the repository. The archive was cross-checked against the linked maintainer release descriptions and public commit metadata.

| UTC timestamp | Record | Primary source |
|---|---|---|
| 2026-10-28 04:56:03 | Seedsow Lua Editor 0.1.3 | [Maintainer release](https://github.com/DialingSpoon527/seedsow-lua-editor/releases/tag/v0.1.3) |
| 2026-11-02 04:02:11 | Artemis Launcher v1 | [Alula release](https://github.com/alula/switch-artemis-launcher/releases/tag/v1) |
| 2026-11-05 03:27:22 | Artemis Launcher v2 | [Alula release](https://github.com/alula/switch-artemis-launcher/releases/tag/v2) |
| 2026-11-13 23:58:11 | kaiHEN 20261114c | [Upstream release](https://github.com/ouncebrew/kaihen/releases/tag/20261114c) |
| 2026-11-17 04:29:46 | kaiHEN developer package | [Upstream release](https://github.com/ouncebrew/kaihen/releases/tag/20261117.1) |
| 2026-11-19 10:24:14 | Toronja 0.9.37 | [Port release](https://github.com/Olmectron/toronja/releases/tag/v0.9.37) |
| 2026-11-24 19:44:27 | OunceVK shared libraries | [Upstream release](https://github.com/ouncebrew/ouncevk/releases/tag/20261123.1) |
| 2026-11-28 16:59:42 | kaiHEN 20261128 | [Upstream release](https://github.com/ouncebrew/kaihen/releases/tag/20261128) |
| 2026-12-04 05:42:30 | RetroArch-S2 0.5.4 | [Switch 2 port release](https://github.com/NerdsMcGee/retroarch-s2/releases/tag/switch2-v0.5.4) |
| 2026-12-20 20:29:54 | NX2 BreRun 1.2 | [Maintainer release](https://github.com/byizmysh/nx2-brerun/releases/tag/v1.2) |
| 2026-12-28 21:51:43 | NX2 BreRun 1.3 | [Maintainer release](https://github.com/byizmysh/nx2-brerun/releases/tag/v1.3) |
| 2026-12-29 10:23:09 | Ultrahand Overlay 2.7.0 | [Maintainer release](https://github.com/ppkantorski/Ultrahand-Overlay/releases/tag/v2.7.0) |
| 2026-12-29 19:32:01 | kaiHEN 1.0.0 | [Upstream release](https://github.com/ouncebrew/kaihen/releases/tag/1.0.0) |
| 2026-12-30 04:25:40 | Dolphin-nx 1.2.6 | [Port release](https://github.com/NaGaa95/dolphin-nx/releases/tag/1.2.6) |
| 2027-01-01 09:16:53 | Ultrahand Overlay 2.7.2 | [Maintainer release](https://github.com/ppkantorski/Ultrahand-Overlay/releases/tag/v2.7.2) |
| 2027-01-01 20:56:10 | Plaza-NX2 R36 | [Public commit](https://github.com/JULEKYO/PlazaNX2/commit/706ab4ec07a7c67464fb220ab5b9c04c1f673ba2) |
| 2027-01-01 22:23:42 | Plaza-NX2 R40 | [Public commit](https://github.com/JULEKYO/PlazaNX2/commit/234db667cf34909ac0cb302ce9537bd1baeaf110) |
| 2027-01-01 22:43:28 | Plaza-NX2 R41 | [Public commit](https://github.com/JULEKYO/PlazaNX2/commit/62dc52ccc6c02fa767d5fd36acab137bf99434b5) |
| 2027-01-01 22:55:12 | Plaza-NX2 R42 | [Public commit](https://github.com/JULEKYO/PlazaNX2/commit/429667dbb88f83e8f4e14ef8751910b7ccec4bad) |

The two tag/date mismatches in November (kaiHEN 20261114c appeared on November 13 UTC; OunceVK 20261123.1 appeared on November 24 UTC) are intentional. Historical date means publication timestamp, not date-shaped version string. The December 29 records are likewise ordered by actual timestamp, without inferring which was built first. 

Platform classification describes the **focus of the cited record**, not an exhaustive compatibility matrix. “Switch 2 focused” covers releases aimed at native Switch 2 homebrew; “Switch 1 + Switch 2” marks dual-console projects or records documenting a workflow touching both generations. In particular Seedsow's editor was not itself evidence of a complete system-level exploit. Toronja's cited release was cross-platform but its specific performance change concerned Switch 1 only. No speculation, exploit walkthrough, game dump steps, unsupported historical dates or internal user specifications are included.

## Integration API / controls

- Add `src/app/time_capsule.c/.h` and `src/ui/time_capsule_view.c/.h` to graphics build and test source lists. No new dependency.
- Keep a `PlzHistoryView` in the native controller. Call `plz_history_view_open()` for an explicit Time Capsule entry (for example Settings → About → Time Capsule). It validates the compiled dataset and initializes latest-first browse. Treat `view.active` as a modal, paint with `plz_history_view_paint(..., appearance style, effective custom palette)` and route native controls/touch to the view. Escape when result is `PLZ_HVIEW_CLOSE`.
- Mapping: Up/Down previous/next item; L/R page; X order; Plus/Minus next/previous month; Y platform; ZL/ZR previous/next source; A toggles exact citation/summary; B leaves citation then archive. Optional reset command clears filters. Touch chip, row and footer controls use exact matching paint rectangles. No action launches software, opens a URL, changes files or requests network access.
- Browse by any combination; empty filter combinations give explicit empty state. 19 immutable records and no per-frame heap allocations; filtering is bounded by 64 slots. The view supports six theme palettes and uses existing modal text scaling. Hardware accessibility testing is still pending.
- Archive maintenance: add only a primary-source record whose release UTC timestamp or canonical commit time is verified; independently paraphrase the record, retain immutable unique ID and direct citation URL, and keep list chronological. Do not fetch third-party artwork or distribute binaries for archive purposes.

## Verification

Strict C11 host build: passed. ASan/UBSan: passed. LeakSanitizer disabled because host ptrace prevents LSan.
19 records / 13,976 assertions; filter month/source/platform covered individually, null/invalid selection, empty combinations, date sorting/paging, citation toggle, touch exact rectangle, full URL reconstruction, six theme paints per record and both detail modes. 4,284 rectangle and 9,492 text bounds assertions passed. No source was fetched by runtime, no native device test.

From repository root:

```sh
cc -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror -Isrc/app -Isrc/ui \
 src/app/time_capsule.c src/ui/time_capsule_view.c tests/test_time_capsule.c -o /tmp/time-capsule-test
/tmp/time-capsule-test
```
