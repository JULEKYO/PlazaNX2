# Development status

This document tracks the complete launcher scope. A host test is not a native
build or physical hardware acceptance. A checked milestone does not imply
production readiness.

| Area | Verified so far | Remaining |
|---|---|---|
| Core launcher | Portable session, guarded NRO paths, real controller adapter against host doubles | Native diagnostic compiled; device launch, exit/re-entry, physical loader handoff |
| Six layouts | Source-rendered layouts, clipping and long-name overlap tests | Native UI, touch, cover/asset polish, device profiling |
| Themes/custom layouts | Per-style RGB editor, declarative custom layouts, controller geometry editor and persistent 3DS density; local PNG/JPEG background reload and actual raster output | External fonts, animations and advanced buttons |
| Directory/config | Dedicated guarded config and backup, read-only discovery, read-only L+R recovery bypass | Physical recovery test and final packaging |
| Audio | Bounded stream PCM WAV mixer, actual native audout worker control flow, saved independent gains, theme reload; native compiled | Real device playback, local track selection |
| Organization | Virtual folders/favourites/hidden/sort core, controller category cycle, favourite save; real create/rename/delete/move/hide tools, display aliases, folder color and icon presets and independent classic/panel presentation, persisted manual/category/recent request ordering; read-only HBMenu star import | Drag reorder and hardware controls |
| Game library | NUP/NSP/NSZ/XCI header inventory, typed installed-title identity, system NS provider and returned control metadata; recorded system title request | Native service verification, split sets, compressed titles, archive platform metadata; NUP default metadata and icon read tested, device verification of local icon rendering, user PNG/JPEG overrides and stable identity file keys host-tested |
| BreRun | Documented ordinary NRO shortcut handoff and original backend UI as an option | Exact supported native game launch and return validation, same profile/mode/slot |
| Overlay & exit | Explicit normal NRO cleanup and return; backend overlay limitation documented | Supported backend session tests and accepted runtime overlay/return capability |
| Status & storage | Actual libounce time/battery/storage adapter against host doubles; common status bar and system panel | Native service availability and performance, additional measured runtime information |
| Settings & updater | Controller screens, source catalog, version comparison, bounded JSON, optional HTTPS transport and direct kaiHEN 1.0.0 Hot Reload via official protocol with confirmation | Native TLS, installed version detection, native/device Hot Reload and verified staged Plaza update/rollback |
| Controls/context menu | Basic buttons, paging, view cycle, favourites, palette adjustments and virtual organization context actions | USB/Joy-Con pointer and touch adapter host-tested; complete pointer coverage and custom controls/device validation |
| Performance & release | Host strict/sanitizer runs, recording integration stubs, pixel bounds | R29 native NRO and separate-app ZIP verified; physical handheld/docked tests, performance and final release |

Unsupported launch/overlay mechanisms must remain documented and disabled rather
than delaying or misrepresenting an otherwise stable release. The first
production release requires a real Switch 2 build, a safe separate-app test,
repeatable startup/exit, working documented actions and installation/recovery
instructions.

The first physical R33 candidate was rejected because of library metadata,
visuals, navigation, audio and theme regressions. R34 addresses these with
full-screen 1080p rendering (720p fallback), real dock navigation, NACP
metadata decoding, HBMenu marker import, automatic game folders, actual PDM
play history where available, local Opus playback and a Homebrew Channel
local music option. These changes require fresh native build and device validation.
Unsupported runtime integrations, automatic
installation, extended archive handling, custom fonts/animation and more
advanced features remain explicitly deferred; they are not claimed as tested.
Release acceptance requires a current native build and physical Switch 2
validation of startup, exit/re-entry, preferences, ordinary launch and the
direct kaiHEN Hot Reload action.

## R35 device-feedback pass
R34 was positively received for its updated visuals; actual device playback and icon loading exposed follow-up performance issues, and persistence and library organization need another acceptance test. R35 preserves the approved layout and improves bounded audio buffering, asynchronous cover loading, safe FAT-compatible config writes and navigation. All new fixes require a fresh native build and physical test. Existing BreRun saves remain untouched.

