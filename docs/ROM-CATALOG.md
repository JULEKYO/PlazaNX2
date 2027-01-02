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
| 3DS | [Toronja v0.9.37](https://github.com/Olmectron/toronja/releases/tag/v0.9.37) | NCSD inventory; direct launch disabled due mandatory startup migration risk |
| Mega Drive / SMS / Game Gear | RetroArch-S2 Genesis Plus GX | Explicit core |
| GameCube/Wii | [Dolphin-nx 1.2.6](https://github.com/NaGaa95/dolphin-nx/releases/tag/1.2.6), [Nezumiiruka](https://github.com/PalindromicBreadLoaf/nezumiiruka) | Header-validated ISO/GCM → pinned Dolphin NX2 1.2.6 standalone backend; experimental handoff, hardware not verified |
| PSP | [PPSSPP-NX2 1.2.3](https://github.com/NaGaa95/ppsspp-nx/releases/tag/1.2.3) | Header-validated PSP ISO → pinned standalone backend; experimental handoff, hardware not verified |
| PS1 | RetroArch-S2 PCSX ReARMed | ISO inventory; core listed, direct launch intentionally blocked until track validation |
| PS2 | [SW2PS2 v1.8.2](https://github.com/Rodpad/SW2PS2/releases/tag/v1.8.2) | ISO inventory; exact release has no ordinary direct game argument; user-owned BIOS/content required by emulator |
| Atari 2600 | RetroArch-S2 Stella built | Core listed; headerless file unidentifiable without validated database |

RetroArch-S2 release v0.5.4 uses static per-core NROs. Its [pinned frontend source, platform_switch.c](https://github.com/NerdsMcGee/retroarch-s2/blob/switch2-v0.5.4/frontend/drivers/platform_switch.c) uses ordinary hbloader `envSetNextLoad` with ROM path as content argument, and treats running NRO as linked core identity. The [release SHA256SUMS](https://github.com/NerdsMcGee/retroarch-s2/releases/download/switch2-v0.5.4/SHA256SUMS.txt) provides exact hashes for the individually installed NROs; the published ZIP checksum is `2099f0acae313cf1665bff342f8bf6b578c64eb331358e9af76afb5c47db0129`. The prototype pins these individual core hashes, but did not download or run the emulator ZIP. Any version mismatch is rejected, not silently allowed. Standard location `sdmc:/retroarch/cores/<filename>` or explicit alternate ordinary SD path matching exact filename and SHA, including a bundled RetroArch folder. Assets/config/saves remain managed by the emulator.

The [nx2-flow plugin interface documentation](https://github.com/Olmectron/nx2-flow/blob/main/docs/plugins.md) mentions `--game`, but exact emulator release source is the authority for each backend. The Dolphin route is now independently verified against the actual **NaGaa95 dolphin-nx 1.2.6** (2026-12-30) [release](https://github.com/NaGaa95/dolphin-nx/releases/tag/1.2.6), [published artifact digest](https://github.com/NaGaa95/dolphin-nx/releases/expanded_assets/1.2.6), and [pinned source](https://github.com/NaGaa95/dolphin-nx/blob/1.2.6/Source/Core/DolphinSwitch/Main.cpp#L170-L227). The Switch 2 asset is exactly `dolphin-nx2.nro` with SHA-256 `fb6636ee3f65ae2d5f933a701f904579e021d7c0fdaeeb276eea3c1b20401671`. The differently named Switch 1 `dolphin.nro` is not accepted. The upstream direct request path is consumed by the ordinary launcher in the [same pinned source](https://github.com/NaGaa95/dolphin-nx/blob/1.2.6/Source/Core/DolphinSwitch/Main.cpp#L1863-L1934); no emulator-specific shell, installer or privileged API is called by Plaza.

Dolphin's normal conventional paths are `sdmc:/switch/dolphin/dolphin-nx2.nro` and `sdmc:/switch/dolphin-nx2.nro`; a custom ordinary path with this exact filename and SHA is allowed. Only recognized GameCube `.gcm`/ `.iso` and Wii `.iso` are eligible. The actual loader argv is quoted NRO path followed by `--game` and quoted local image path. No ZIP, WBFS, RVZ, CUE, playlist, network path, ambiguous ISO or wrong system is passed. The file fingerprint is checked both before and after the provider SHA calculation. Dolphin's [applet behavior](https://github.com/NaGaa95/dolphin-nx/blob/1.2.6/Source/Core/DolphinSwitch/Main.cpp#L1820-L1842) requires full application memory and otherwise enters a different applet workflow; Plaza blocks this route in applet mode before hashing/dispatch and rechecks the context on worker completion. No installer is invoked. Dolphin private data under `switch/dolphin/` is excluded from ROM traversal except explicitly named `games` and `roms` subfolders; its own configuration, memory cards, emulated NAND and saves remain unchanged by Plaza. There is no migration or save-state integration. The backend may perform its normal emulation/session writes after the explicit handoff.

**R50 PPSSPP NX2 1.2.3:** upstream [tagged README](https://github.com/NaGaa95/ppsspp-nx/blob/1.2.3/README.md#nintendo-switch-and-switch-2) explicitly distinguishes the Switch 2 NRO and the original Switch NRO. The [expanded release assets](https://github.com/NaGaa95/ppsspp-nx/releases/expanded_assets/1.2.3) publish SHA-256 `ea9d4a913e3cb0191241ae3921b42863a3b3a4f05a68993ecb02e935e8995f81` for exactly `PPSSPP-NX2.nro`. Use the usual `sdmc:/switch/ppsspp-nx/PPSSPP-NX2.nro` or explicit alternate path with the same filename and digest. The [tagged command parser](https://github.com/NaGaa95/ppsspp-nx/blob/1.2.3/Core/CmdLine.cpp#L440-L452) accepts the first non-option filename; [SDL startup](https://github.com/NaGaa95/ppsspp-nx/blob/1.2.3/SDL/SDLMain.cpp#L2609-L2617) calls [ResolveForwarderTarget](https://github.com/NaGaa95/ppsspp-nx/blob/1.2.3/UI/SwitchLibrary.cpp#L587-L603), which leaves a plain local path unchanged if it exists. [NativeInit](https://github.com/NaGaa95/ppsspp-nx/blob/1.2.3/UI/NativeApp.cpp#L892-L929) consumes that boot filename. Upstream [EmuScreen](https://github.com/NaGaa95/ppsspp-nx/blob/1.2.3/UI/EmuScreen.cpp#L245-L253) explicitly refuses games in applet mode; Plaza uses the same conservative full-application gate before and after the hash worker. Loader argv is the quoted provider NRO then the quoted ISO path (no flag, shell, forwarder installation or privileged mechanism). Provider paths are now independent of the argument route; this preserves previous RetroArch/Dolphin paths.

Only locally recognized PSP ISO9660 files with bounded PSP_GAME/PARAM.SFO metadata are eligible. PPSSPP supports CSO itself, but Plaza does not decode/validate compressed CSO blocks or the embedded PSP filesystem, so CSO is inventoried as ambiguous and not handed off; similarly CHD, PBP, network, archives and PS1 are not accepted by this profile. No extension-only launch. PPSSPP private data below `switch/ppsspp-nx/` is excluded except explicit `roms` and `games`; no saves, firmware or BIOS are read, downloaded, migrated or written by Plaza. Upstream emulator's own ordinary writes after confirmed handoff remain outside Plaza. No bundled game or emulator binary. Hardware playback and performance have not been verified. Tests use synthetic metadata, not actual games.

**R52 evidence, intentionally disabled:** Toronja v0.9.37 has an actual [Switch 2 artifact](https://github.com/Olmectron/toronja/releases/expanded_assets/v0.9.37), `toronja-switch2.nro`, published SHA-256 `8bf2a11853dfa1dcad1f5afe7c13f6f7fb375470283aac9339f4117273283b05`. [The exact tagged main](https://github.com/Olmectron/toronja/blob/v0.9.37/src/citra_switch/citra_switch.cpp#L648-L697) consumes argv[1] positionally and does not parse a `--game` flag. However, [the same tagged source](https://github.com/Olmectron/toronja/blob/v0.9.37/src/citra_switch/citra_switch.cpp#L48-L67) migrates the former emulator directory into the new path at startup if the destination does not exist. This precedes game selection, and includes saves; [configuration code](https://github.com/Olmectron/toronja/blob/v0.9.37/src/citra_switch/config.cpp#L34-L50) also maps legacy paths. Plaza must not trigger automatic save migration. It therefore neither pins nor dispatches this backend. Existing NCSD structural recognition also does not determine encryption/bootability, so no 3DS content is handed off. A future release needs a documented no-migration startup contract and validated compatible local content before adding this profile; no save directories are inspected, created or renamed to evade migration.

SW2PS2 v1.8.2 publishes the genuine Switch 2 [artifact](https://github.com/Rodpad/SW2PS2/releases/expanded_assets/v1.8.2) `sw2ps2.nro`, SHA-256 `64311c45b81c1f5c663284e78f43ef2c09b09ce00bf4226fe01c0a567bcde192`. The [exact tagged source](https://github.com/Rodpad/SW2PS2/blob/v1.8.2/source/main.cpp#L4455-L4475) accepts argc/argv in main, but its only argument usages are argv[0] for application identity/update bookkeeping; it does not consume an ordinary game pathname. Internal test/relaunch storage is not a documented third-party loader interface. Plaza does not write these files, guess a flag or launch the emulator with a misleading game argument. The library retains recognized PS2 ISOs and shows the reason for the unavailable direct route. A future documented ordinary content argument and context compatibility are prerequisites; no BIOS fetched or inspected.

R52 additionally excludes the documented private emulator trees `switch/toronja`, `switch/dekopon`, `switch/sw2ps2` except designated `games`/`roms` subfolders, and excludes the Checkpoint backup directory `3ds/Checkpoint` entirely. Ordinary emulator-owned data and user backups are unchanged. Existing RetroArch, Dolphin and PPSSPP profiles retain their verified routes. Other providers still require independent exact-release validation. No keys handling. DS may freeze and not all game titles are compatible. No timings, frame rates, save-state support or overlay support verified on Plaza.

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

R50 PSP host regressions: exact quoted positional argv, official digest mismatch, missing provider, rejected Switch 1 filename, applet-mode rejection, stale provider and content, mutation during SHA calculation, and actual native recorder handoff on a synthetic fixture only. No physical device launch or emulator download.

R52 regression: direct routes for 3DS and PS2 remain absent; recognized synthetic entries show provider-specific unavailable notices, no association or loader call is made; private emulator data excluded even with an explicit scanner root.

## Remember a console library

In the Emulators category grid, select any recognized console family (including
one with no local titles), then use **Y Remember console** or tap/click its
button. The tile displays “Remembered console”; selecting another family
replaces that choice. Use **Y Forget console** to clear it. Reopening the
Emulators category grid restores focus to that console, where A or a second tap
opens its actual locally indexed titles. No console choice starts an emulator,
launches a title, scans the card or assigns an individual ROM pin. Normal List
and Grid navigation, favorites and per-ROM home pins remain independent.

`rom-preferences.bin` uses PLZROM02 only when a console is remembered; the extra
validated byte is part of the existing integrity hash and atomic backup flow.
PLZROM01 remains readable and is written unchanged when no console is
remembered. Existing records keep exact stable ROM IDs and independent
favorite/pin/backend fields. An old release cannot read the optional v2 format;
back up the configuration before downgrading or clear the remembered console
first. No game files or progress saves are modified.

The strict host catalog and view tests exercise v1→v2 migration, invalid console
rejection, cloning, v2 recovery, clear/re-save, deferred preference loading,
console focus and touch commands across all six themes. The native recording
and Mesa GLES host routes exercise controller remember, touchscreen forget,
remember again, restart, mouse forget/remember and opening the same NES category from synthetic local
metadata with zero next-load/system-launch requests. Physical Switch 2
behavior, external runtime compatibility, and performance remain unverified.

## Pin multiple console libraries

Choose a console category in Emulators and use **ZR Pin library**, or its
touch/mouse button. Pinned consoles are promoted immediately after the three
aggregate collections (All recognized, Favorites, Pinned ROMs), in stable
console-family order. The selected console does not change while its tile
moves. Use **ZR Unpin library** to remove a promotion. Empty console libraries
remain legitimate browsing filters, never fake engines or applications. The
remembered-console choice is separate and still restores focus on entry.
Individual ROM favorites, Home pins, virtual folder membership and exact ROM
identity are not affected.

The pin-toggle path repacks only the bounded category array: it does not
re-scan the SD card, rebuild the ROM catalog or re-sort the ROM rows. The
optional checksummed PLZROM03 format adds a validated console-bit set while
retaining all existing ROM records and the remembered-console byte. PLZROM01
and PLZROM02 remain readable and are emitted when no console pin exists;
back up the configuration before downgrading or clear the category pins first.
No new Home entries, runtime handoff, emulator installation, network requests
or game-save writes are implemented by this feature.

Strict C11 tests cover multiple pins, exact selection across promotion, empty
console filters, all six themes, legacy preferences, malformed reserved bits
even under a valid checksum, and original per-ROM pins/links. The host-native
and Mesa GLES recording routes pin two real categories with controller/touch,
verify persistence after restart, toggle with actual mouse input, and open the
same synthetic local NES library without a system or next-load request.
Physical Switch 2 validation remains pending.

## Sort a console collection

For an open console library, ROM search or another filtered collection, click
the right stick or tap/click **R stick: Sort**. The header always identifies the
active order, **Favorites first** (the default) or **A-Z**. Both use the local
title and stable ID as deterministic tie-breaker; A-Z does not move favorites
ahead of other ROMs. The selected ROM retains its exact identity when the order
changes, even if its visible page moves. The choice remains active when moving
between categories or changing Grid/List during the current launcher session;
it is not written to game saves or preference files and resets to the default
after process restart.

Sorting only reorders the current in-memory filtered rows, never reads or
rescans the SD card, and does not change favorites, pins, artwork, console
library preferences, runtime links or launch compatibility. No recent-played
timestamps are invented.
