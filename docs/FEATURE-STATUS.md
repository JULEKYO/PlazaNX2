# Feature verification and limitations

Plaza-NX2 is a development candidate, not a fully hardware-validated
replacement for hbmenu. Evidence is split into **host tests** (software,
service recordings, synthetic fixtures), **native builds** (actual signed
SDK compilation), and **device tests** (physical Switch 2, still required).
A successful compile or a mocked service does not establish hardware support.
Keep the existing launcher and test Plaza as a separate application.

| Area | Current implementation and evidence | Remaining gate |
|---|---|---|
| Home UI | Six distinct layouts, native-size painting, original icons, configurable toolbar, centralized settings, light/dark/custom palettes, actual active theme asset validation/preview and local wallpapers, accessibility, controller/touch/mouse paths. Host C and real Mesa rendering. | Physical appearance, all input devices, long-session frame pacing. |
| Navigation | Consistent page/scroll controls, search, restore positions, manual/hybrid/automatic layout, virtual folders, favourites, explicit folder drag/edit and persistence. Host service recordings. | Actual card/library and controller workflows. |
| Discovery | Quick cached startup, bounded incremental scan, known paths and protected-tree exclusion, audit reasons, explicit selected ordinary NRO refresh, stable icon cache, typed original fallback icons, selected local artwork diagnosis and scoped reload/repair. Host synthetic large library. | User's particular SD structure, true file I/O and metadata. |
| Installed titles | Documented system metadata adapters, generation/category when known, cartridge card guard, Retry/Cancel. Recorded service results. | Actual system title format, permissions, card insertion/removal and launch behavior. |
| NRO/NUP/BreRun | Verified local ordinary NRO route, bounded NUP metadata including localized name/artwork, explicit existing BreRun shortcut association; no direct unsupported launch. | Physical backend compatibility; exact saved game session must be user-verified. No save migration. |
| Audio | Bounded local WAV, Opus, MP3, FLAC and Ogg Vorbis streaming, persistent playlist, separate foreground player candidate, bounded genuine local title/artist/album tags and selected/playing embedded front cover for supported MP3/FLAC, real synthetic codec/mixer tests, original Quiet Orbit fallback. | Native audio output, latency and long-loop quality. Authorized user file required for named Homebrew Channel soundtrack. |
| GPU | Separate renderer and GPU timer-query capability; real Mesa pixel equivalence, texture lifecycle, 43% fewer draw submits in host benchmark. | Real GPU/CPU frame pacing, power, temperature and performance at stock clocks. |
| CPU | Parallel raster, condition-signalled workers, optimized opaque wallpaper row/prefix path and bounded caches. Host measurements with exact pixels. | Same stock hardware acceptance, no claim of guaranteed 60 FPS. |
| Diagnostics | Frozen recent frame distribution, p95/p99/1% low, permitted-core measurements, available GPU timer/thermal status, privacy-safe export and recovery. Host recordings. | Actual sensor/counter availability and console report. |
| kaiHEN | Supported interface, read-only snapshot, explicit verified plugin actions/hot reload when available, no force. Recorded adapter. | Actual running version and plugin action confirmation on hardware. |
| Controllers | Real read-only HID styles/slots/connection and coarse battery where reported. Host tests against signed SDK declarations. | Actual reporting; pairing stays under normal system controls. |
| Emulator library | Header-validated local ROM catalog, pinned ordinary RetroArch route, standalone Dolphin NX2 and PPSSPP NX2 for specifically recognized local images and verified provider identities. | User-installed backend compatibility, memory context, actual execution and return. No bundled BIOS/ROMs; no emulated save-state UI claimed. |
| Store/add-ons | Verified offline HPAK catalog snapshot, exact local loader routes and transactional data-only packages. Host tests. | Live availability and genuine backend behavior. |
| PC streaming | Explicit supported installed Super Moonlight NX2 ordinary handoff. | Authorized host, pairing and actual streaming performance. |
| PC local runtime | Guarded known Butterscotch data.win route and pinned native Chocolate Doom source-engine/user IWAD route, exact backend checks. | Actual compatible runtime and user-owned game. General Windows PC binary execution not implemented. |
| Steam / Spotify / Discord | Optional independent desktop companions for local Steam manifest handoff and approved OAuth scopes/controls, tested synthetic/mock/local callback. | User configuration, live approved account session and separate native integration. No password collection or fake console login. |
| Ultrahand | Existing compatible Status package requests upstream genuine widget. | Real widget visibility and provider support; no fabricated CPU/GPU telemetry or global overlay controls. |
| Return | Standard supported launcher handoff and navigation state restoration. | PLUS+MINUS universal return from other games/apps is not established by supported interfaces; no global input hook or unsafe termination. |
| Transfer / file browser | Guarded local file operations and optional read-only FTP experimental native build; host loopback/native recording. MTP original responder with injected stdio transport. | Actual private LAN FTP and USB device transport/service ownership; no general MTP enumeration claim. |
| Updater | Exact local NRO stage, explicit offline apply/rollback with host cross-language checks. Native HTTPS compile/link experiment over actual TLS service. | Native trust/permission/cancellation and a user-authorized real release query; default path isn't newly enabled. |
| Scaling | Separate synthetic GPU spatial and known-motion interpolation labs with actual host rendering, negative motion performance result. | Native speedup/power/quality; not game-wide upscaling or frame interpolation. |
| Time Capsule | Offline dated public project records with source links. | Historical additions only when independently verified. |
| Release | Clean SD-ready layout under switch/Plaza-NX2 with required notices, exact NRO/hash/commit and original fallback; no root/config/save writes. | Verified final user acceptance before root replacement or stable release. |

See the individual module documents and the [device acceptance procedure](DEVICE-TEST.pl.md).
The [hardware acceptance report](HARDWARE-ACCEPTANCE.md) explains how to
capture actual frame measurements without overclocking. The SDK CDN sometimes
returns HTTP 403; previous exact successful artifacts remain usable for
separate testing, and no unsigned or downgraded toolchain is substituted.

The public diagnostic workflow may retry the **same pinned official SDK**
once after the specifically observed database HTTP 403. It does not loop
indefinitely, disable verification, change package versions or use alternate
binary mirrors.