## R36 UX and accessibility
The six stock styles have visible page/scroll controls; Wii and Wii U keep channel/tile grids, DS has configurable density and all pages, 3DS and Switch have scrolling windows, Switch 2 retains its accepted flagship composition. Host reachability tests cover 1, 4, 5, 10, 50, 100, 500 and 4,352 entries, over 41,000 indexed states. Search, Home folder organization, bulk moves, configurable conflict-free bindings, accessibility and tutorial are implemented in source and exercised by native recording doubles. The software raster was benchmarked using identical synthetic frames; the 1080p flagship on the host improved from 12.434 to 5.219 ms. These are desktop software-paint timings, not native hardware frame or GPU timings. The optional profile overlay measures actual runtime intervals and explicitly marks unavailable GPU timing. Async background and SD scan workers, artwork caching, and buffered audio reduce rendering-thread stalls; physical 60 FPS performance remains unverified.

## R37 device-test candidate

The launcher now has per-style automatic/manual/hybrid home placement (including empty slots, swap, cross-page controller and pointer editing, undo and reset), shared system icons, explicit icon loading/failed/retry states, read-only storage browsing and redacted diagnostic exports. Game-card identity is checked via reviewed NS interfaces; verified physical-only titles cannot request a launch with a missing, different or unverified required game card. Retry and Cancel remain inside Plaza. No game files or existing saves are modified.

Host strict and sanitizer test suites exercise the source; native recording doubles exercise the actual application event loop, not real hardware. A device test remains necessary for NS access, UI, audio, touch, performance, discovery, supported launch and return. Existing NUP files remain inventory where a compatible launch interface cannot be verified. No production release or root HBMenu replacement is implied.


## R38 settings and animated navigation refinement

Settings displays live preference values and offers explicit, scoped default resets. Appearance resets style while retaining palettes and tile placement; Themes resets only palette preferences; Layout resets geometry without rearranging saved home slots; Audio, Accessibility and Controls each reset only their own config. Confirmed resets keep previous live settings if persistence fails. A separate global visual/audio reset reports the number of successful categories. No reset writes game data, saves, folder membership or user audio. The appearance picker renders the real candidate layout at preview scale without rescanning, decoding artwork, or changing the active theme. Swipe/carousel hit testing and overlay indicators share the actually rendered animated tile geometry; manual placement has fixed geometry.

Host tests cover menu/preview bounds across six styles, actual category reset/Cancel and persisted settings, unrelated files unchanged, and animated hit targets. Native compilation and actual Switch 2 acceptance remain separate requirements.


## R39 device-test candidate

A two-pane settings shell keeps the category list on the left and actual options on the right, with controller focus, touchscreen targets, row pagination and scoped resets. Folder tiles use original rounded Wii U-inspired geometry; the 3DS vertical dock uses Up/Down, other docks use Left/Right, and all stock styles keep the toolbar reachable. Japanese text uses 7,029 genuine openly licensed glyphs. Known-name advisory categorization and local catalog artwork do not change verified platform or launch identity. For legitimate NUP games, use existing official BreRun 1.3-generated ordinary NRO shortcuts; raw NUP files remain inventory where direct launch is unsupported.

Quick startup scanned 12 entries versus 10,015 in a synthetic full-scan fixture, preserves cached library rows, skips technical resources, and supports /roms. Full Refresh is explicit. Valid source-stamped artwork is retained across normal cache generations. Repeated view sorting is avoided and folder summaries are computed only when displayed. Actual host 1080p software raster improved 31.25 ms to 13.50 ms, pixel-identical. An optional persistent disjoint-row worker uses a separately permitted core only when available, otherwise serial; the host parallel prototype measured 7.5–8.2 ms against 13.1 ms serial. These are host measurements, not guaranteed console FPS. Overlay background is 50% opaque and reads supported named thermal sensors or N/A. No clock or fan changes.

