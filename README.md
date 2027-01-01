# PlazaNX2

**Make your Switch 2 homebrew menu yours.** An unofficial, Wii U-inspired homebrew launcher, based on the real [ounce-hbmenu](https://github.com/ouncebrew/ounce-hbmenu) Switch 2 port (upstream [07755f0](https://github.com/ouncebrew/ounce-hbmenu/commit/07755f07c4f127c1b285b38d97d3995925bdb172)). PlazaNX2 keeps the original Vulkan rendering, NRO scanner, app icons and metadata, theme support, favorites, netloader and approved homebrew loader launch flow. The standard Switch system HOME menu is not modified.

## Current development checkpoint (2027-01-01; hardware validation pending)

The [Ultimate Launcher MEGAPROMPT](docs/MEGAPROMPT-2027-01-01.md) defines the next release. Six menu styles now exist at source level, including a distinct DS-style dual-screen information/selection layout with its own row navigation and persistent settings. The status polling worker has a UTC timeout and deterministic shutdown; optional system-theme failure no longer skips required initialization. The new WAV music parser streams actual 48 kHz PCM16 mono/stereo in bounded buffers with legacy Opus support; the menu track chooser supports locally supplied music. NUP discovery is an incremental, read-only inventory accessible in Library; it probes only documented v1 headers, not archive contents. See [NUP integration and limitations](docs/NUP.md). Host regression and source-drawn visual preview passed; no new native NRO or physical hardware claim. Physical application moves are disabled on Switch 2 pending virtual folders; BreRun data roots are skipped and protected from organization mutations. Existing backend saves stay untouched; actual load with the same game identity, route, account and slot requires a physical test. Virtual organization, full theme engine and unsupported backend actions remain open.

## Features inherited from development build 0.4.0 (hardware validation pending)

- **V4 smooth graphics:** antialiased rounded surfaces, interpolated gradients, full-resolution PNG/JPEG artwork and aspect-preserving placement. Action icons are native-rendered [Lucide](https://lucide.dev/) SVGs (ISC/MIT); original NRO app artwork is retained. A low-resolution source icon cannot gain detail just by scaling it.
- **Community Theme Pack 1:** [download the ready-to-use ZIP](theme-packs/PlazaNX2-Community-Themes-v1.zip) with six Full HD artwork profiles (Catppuccin Latte/Mocha, Dracula, Nord, Rosé Pine and Tokyo Night). No new NRO or firmware changes required. [Preview and instructions](theme-packs/README.md).
- **Custom theme editor:** create independent theme profiles directly on the Switch, import as many as 128 images and replace up to ten artwork slots. Switch between saved profiles live. See [custom theme instructions](docs/THEMES.md).

- **Original five selectable menu styles (prior V4):** glossy Wii U Plaza, flat Switch, rounded Switch 2, compact 3DS software grid, and Wii channel tiles. All are original, console-inspired designs rendered by the native menu, not copied system assets. Each has independently positioned command buttons, status areas, tile geometry and presentation; the Wii menu includes the live local time and date, 3DS a recessed software tray, Wii U a glossy dock, and Switch modes a minimalist status/header and circle action strip.
- **Grid or original Classic list:** 4–8 columns, 1–3 rows or style-specific automatic rows, three spacing levels, centered equal-size icons, paged navigation and optional labels. Switch styles default to one row of four art tiles; Wii and 3DS to three rows; Wii U to five columns across three rows.
- **More appearance controls:** light/dark, three gloss levels, five accent choices and live customization. All preferences survive restarts, including migration of the 0.1.0 settings.
- **Personalization:** four accent presets plus existing theme colours. Choose your own wallpaper, WAV or Ogg Opus menu music and WAV click sounds on the console. Change them live, adjust music volume, or turn the media off. Original theme browser remains available with Minus, including custom theme assets. No console restart is needed to change these settings.
- **Organize the library:** create folders, previously move NROs or complete homebrew packages into folders (physical moves now disabled on Switch 2), hide or reveal folders, sort by name A–Z/Z–A or author, and refresh. Favorites stay prioritized. Organization only operates under `sdmc:/switch`; moving requires a destination and explicit confirmation, never overwrites existing files, and does not delete apps.
- **Sound:** optional local music, independent selection/click sound, and built-in original synthesized click if no custom click is selected. No Nintendo music, system files, or commercial content included.
- **Saved preferences:** layout, organization and media choices are stored separately under `/config/plazanx2/` without editing kaiHEN settings.

## Controls

| Input | Action |
| --- | --- |
| D-pad / left stick | Move selection |
| A | Open folder / launch NRO |
| B | Back / close panel |
| X | Favorite |
| Y | Original netloader |
| L | Appearance settings |
| R | Library organization |
| L3 (left stick click) | Create a folder without opening settings |
| R3 (right stick click) | Show / hide hidden folders |
| Hold ZL + click R3 | Hide / unhide selected folder |
| ZL / ZR | Previous / next grid page |
| Minus | Original theme browser |
| Plus | Exit |

In Appearance (L), choose Menu style with Left/Right or A, then scroll through icon sizing, rows, spacing, colour mode, gloss and media settings. Up/Down selects a row. Select Original classic for the upstream linear layout. A visible L Appearance / R Library hint is available in Classic mode, including touch access. In Library, select an app or folder first, then open R; choose a destination from the folder list for Move, or create a folder using the on-screen keyboard. The dedicated L3 shortcut or + Folder touch button opens the folder name keyboard directly. The grid footer also has Show hidden and Hide/Unhide touch buttons. To restore a hidden folder, press R3 to reveal it, select it, then hold ZL and press R3 to unhide it. Touch taps select an app and a second tap opens it; swipe horizontally to change page. Settings tabs can also be tapped. Grid preferences and media switching are available without restarting PlazaNX2.

## Custom media

Use `/config/plazanx2/wallpapers/` (PNG or JPEG up to 3840×2160), `music/` (WAV 48 kHz PCM16 or Ogg Opus), or `sfx/` (short 48 kHz PCM16 WAV). From Appearance, choose the named assets or Default/None, and use Refresh media after adding files to the SD card. A local `menu.opus` in `/config/plazanx2/` is the Default music. See [media instructions](docs/MEDIA.md) for precise formats and limits.

## Build and installation

Development source only for now; **This is a development build; native compilation and host tests do not establish physical Switch 2 compatibility.** The final target is a drop-in hbmenu.nro replacement, never an hbloader or firmware replacement. Do not copy a build over the root loader until separate NRO startup/exit/re-entry is physically verified; keep an original backup. A tester reported a hang/black screen returning to the loader in 0.2.0; do not install Plaza as a replacement for the root hbmenu until physical exit and re-entry tests pass. Use the [ounce-devkit](https://github.com/ouncebrew/ounce-devkit) toolchain including libounce, OunceVK, devkitA64, the original upstream portlibs, opusfile and glslangValidator. Build from the repository root:

```sh
export DEVKITPRO=/opt/devkitpro
make -f switch2/Makefile
```

Output `build/nro/nro/hbmenu.nro`. For a cautious first hardware test, copy a test build under `/switch/PlazaNX2.nro` and launch it from an independently working homebrew menu. Test app launch and settings before considering replacing `sdmc:/hbmenu.nro`; keep a backup of the original. Do not change any firmware or NAND. The standard [ounce-hbloader](https://github.com/ouncebrew/ounce-hbloader) uses the SD root `hbmenu.nro`; a test NRO does not change it.

## Visual previews

Run `python3 tests/preview_styles.py /tmp/plaza-previews` (C compiler and Pillow) to render the actual menu draw routines using sample icons and host fonts. This is a geometry/style preview, not a physical console screenshot. Design references: [Switch HOME menu](https://www.nintendo.com/fr-ca/whatsnew/que-sont-les-points-or-my-nintendo-voici-comment-les-echanger-pour-obtenir-des-rabais-sur-les-achats-numeriques/), [Switch 2 HOME menu](https://www.hobbyconsolas.com/noticias/nintendo-switch-2-explica-serviran-todos-iconos-menu-home-nueva-consola-gameshare-noticias-nso-mucho-1456403), [Wii U system menu](https://en-americas-support.nintendo.com/app/answers/detail/a_id/1700/~/how-to-set-up-the-tv-remote-function), [3DS HOME menu](https://www.n-europe.com/news/home-menu-themes-now-available-for-3ds/), [Wii Channels](https://share.m.nintendo.com/en-US/US/tracks/2528a95b-30a7-4750-9347-e5608b853ed6). No reference artwork is redistributed.

## Validation and credits

Native ARM64 build with pinned libounce 20261127 and OunceVK 20261123.1 completed. Host unit tests cover all combinations of five styles, 1–3/automatic rows, 4–8 columns and three spacings, aligned icon hit-testing, paging, PLZ1 preference migration and PLZ2 recovery, direct folder shortcut routing, safe organization, sorting/hiding helpers, bounded media discovery, validated filenames and WAV decoding. Version 0.1.0 was launched successfully by a physical Switch 2 tester, while 0.2.0 reported an exit/return problem. A reproducible worker shutdown race is fixed in 0.3.0 (1,000 immediate exit cycles plus 100 early-task cycles passed on host). Cleanup now joins background tasks and releases render-owned CPU resources before graphics shutdown. Physical exit/re-entry remains unverified. Debug phase markers go to /config/plazanx2/exit.log only; no root loader or system files are written by the diagnostic. A physical console is required to validate the GPU presentation, input, software keyboard, audio and actual launch/return flow. Do not confuse these host tests with a hardware release.

Original [nx-hbmenu](https://github.com/switchbrew/nx-hbmenu) and ounce-hbmenu contributors retain credit. [ISC license](LICENSE.md) preserved; upstream licenses and source notices remain intact. NanoSVG is zlib-licensed. Independent software, not affiliated with Nintendo.
