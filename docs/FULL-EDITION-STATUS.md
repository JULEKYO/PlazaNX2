# Plaza-NX2 Full Edition — implementation status

This is a development checkpoint, not a finished replacement for the existing
launcher. A visible frontend, a host test and a native executable are different
evidence levels. A fixture does not establish hardware or account compatibility.

## Evidence key

- **Host:** implementation and synthetic/recorded host tests, not console execution.
- **Native:** a package with a successfully compiled native executable.
- **Device:** directly observed on the user's actual Switch 2. Device observations
  for R58 confirm faster startup and folder visibility, but do not establish all
  feature acceptance.

## Application ecosystem

| Application | Actual implementation | Registration / entry | Unfinished / evidence limit |
|---|---|---|---|
| Plaza Store | Independent 33-project metadata catalog, original 3×2 browsing grid, category sidebar, live search, explicit compatibility-evidence filter and detailed metadata; optional local HPAK | Built-in All/search/pin/toolbar from R60 | Live native release checks, executable download/install/update not verified. Host metadata proof returned timeout/403. |
| Local Music | Local codecs, streaming mixer/playlist, available tag and embedded-cover data, search by title/artist/album/filename and stable view-only title/artist/album sorting and exact selected-track artist/album groups while preserving playback and playlist identity; explicit local playlist inbox preview and validated replacement after stopping playback, separate original menu and authorized local music | Built-in All/search/pin/toolbar | Physical audio output, album/artist organization completeness and cross-app playback unverified. |
| Spotify | Separate authorized desktop-companion experiments; no fake local player | No completed native virtual app | Official sign-in page can be opened via explicit QR from Music or PC Gaming Center with a clear provider-controlled password privacy note; actual app-account link, registered callback, platform support, playback authorization, network and native audio unresolved. |
| Discord | Separate approved-scope desktop-companion experiments | No completed native virtual app | Live authorized account session and supported native capabilities unresolved. |
| Steam Library | Explicit user-invoked desktop export of observed local manifest candidates and bounded read-only native snapshot viewer with title/AppID search and report timestamp | Built-in All/search/pin/toolbar from R66 | Direct QR to the official Steam sign-in page is available, not an account link. No account access, ownership claim, current installation verification, game compatibility or launch. |
| PC Gaming Center | Dedicated read-only compatibility catalog based on actual existing upstream profile evidence and bounded local review; separately labeled desktop/streaming information and independently decoded official Steam/Spotify sign-in page QR links (no account link) | Built-in All/search/pin/toolbar from R65 | General local PC executable runtime, real streaming, game compatibility and account/device results unverified. Dedicated catalog does not initiate a launch. |
| Time Capsule | 33 sourced exhibits, four rooms, 17 extended articles, original interactive chronology with citation/page/related article controls, local authorized PNG/JPEG gallery/zoom/source captions | Built-in All/search/pin/toolbar | No confirmed redistributable archival video/image bundle; video decoding unavailable. Host controller and analog navigation regression passed; physical rendering and controls pending. |
| File Manager | Read-only SD browser with filename search, type filters, sort, metadata, root/parent navigation and explicit creation and guarded rename of ordinary folders in Plaza’s dedicated workspace | Built-in All/search/pin/toolbar | General file writes, protected directories, deletion and overwriting are unavailable; physical acceptance pending. |
| File Transfer | Separate optional read-only FTP diagnostic and independent host protocol experiments | No completed bundled virtual app | USB transport and real native transfer, permission/lifecycle verification unresolved. |
| Update Center | Dedicated read-only current-package and local manifest verification with exact version, bytes and SHA-256; manual background refresh | Built-in All/search/pin/toolbar from R62 | Live network checks and installation are not part of this dedicated view; physical acceptance pending. |
| Theme Studio | Separate layout and palette preview, explicit Apply/Cancel, absolute RGB slider and touch/mouse Save/Reset/Cancel, one immutable local palette snapshot per style with explicit preview/apply, six fixed local wallpaper inbox slots with asynchronous PNG/JPEG preview, explicit application, independent per-style selection and missing-image fallback, local asset status; existing settings configuration retained | Built-in All/search/pin/toolbar; existing Themes shortcut opens Studio | One fixed palette snapshot per style and six wallpaper inbox slots; arbitrary profile importer, full theme library and all customization interactions not complete. |
| System Monitor | Dedicated read-only snapshot and measurement pages, unavailable readings N/A; frozen latest 120 actual pre-opening frame intervals and reciprocal FPS plot, explicit privacy-safe report export and measured startup milestones (present return, input cycle, observed Home action, bounded discovery when complete) with controller/touch/mouse | Built-in All/search/pin/toolbar | Actual console sensor/counter availability remains unverified; CPU and temperature history unavailable through current interfaces. |
| Controller Manager | Read-only connected-device information and original device-style live input schematic, actual pressed bits/stick displacement and N/A states | Built-in All/search/pin/toolbar from R61; physical acceptance pending | No verified pairing/disconnect/forget/remapping/calibration controls. |
| Kaihena Manager | Existing partial provider/status UI and documented limitations | Not a completed standalone app | No new system-level feature or authorization mechanism included. |
| Add-on Manager | Dedicated installed/inbox views, local data-only package search and validation, explicit confirmed data-only operations | Built-in All/search/pin/toolbar from R63 | No executable add-on installation or online catalog claim; physical acceptance pending. |
| Emulator Collection | Real local category/ROM catalog; optional 3×2 browsing grid with original category marks, cover-unavailable label and compatibility states; explicitly remembered console restores category on reopening; multiple console libraries can be pinned locally with persistent stable categories, promoted after All/Favourites/Pinned ROMs; explicit Favorites first or A-Z sorting preserves selection and category; ordinary supported backend availability where established | Virtual collection entry, not 15 verified independent engines | Original category artwork is included; no ROM/BIOS included, no guarantee of game/runtime compatibility, no claim of bundled complete engine ecosystem. |
| Settings | Central configuration sections; existing legacy links may remain for compatibility | Built-in configuration UI | Dedicated applications should not require finding the legacy links. |