The reviewed SDK provides an OunceVK/EGL/GLES path for a separate GPU renderer experiment; no GPU acceleration claim is made for this software raster candidate. Native hardware performance, temperature, launch and save continuity need real acceptance.


## R40 experimental GPU and explicit BreRun links

The optional full-launcher GLES3 backend uses actual GPU quads and cached textures; it is a separate build, with the software NRO unchanged as a fallback. It supports the existing Japanese fallback through bounded glyph atlas pages. Real host Mesa EGL pixel regressions, 26 full-launcher scripted flows and texture-lifetime tests pass. The host driver is software (llvmpipe), not the Switch 2 GPU. R40a compiled the actual full-launcher GLES3 NRO and lab with the signed pinned Switch 2 SDK. Artifact checksum, NRO and package licensing notices were verified. Real device initialization, performance and thermal acceptance remain outstanding.

BreRun inventory items can be explicitly associated with an existing valid generated ordinary NRO from BreRun 1.3. The user chooses and confirms the shortcut; Plaza records only a local mapping, checks current source eligibility and exact unchanged shortcut bytes before asking the ordinary NRO loader, and rejects missing or modified files. No raw NUP launch, no speculative opaque ID matching, no save reads or writes. Seven scripted native-host association cases and focused tests pass. Actual existing save continuity must be verified by the owner using their established BreRun mode/profile/slot and preferably no new save until verified.


## R41 discovery, home arrangement and settings

Ordinary NROs can be discovered on safe nonstandard SD roots, including nested
Unicode paths. Cached quick startup is followed by a worker-managed background
pass; a bounded persisted directory-stamp index detects changed nested
directories without relisting unchanged files. Manual Full Refresh does not
rely on that index. Protected system, save and technical directories remain
excluded. The audit reports bounded recent decisions and aggregates; names
are hidden by default. Fixed library capacity and loader path limits are
reported rather than silently pretending all entries can launch.

The six stock menus and supported custom geometry support a per-style customizable toolbar: app and feature
shortcuts, icon selection, add/remove/reorder/restore, safe config persistence,
and a dedicated kaiHEN shortcut. Settings and search remain available from the
controller even when their toolbar shortcuts are removed. A short controller
Open press still launches on release; holding it for 450 ms picks up the
selected Home tile. Pointer hold, cross-page placement and explicit move/swap
or custom-folder confirmation are implemented, and Undo restores the previous
arrangement. Virtual folder changes never move the original files.

The centralized Settings sidebar now includes kaiHEN, Toolbar and Diagnostics.
The kaiHEN adapter queries the official running service and exact installed
plugin folders, using confirmed non-force Start, Stop and Restart requests
only when the verified current state permits. It refuses stale or partial
results, reports unresolved actions, and defers Hot Reload while an action is
unresolved. This is runtime control, not a change to boot configuration or a
general plugin installer. Plugin versions/descriptions are not invented when
the service cannot expose them.

Portable and recording-host tests cover the source and lifecycle; real Switch 2
launch, service access, touch ergonomics, performance and safe return remain
physical acceptance gates. Direct Home dragging does not yet replace the
existing Move-out-of-folder context action.


## R42 local music and guarded file operations

Optional local music player is a native-event-loop feature backed by an
on-demand catalogue worker and the existing output mixer. PCM WAV and supported
Ogg Opus use real decoders, not placeholder progress. Track selection, seek,
pause, next/previous, shuffle/repeat, separate music gain from SFX, theme
restoration and persisted gain were verified against host recording and
clocked PCM fixtures. Playback is confined to the Plaza lifetime; no system
background playback or service-account integration is claimed. See
[Local Music Player](local-player.md).

SD browser remains read-only by default. Optional explicitly confirmed file
actions operate on a narrow allowlist of ordinary user files, with no overwrite,
staged checked copies, cancellation and reversible trash. Actual synthetic
copy/move/rename/restore and a simulated FAT no-overwrite adapter passed host
tests. Saves, system files, game archives and executables cannot be modified by
this feature. See [Optional user-file operations](FILE-OPERATIONS.md).


