# Optional local ROM catalog / emulator handoff prototype

Status: native launcher source integration and host recording tests; not run on Nintendo Switch 2. No emulator executable, commercial ROM, BIOS, keys, firmware, cover artwork, or save data is included. Only user-owned, locally supplied content should be indexed. No network activity is required by this module.

## Implemented

- Incremental directory walk with explicit roots (default `sdmc:/roms`; `sdmc:/` for full accessible SD scan). An incremental step processes at most the specified number of entries/operations. Root and nested paths, spaces and Unicode filenames work; protected system/save/firmware/private directories and symlink components are excluded. Capacity/depth limitations produce PARTIAL and diagnostic counts rather than silently claiming completion. The caller chooses a capacity up to 32768 inventory rows; max depth 64, max 16 roots.
- Stable identity is SHA-256 of case-folded canonical SD path (ASCII case folding matches usual FAT names). Repeated visits from overlapping roots collapse. Distinct physical copies retain distinct paths; this is intentionally not an expensive content checksum or global Unicode normalization. Filename titles are local, not fabricated database metadata; they retain UTF-8 bytes.
- Header/structural probing, never extension-only classification. NES iNES/basic NES 2.0, N64 byte-order magic, GB/GBC header checksum and length, GBA header complement, NDS CRC and executable bounds, NCSD 3DS layout, SNES internal header checks, Genesis and SMS/Game Gear headers, GameCube/Wii ISO magic, and bounded sector-aligned ISO9660 metadata for PSP/PS1/PS2. Recognition is not a guarantee of playability or authentication of the game.
- ZIP central and local header/path/duplicate/overlap/descriptor validation without extraction. Valid archives remain **unidentified** (compression not decoded); invalid/unsafe ones are marked malformed. M3U playlists accept up to 32 unique relative members under safe paths, identify a same-system supported disc group only when every member independently probes; no recursive playlists, cross-system assumption or direct group launch. CUE/raw BIN/CHD/CSO/RVZ/WBFS/7z/PBP/headerless Atari files can remain ambiguous until suitable readers are implemented. The scanner deliberately does not guess.
- Separate local preference database. Favorite, pin, and explicit backend selection are independent. Refresh retains preferences by stable ID; source files never move. Binary versioned format with integrity digest, safely replaced using the existing FAT-compatible config transaction and a recoverable backup; invalid reserved files are preserved. Association is a user's preference, **not** automatic execution or proof of compatibility.
- Theme-aware view: virtual categories for recognized platforms plus recognized/favorites/pinned/needs-identification, case-insensitive ASCII search and exact UTF-8 substring, count/page controls, touch and controller commands, stable selection after sort/refresh. The Emulators entry is accessible from Library/Settings and custom toolbar. Pinned ROMs also project into the main Home grid as stable virtual identities (see ROM-HOME-PINS.md). Paint contains no filesystem operations. Snapshot updates should be batched in a worker-to-main-thread handoff; UI sorting is O(n log n), preference lookups indexed.
- Explicit local backend plan only: pinned emulator provider identity and release SHA, re-probe ROM size/timestamp/header, compare path ID and system, bounded hash of actual backend file, exact ordinary loader NRO/argv built only after all checks. No shell or downloaded code. Hashing/scan are performed in a low-priority worker; native screen atomically receives completed snapshots and cancels pending verification on Back. The actual launcher calls ordinary supported `envSetNextLoad` only after a separate explicit confirmation and fresh verification, not when linking. A successful plan means **experimental handoff**, not verified emulation. No save writing by catalog.
- ROM fingerprints use path, size, mtime and current header rather than full content hashing. A byte change that preserves those values may not be detected; no claim of authentic game integrity. File paths are checked through lstat and final no-follow open where supported; no deliberate concurrent hostile SD mutation protection beyond these safeguards. Do not mount untrusted writable storage concurrently.

## Native Switch 2 backend evidence (checked 2027-01-01)

