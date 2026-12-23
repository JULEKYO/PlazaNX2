# PlazaNX2

**Make your Switch 2 homebrew menu yours.** An unofficial, Wii U-inspired homebrew launcher, based on the real [ounce-hbmenu](https://github.com/ouncebrew/ounce-hbmenu) Switch 2 port (upstream [07755f0](https://github.com/ouncebrew/ounce-hbmenu/commit/07755f07c4f127c1b285b38d97d3995925bdb172)). PlazaNX2 keeps the original Vulkan rendering, NRO scanner, app icons and metadata, theme support, favorites, netloader and approved homebrew loader launch flow. The standard Switch system HOME menu is not modified.

## Features in development build 0.2.0

- **Five selectable menu styles:** glossy Wii U Plaza, flat Switch, rounded Switch 2, compact 3DS software grid, and Wii channel tiles. All are original, console-inspired designs rendered by the native menu, not copied system assets.
- **Grid or original Classic list:** 4–8 columns, 1–3 rows or style-specific automatic rows, three spacing levels, centered equal-size icons, paged navigation and optional labels. Switch styles default to one row; Wii and 3DS to three rows; Wii U to two.
- **More appearance controls:** light/dark, three gloss levels, five accent choices and live customization. All preferences survive restarts, including migration of the 0.1.0 settings.
- **Personalization:** four accent presets plus existing theme colours. Choose your own wallpaper, Ogg Opus menu music and WAV click sounds on the console. Change them live, adjust music volume, or turn the media off. Original theme browser remains available with Minus, including custom theme assets. No console restart is needed to change these settings.
- **Organize the library:** create folders, move NROs or complete homebrew packages into folders, hide or reveal folders, sort by name A–Z/Z–A or author, and refresh. Favorites stay prioritized. Organization only operates under `sdmc:/switch`; moving requires a destination and explicit confirmation, never overwrites existing files, and does not delete apps.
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

In Appearance (L), choose Menu style with Left/Right or A, then scroll through icon sizing, rows, spacing, colour mode, gloss and media settings. Up/Down selects a row. Select Original classic for the unchanged upstream linear layout. In Library, select an app or folder first, then open R; choose a destination from the folder list for Move, or create a folder using the on-screen keyboard. The dedicated L3 shortcut or + Folder touch button opens the folder name keyboard directly. The grid footer also has Show hidden and Hide/Unhide touch buttons. To restore a hidden folder, press R3 to reveal it, select it, then hold ZL and press R3 to unhide it. Touch taps select an app and a second tap opens it; swipe horizontally to change page. Settings tabs can also be tapped. Grid preferences and media switching are available without restarting PlazaNX2.

## Custom media

Use `/config/plazanx2/wallpapers/` (1280×720 JPEG), `music/` (Ogg Opus), or `sfx/` (short 48 kHz PCM16 WAV). From Appearance, choose the named assets or Default/None, and use Refresh media after adding files to the SD card. A local `menu.opus` in `/config/plazanx2/` is the Default music. See [media instructions](docs/MEDIA.md) for precise formats and limits.

## Build and installation

Development source only for now; **the 0.2.0 native build compiles, but this new version has not yet been tested on a physical Switch 2.** Use the [ounce-devkit](https://github.com/ouncebrew/ounce-devkit) toolchain including libounce, OunceVK, devkitA64, the original upstream portlibs, opusfile and glslangValidator. Build from the repository root:

```sh
export DEVKITPRO=/opt/devkitpro
make -f switch2/Makefile
```

Output `build/nro/nro/hbmenu.nro`. For a cautious first hardware test, copy a test build under `/switch/PlazaNX2.nro` and launch it from an independently working homebrew menu. Test app launch and settings before considering replacing `sdmc:/hbmenu.nro`; keep a backup of the original. Do not change any firmware or NAND. The standard [ounce-hbloader](https://github.com/ouncebrew/ounce-hbloader) uses the SD root `hbmenu.nro`; a test NRO does not change it.

## Validation and credits

Native ARM64 build with pinned libounce 20261127 and OunceVK 20261123.1 completed. Host unit tests cover all combinations of five styles, 1–3/automatic rows, 4–8 columns and three spacings, aligned icon hit-testing, paging, PLZ1 preference migration and PLZ2 recovery, direct folder shortcut routing, safe organization, sorting/hiding helpers, bounded media discovery, validated filenames and WAV decoding. Version 0.1.0 was launched successfully by a physical Switch 2 tester; 0.2.0 still needs a hardware test. A physical console is required to validate the GPU presentation, input, software keyboard, audio and actual launch/return flow. Do not confuse these host tests with a hardware release.

Original [nx-hbmenu](https://github.com/switchbrew/nx-hbmenu) and ounce-hbmenu contributors retain credit. [ISC license](LICENSE.md) preserved; upstream licenses and source notices remain intact. NanoSVG is zlib-licensed. Independent software, not affiliated with Nintendo.