R42 adds a direct, explicitly confirmed Home drop zone for apps inside custom
folders. Pointer or controller hold chooses Home; cancellation preserves the
original selection and membership, and Undo restores the original virtual
folder and pin state. Actual recording-host cancellation, move and Undo
scenarios passed without a loader request.

A developer overlay now samples system idle ticks from each permitted SDK core
(up to the four IDs exposed by the documented interface) using low-priority
sleeping workers activated only when requested. Denied counters remain N/A;
these are **system** utilization readings, not Plaza-only CPU time. The
experimental GLES renderer uses a bounded nonblocking timer-query ring only
when EXT_disjoint_timer_query is available; stale/disjoint/unavailable samples
are not displayed as GPU timings. Real host Mesa query execution and simulated
native core-counter tests passed. Native GPU timer support, CPU usage, FPS and
temperatures remain to be measured on the actual device.

## R43 verified optional libraries and service handoffs

The local Emulator catalogue scans safe user ROM directories off the render
thread, validates supported headers, retains explicit favorites and pinned-ROM
category preferences, allows search and paging and confirms a compatible
hash-pinned ordinary RetroArch Switch 2 loader handoff. Real ROMs, emulator
binaries, BIOS data and saves are not supplied. Ambiguous formats and
unsupported backends remain inventory only. Main Home-grid individual ROM
shortcuts, artwork catalogue, and physical game/backend compatibility remain
pending. See [ROM catalog](ROM-CATALOG.md).

The optional Store uses official HPAK catalog snapshots supplied locally,
with real filtering, search and pagination. Installed HPAK handoff is allowed
only after exact known loader and main NRO hash checks and guards against
automatic startup migrations. The independent Plaza data-only add-on manager
supports verified local package inspection, staged installation, enable/disable,
reversible removal and rollback with explicit confirmation; it never
extracts/executes unknown third-party ZIPs or overwrites save/system files.
See [Store and add-ons](ADDONS-STORE.md).

Host PC Streaming checks the documented installed Super Moonlight NX2 client,
presents explicit trusted-source consent, and revalidates the exact NRO before
ordinary handoff. It does not imply Steam login, local PC execution or a
verified stream. The optional Ultrahand package is a manual-install read-only
status script for existing supported Ultrahand, not a replacement for its
C-button functionality. See [optional services](optional-services.md).

The developer performance overlay has a persistent, scoped editor with
adjustable size, corner/custom position and opacity (default 50%), and never
captures input or covers modal Settings navigation. Saved metrics are
configuration preferences only, not a claim of hardware performance.


Local PC runtimes now presents explicit evidence levels and a reviewed ordinary
NRO handoff for the documented upstream Butterscotch Switch 2 build, with a
user-owned local data.win marker and fresh executable digest confirmation.
This is not a general desktop executable layer, and does not establish
commercial title, chapter or save compatibility. Other candidate ports remain
informational until their runtime can be verified. An original standalone
spatial scaling/sharpening shader passed actual synthetic host GLES rendering
and reference comparisons. It is not applied to external games, is not
FSR/DLSS, and does not perform frame generation.
See [PC runtime research](PC-RUNTIME-RESEARCH.md).

### R44 development diagnostics

- Actual rendered six-style contact sheets; responsive layout geometry and
  accessibility checked with 1–500 synthetic entries. No device claim.
- ROM shortcuts persist independently and point only to recognized local
  records; exact backend and file checks before handoff.
- Local CPU NRO update staging is separate from application replacement.
  Explicit offline apply/rollback uses exact verified manifests.
- Offline Time Capsule shows source-linked project milestones.
- Optional read-only FTP is separate from the default native executable;
  host/native-recording tests do not establish device permission.
- Optional desktop Spotify companion uses authorized PKCE controls; no
  console streaming/DRM implementation. Separate GPU scale lab is synthetic:
  software GLES measurements do not show speedup, so it remains experimental.