Sources are the individual port maintainers' official repositories/releases, not general Switch 1 RetroArch documentation. Upstream claims of successful tests are not Plaza hardware results.

| System | Existing Switch 2 port evidence | Plaza prototype |
|---|---|---|
| NES | [Native RetroArch-S2 v0.5.4](https://github.com/NerdsMcGee/retroarch-s2/releases/tag/switch2-v0.5.4); [SW2NES](https://github.com/Rodpad/SW2NES) | Explicit FCEUmm or Nestopia core association |
| SNES | RetroArch-S2; [SW2SNES](https://github.com/Rodpad/SW2SNES) | Snes9x 2010 core |
| Nintendo 64 | RetroArch-S2 Mupen64Plus-Next | Explicit core |
| Game Boy / GBC | RetroArch-S2 Gambatte built | Explicit core, upstream release evidence only |
| GBA | RetroArch-S2 mGBA | Explicit core |
| Nintendo DS | RetroArch-S2 melonDS experimental | Explicit experimental core; no full DSi support |
| 3DS | [Toronja v0.9.37](https://github.com/Olmectron/toronja/releases/tag/v0.9.37) | NCSD inventory; no verified direct handoff yet |
| Mega Drive / SMS / Game Gear | RetroArch-S2 Genesis Plus GX | Explicit core |
| GameCube/Wii | [Dolphin-nx 1.2.6](https://github.com/NaGaa95/dolphin-nx/releases/tag/1.2.6), [Nezumiiruka](https://github.com/PalindromicBreadLoaf/nezumiiruka) | Header-validated ISO/GCM → pinned Dolphin NX2 1.2.6 standalone backend; experimental handoff, hardware not verified |
| PSP | [PPSSPP-NX2](https://github.com/NaGaa95/ppsspp-nx/releases), [PPSSPP-NX2 port](https://github.com/XITRIX/ppsspp-nx2/blob/master/SWITCH2.md) | Recognized PSP ISO inventory; no verified direct handoff yet |
| PS1 | RetroArch-S2 PCSX ReARMed | ISO inventory; core listed, direct launch intentionally blocked until track validation |
| PS2 | [SW2PS2](https://github.com/Rodpad/SW2PS2) | ISO inventory only; user-provided BIOS/content needed per upstream |
| Atari 2600 | RetroArch-S2 Stella built | Core listed; headerless file unidentifiable without validated database |

RetroArch-S2 release v0.5.4 uses static per-core NROs. Its [pinned frontend source, platform_switch.c](https://github.com/NerdsMcGee/retroarch-s2/blob/switch2-v0.5.4/frontend/drivers/platform_switch.c) uses ordinary hbloader `envSetNextLoad` with ROM path as content argument, and treats running NRO as linked core identity. The [release SHA256SUMS](https://github.com/NerdsMcGee/retroarch-s2/releases/download/switch2-v0.5.4/SHA256SUMS.txt) provides exact hashes for the individually installed NROs; the published ZIP checksum is `2099f0acae313cf1665bff342f8bf6b578c64eb331358e9af76afb5c47db0129`. The prototype pins these individual core hashes, but did not download or run the emulator ZIP. Any version mismatch is rejected, not silently allowed. Standard location `sdmc:/retroarch/cores/<filename>` or explicit alternate ordinary SD path matching exact filename and SHA, including a bundled RetroArch folder. Assets/config/saves remain managed by the emulator.

The [nx2-flow plugin interface documentation](https://github.com/Olmectron/nx2-flow/blob/main/docs/plugins.md) documents `--game` for Dolphin and Toronja. The Dolphin route is now independently verified against the actual **NaGaa95 dolphin-nx 1.2.6** (2026-12-30) [release](https://github.com/NaGaa95/dolphin-nx/releases/tag/1.2.6), [published artifact digest](https://github.com/NaGaa95/dolphin-nx/releases/expanded_assets/1.2.6), and [pinned source](https://github.com/NaGaa95/dolphin-nx/blob/1.2.6/Source/Core/DolphinSwitch/Main.cpp#L170-L227). The Switch 2 asset is exactly `dolphin-nx2.nro` with SHA-256 `fb6636ee3f65ae2d5f933a701f904579e021d7c0fdaeeb276eea3c1b20401671`. The differently named Switch 1 `dolphin.nro` is not accepted. The upstream direct request path is consumed by the ordinary launcher in the [same pinned source](https://github.com/NaGaa95/dolphin-nx/blob/1.2.6/Source/Core/DolphinSwitch/Main.cpp#L1863-L1934); no emulator-specific shell, installer or privileged API is called by Plaza.

Dolphin's normal conventional paths are `sdmc:/switch/dolphin/dolphin-nx2.nro` and `sdmc:/switch/dolphin-nx2.nro`; a custom ordinary path with this exact filename and SHA is allowed. Only recognized GameCube `.gcm`/ `.iso` and Wii `.iso` are eligible. The actual loader argv is quoted NRO path followed by `--game` and quoted local image path. No ZIP, WBFS, RVZ, CUE, playlist, network path, ambiguous ISO or wrong system is passed. The file fingerprint is checked both before and after the provider SHA calculation. Dolphin's [applet behavior](https://github.com/NaGaa95/dolphin-nx/blob/1.2.6/Source/Core/DolphinSwitch/Main.cpp#L1820-L1842) requires full application memory and otherwise enters a different applet workflow; Plaza blocks this route in applet mode before hashing/dispatch and rechecks the context on worker completion. No installer is invoked. Dolphin private data under `switch/dolphin/` is excluded from ROM traversal except explicitly named `games` and `roms` subfolders; its own configuration, memory cards, emulated NAND and saves remain unchanged by Plaza. There is no migration or save-state integration. The backend may perform its normal emulation/session writes after the explicit handoff.

Toronja, PSP and other providers still require independent exact-release argument and safe runtime validation; no automatic launch was invented. Preserve emulator's normal browser launch as an alternative via existing ordinary homebrew entry. For PS2/PSP, direct content arguments also need validation against exact native build. No BIOS fetching or keys handling. DS may freeze and not all game titles are compatible. No timings, frame rates, save-state support or overlay support verified on Plaza.

## Native controls and scope

Open **Library → Emulators**, or Settings → Library → Emulators. Optional: Settings → Toolbar → Assign feature → Emulators. First open scans `/roms` then the safe accessible SD hierarchy in a bounded worker, publishing complete quick/full snapshots. A cached catalog is retained until explicit refresh (Plus or Refresh touch button), including after closing and reopening Emulators. No SD scan is triggered by theme selection. Up to 4096 entries in native integration, explicit PARTIAL on overflow; protected directories skipped. A low-priority worker also loads/saves preferences and checks the chosen core SHA. Recovery mode bypasses the feature.

Use Up/Down / L/R page, A open folder or selected-ROM action, B back, X search keyboard, Y favorite, ZR pin virtual category, Minus backend picker, Plus refresh. Touch buttons mirror controls, and the onscreen keyboard supports type/delete/apply. Backend picker shows only header-compatible pinned cores and distinguishes upstream evidence. A verifies and stores the association; this does not launch. Left/Right selects the selected provider’s conventional local paths; X edits a custom ASCII path; Y unlinks. A on the previously linked ROM opens explicit experimental launch confirmation, then A rechecks ROM and full core digest in the worker and requests ordinary loader handoff. B cancels before dispatch. Invalid/unrecognized/unsupported entries remain inventory, not fake games.

Home pins are implemented separately. Cover database, recently played ROM history, compressed/archive direct launch, Unicode path typing (discovery itself accepts Unicode), additional native providers, and actual console compatibility/return remain pending. No firmware, save or unrelated app files are written; native config writes only `rom-preferences.bin` and its own recoverable transaction files. Existing game saves remain emulator-managed.

## Integration API

Source files:
- `src/platform/rom_screen_switch2.c/.h` (native screen/worker integration)
- `src/discovery/rom_catalog.c/.h` (portable C11; shares Plaza `sha256` and `config_replace`)
- `src/ui/rom_view.c/.h` (existing `PlzPaint` and `plz_theme_color`)
- `tests/test_rom_catalog.c`, `tests/test_rom_view.c`

1. Construct `plz_rom_catalog_new(sd_root, roots, root_count, capacity)` and step in a low-priority worker. Do not read the catalog or mutate it concurrently with UI; batch safe ownership/locking or snapshots. The catalog allocates stable row storage; do not free while view borrows it.
2. Load `plz_rom_preferences_new()` using the existing trusted config directory and `plz_rom_preferences_load()`. Save only on command `PLZ_ROM_VIEW_SAVE_REQUIRED`.
3. Open `plz_rom_view_new(catalog, prefs)` from Emulators entry and sync when a worker's new result batch is safely published. Paint via `plz_rom_view_paint`. Map supported controls to `plz_rom_view_command` (A open/info, B back, L/R paging, X search, Y favorite, ZR pin, minus backend). `plz_rom_view_touch` uses same geometry. For search action, use the existing safe onscreen keyboard and pass to `plz_rom_view_query`. For refresh action cancel old worker safely, then rebuild and preserve prefs.
4. `PLZ_ROM_VIEW_ENTRY` is a selected-ROM action, not launch; show details/compatibility and explicit confirmed launch option. `PLZ_ROM_VIEW_ASSOCIATE` requests a real backend picker. Filter `plz_rom_backend_at()` using `plz_rom_backend_compatible()`, show upstream evidence, select installed matching NRO, call `plz_rom_preference_associate(..., confirmed)`; save preferences independently. An entry without direct format support must remain unavailable, not pretend to launch. To use pin, project known pinned ROM IDs into the app's home dataset distinctly; this module exposes but does not implement root layout placement.
5. On explicit launch, use `plz_rom_launch_plan` from worker; only `PLZ_ROM_PLAN_OK_EXPERIMENTAL` is dispatchable using ordinary loader path + argv in actual app. Never call loader for failure, unknown, or missing state. Recheck on next attempt. This does not bypass platform security or replace original hbmenu files. Emulator return is dependent on normal loader and backend; no universal PLUS+MINUS overlay claim.

## Test evidence

Strict C11 host tests passed (568 catalog assertions and 705 view assertions), repeated with ASan/UBSan (LeakSanitizer disabled because execution environment reports ptrace incompatibility). Fixtures are original synthetic header blobs and ISO metadata, not commercial ROM data. Native recording tests drive actual Library→Emulators navigation, preference save, missing and hash-changed core rejection, explicit link with zero loads, cancel, exact host-only digest verified handoff with quoted ROM argument, and search. Host-only synthetic backend is compiled exclusively under `PLZ_HOST_RECORDING` and never in SDK production. Actual native toolchain artifact, physical backend binaries, and console launch/return/FPS remain pending.

From integrated repository root:

```sh
cc -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror -Isrc/core \
  tests/test_rom_catalog.c src/core/sha256.c -o /tmp/plz-rom-catalog-test
/tmp/plz-rom-catalog-test
cc -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror -Isrc/core -Isrc/ui -Isrc/discovery \
  tests/test_rom_view.c src/ui/rom_view.c src/discovery/rom_catalog.c src/core/sha256.c -o /tmp/plz-rom-view-test
/tmp/plz-rom-view-test
```

R49 standalone tests: strict catalog and view assertions, sanitizer host-only standalone fixture, exact quoted `--game` argv, changed/missing provider and ROM rejection, mutation during SHA calculation, and native controller link (zero loader), launch (one exact recording call), applet rejection (zero), and stale checks. No actual emulator or copyrighted game binary was downloaded or executed.