## Core and release gates

- Flagship Switch 2-inspired style uses an original unified dock, reduced inactive artwork framing, preserved aspect ratios and unchanged hitboxes; other five styles remain unchanged.

- R58 device feedback: startup improved, folders visible; long-name display,
  controls and visual refinement require retest.
- R61 host tests exercise ordinary mixed virtual folder membership, favorites, restart recovery, selected-tile lifting and reduced motion. R63 adds controller/touch direct placement of built-in apps into ordinary folders with cancellation and Undo. Touch release now activates the same stable supported entry as controller Open, with visual press/release feedback; mouse and Joymouse retain click/hover/scroll/drag where supported. Search has explicit pointer Open, Back and page controls. Organization keyboard, pagination and confirmation have pointer actions; explicit Home Options target mode allows touch/mouse selection of a tile without launching it and cancellation. NUP failures now show the local reason without changing launch support or saved games.
- Lazy Home folder summaries now check membership before unchanged protected-path admission. On tested host metadata fixtures, summary rebuild median decreased by 93–94% with identical summary rows and sampled output; this is not full-frame or hardware FPS.
- ROM Collection category counts and filtered view now share one projection pass; interleaved host workloads demonstrate 41–43% less rebuild time with exact row identities, navigation and sampled output pixels. Device results pending.
- Rebuild search evaluates unchanged path-admission policy once per candidate; interleaved host workloads demonstrate less query CPU with exact unchanged result identities/pixels.
- Cached identity lookup uses an optional bounded in-memory index; exact host 10k-entry benchmark confirms unchanged discovered entries and SD API counts, much less owner-side lookup CPU. Actual SD traversal and hardware remain unverified.
- Existing icon and wallpaper decoding workers now prefer separate application-permitted cores when available, with safe fallback. Repeatable host contention tests demonstrate a workload reduction; actual console speedup remains to be measured.
- The own native-resolution experimental GPU menu can fuse an initial opaque background with clear under a verified exact full-viewport contract; host pixel equivalence and frame-time improvement were measured, physical GPU speed remains unverified.
- Native CPU Home painter can avoid a redundant framebuffer clear under the same exact first opaque full-frame drawing contract; host byte-exact and benchmark proof, no device speed claim.
- Separate own-renderer scale/cadence labs offer exact supported-surface profiles and synthetic 2×/3× attempts, never default or external game frame generation.
- Native CPU and experimental GPU builds are separate test artifacts. Actual
  GPU utilization or stable 60 FPS must be verified on console at stock clocks.
- Preserve existing original launcher, game data and user configuration. No
  unverified inventory or file metadata implies successful game execution.
- Integration continues while independent safe modules can be developed. If
  real platform capability, legal redistribution or service authorization is
  missing, document the blocker rather than creating a fake entry point.