### R45 local performance and metadata work

- Artwork and wallpaper workers use event-driven wakeups with a rare bounded
  timeout instead of continuously polling. Synthetic host request-to-ready
  latency averaged approximately 9 ms before and 0.2 ms after; recorded
  periodic idle wakeups fell from 50 to 0 per 500 ms. A 70-frame native ABI
  recording showed 433 to 0 icon worker poll calls. These are not console
  FPS/temperature or CPU utilization measurements.
- NUP reader recovers locally embedded localized title and artwork metadata
  and validates a plain NACP fallback by its published hash. Existing
  explicit BreRun links may need re-confirmation if metadata changes;
  launcher does not modify existing game files, shortcut or save.
- Optional desktop Steam companion reads only explicitly selected local
  manifests and offers exact AppID Steam URI handoff with confirmation.
  Thirteen synthetic tests passed; not account login, cloud authentication
  or a Switch 2 Steam Link client.
- USB MTP foundation is a separate original read-only responder and injected
  binary stdio transport, exact bounded object mapping with complete and
  partial read tests. Official SDK USB device APIs exist, but actual service
  ownership, control transfers and Windows recognition remain unverified.
  No native USB interface is registered by the launcher.
- Native HTTPS release worker lab uses published signed libounce TLS and
  resolver APIs, mandatory verification, bounded parser and asynchronous
  cancellation. SDK recording and strict adversarial HTTP parsing passed.
  Optional ELF link probe has never been compiled or run on real hardware;
  live release checks are not newly enabled.

### R47 work in progress

- CPU raster can copy already physical-size, fully opaque wallpaper rows
  instead of visiting all 2,073,600 1080p pixels individually. All 36 scene
  hashes match the old renderer; 60 cases / 55,296,000 pixels match exactly.
  Host wallpaper caller CPU ~0.6 to ~0.2 ms (-65%), actual six-style
  scene means ~3.34 to ~2.97 ms (-11%). Measured host CPU only, not device FPS.
- Optional original 40-second Quiet Orbit ambience is a last-resort local
  fallback, distinct from the user-supplied Homebrew Channel option.
  Two full loops rendered through the actual Opus mixer with zero stream
  errors. Original source and asset supplied; physical audio still pending.
- Clean SD-ready diagnostic artifact keeps required license notices and
  documentation under switch/Plaza-NX2/notices, no root files/automatic
  config or save writes. Existing diagnostic ZIP retained for updater tests.
- Native FTP and TLS compile fixes include the actual SDK socket header;
  host tests pass, actual link and device behavior remain pending.
- Hardware acceptance report captures 1024 recent valid real frame intervals
  and exact p50/p95/p99, 1% lows, slow-frame counts, measured permitted core
  averages/peaks and available GPU timer/thermal readings. It freezes on
  opening Diagnostics and exports a bounded privacy-safe typed summary.
  Source/recording test results aren't real console measurements.
- Optional desktop Discord OAuth companion verifies explicit official
  read-only identity/guild scope, localhost redirect and consent with
  mocked HTTP tests; no messaging, token persistence, automation or native
  Discord service claim.
- Existing Ultrahand Status requests genuine upstream sensor widget; pinned
  source confirms optional SoC/PCB labels and battery. CPU/GPU active load,
  clocks and FPS are not exposed as package placeholders; no duplicate
  fake numeric addon shipped. See ULTRAHAND-PERFORMANCE.md.

### R48 local audio coverage

- Real MP3 and native FLAC stream decoding using exact pinned dr_libs
  (permissive MIT-0 option, required attribution retained). Host synthetic
  48 kHz stereo FLAC matched independently decoded PCM exactly; MP3 44.1 kHz
  stereo and 32 kHz mono, seek, loop, pause, crossfade, corrupt refusal and
  actual catalog/player/menu selection tested. Bounded compressed size
  64 MiB/2h, decoder allocations 4 MiB, 1024-frame PCM. No whole-song decode.
  Ogg Opus preserved; Ogg Vorbis not yet supported.
- Persistent My Playlist: add/remove/reorder/choose source, exact local
  catalog identity, missing tracks retained and marked, active transport only
  accesses playable subset of chosen source. Edits require Stop; never alters
  media. Host real PCM playback, restart persistence, controller/touch, full
  native recording and real GLES tests pass. No physical output claim.

### R49 animation and local Ogg formats

- Style-specific 140 ms toolbar focus easing, immediate selected accent
  and action dispatch, unchanged hitboxes, reduced-motion and stronger
  selection respected. Twenty-four CPU/GPU visual cases match the exact
  settled/reduced frames, no extra draw submissions. Timing on host Mesa
  shows no systematic caller-side cost; physical motion/FPS untested.
- Real Ogg Vorbis streaming distinct from Opus-in-Ogg, bounded checked
  Ogg container framing and a fixed 4 MiB decoder arena. Synthetic
  48 kHz stereo/44.1 kHz mono reference, seek, loop, corrupted input
  and genuine linked Opus coexistence verified. Existing pinned stb
  license applies; no bundled copyrighted audio.
- Real read-only HID controller status, eight reported player slots and
  handheld, coarse battery levels only when available, style/connection
  info, 1s refresh only when open. No reconfiguration of controller input,
  pairing or system Bluetooth state; unknown slots remain unreported.
- Standalone GameCube/Wii backend: actual pinned Switch 2 NRO release
  Dolphin-nx 1.2.6, documented `--game` route, exact SHA review and both
  ROM/provider freshness checks. Only header-validated user-provided
  ISO/GCM in ordinary full-memory launch context. Applet workflows,
  unsupported formats and stale/missing provider are refused. No ROM,
  BIOS, memory cards or save migration; hardware execution pending.

### R50 local PSP route and truthful background progress

- PPSSPP-NX2 1.2.3 exact published Switch 2 asset identity and documented
  positional local path. Bounded header-validated PSP ISO only, full-memory
  gate, exact provider and stale checks. CSO, CHD, PBP remain unavailable
  for handoff because their inner format is not validated. Real host
  recorder and Mesa paths tested, no actual game/BIOS/saves fetched.
- Reserved background progress strip combines actual scan visited/candidate
  counts, visible artwork queued/loading/ready/failed/not requested,
  repair/theme status and GPU prior-frame pending indicators. No fake
  percentages and no extra full-library traversal or allocations.
  24 actual host layout comparisons show exact preserved hit regions and
  bounded changed pixels; 720p CPU overhead ~0.04–0.15ms, negligible Mesa
  draw-submission change. Physical device still required.

### R51 local track information

- Read-only bounded actual ID3v2.3/2.4 title/artist/album, native FLAC
  comments, Opus and Vorbis tags. Unicode validation/control sanitization,
  explicit Unknown and basename fallback, no changing media. Decoder
  position restored. Tested with synthetic tagged audio and actual player
  catalog/selection, no network metadata or third-party music.
- Selected and playing track information is visible in the player.
  Embedded album artwork remains unavailable in this milestone; it needs
  a distinct bounded worker and thumbnail lifetime rather than bloating
  every catalog row.

### R52 verification candidates

- Generic missing-art visuals now reflect exact library categories (ordinary
  NRO, live installed title, NUP inventory/content-only, ROM, archive,
  cached, unknown) using original vector shapes and explicit NO ART where
  room permits. Actual user-provided artwork is unchanged; 24 exact
  supplied-art RGBA comparisons against prior renderer on CPU and Mesa.
- Genuine Toronja 3DS and SW2PS2 releases were inspected, but direct
  handoff is intentionally disabled: Toronja's tagged startup may rename
  its legacy user/save folder and SW2PS2 lacks a content argv contract.
  Private emulator data traversal excluded, safe explicit ROM subfolders
  still eligible. No unsupported direct route or save migration.
- Separate opt-in HTTPS metadata-only diagnostic NRO candidate uses the
  actual documented TLS worker and fixed three public metadata requests,
  no network until explicit confirmation, cancel and joined shutdown,
  truthful stage/failure labels, no download/install/token/config writes.
  Thirteen synthetic host recording scenarios PASS. Native binary/actual
  service and remote response still pending.
- Selected local MP3/FLAC front-cover APIC/PICTURE art: bounded original
  parser, genuine local PNG/JPEG decode and aspect-preserving thumbnail,
  background condition-signalled worker with exact generation/stale
  rejection. Only selected/playing cover, no per-track pixel inflation,
  no file mutation or network. Real synthetic framebuffer fixture
  selection/next-playing/exit tested; generic icon when missing.
- Explicit selected ordinary NRO refresh in safe file browser: actual
  existing asynchronous scanner receives only confirmed canonical NRO
  path, no directory walk, validates header/metadata and updates existing
  library transactionally with identity/favourites/folders preserved.
  Protected/non-NRO/symlink/invalid entries refused. No new launch route.

### R53 separate foreground music player

- Actual standalone ordinary Plaza Music NRO source reuses real local
  catalog, five audio codec paths, output worker, persistent playlist
  and selected/playing cover UI. Host actual raster/PCM, pause/resume,
  seek, gain, stop, playlist and exit test PASS (28 paired frames).
  No cross-title/background audio or global overlay claim. Native build
  and physical playback pending; separate from root hbmenu.
- Separate synthetic motion-compensated halfway-frame proof: actual GLES3
  endpoint render plus known integer translation, exact midpoint in clean
  cases and explicit original-A fallback for invalid motion/disocclusion.
  No external capture or game integration. Host software Mesa warm
  interpolation cost ~3.63 ms vs simple blend ~0.82 ms: negative
  performance result, no FPS gain. Retained separately for research only.
- Verified pinned native Chocolate Doom Switch 2 source-engine release
  (20261114) is a second narrow local runtime profile, not Windows
  executable translation. Explicit review of exact local doom.nro SHA,
  bounded Doom II IWAD metadata and required adjacent configs, fresh
  rechecks and existing ordinary loader handoff. No proprietary game
  material bundled or downloaded; no content/save modification by Plaza.
- Clean SD-ready now includes original click at reserved builtin path.
  Actual output test distinguishes existing user custom click (1500
  mixed PCM) from builtin fallback (1800); user custom files retain
  priority, zero synthetic underruns during separate event-burst test.

### R54 custom assets and theme diagnostics

- Selected-entry artwork information uses the actual bounded worker to
  resolve exact local per-identity override filename, source choice,
  dimensions/bytes/invalid result and cache state. X/touch rechecks only
  that entry, no broad scan or automatic file copying. Valid and corrupt
  local JPEG host UI paths verified, original bytes unchanged.
- Theme status/preview shows active actual worker-supplied wallpaper
  aspect-fit, palette, local music lookup and geometry/fallback. Corrupt
  existing image is INVALID, absent is MISSING, valid lower-priority
  fallback is identified rather than mislabeled. Reload clears invalid
  preview, no SD rescan; inactive styles are unchecked until applied.
- Synthetic benchmark now shares exact 500-entry fixture, six styles
  and deterministic selection/page sequence across existing GPU lab and
  separate serial CPU comparison candidate. 120 warm-up + 120 measured
  per style, 720 measured intervals, p50/p95/p99/1% low and slow counts.
  Explicit Start/Cancel, no score on cancellation, no SD/network writes.
  Host full real render and math tests pass; CPU memory and Mesa pbuffer
  timing are not physical Switch 2 FPS. Compare the native apps at stock
  clocks only once compiled and on hardware.
- Store UI recording regression now waits for actual worker settlement
  rather than fixed eight-frame gaps; 180ms artificially delayed real
  worker operations verify the exact install/remove/rollback files with
  zero retries, no production behavior change.
