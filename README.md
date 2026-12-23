# PlazaNX2

**Make your Switch 2 homebrew menu yours.** An unofficial, Wii U-inspired homebrew launcher, based on the real [ounce-hbmenu](https://github.com/ouncebrew/ounce-hbmenu) Switch 2 port (upstream [07755f0](https://github.com/ouncebrew/ounce-hbmenu/commit/07755f07c4f127c1b285b38d97d3995925bdb172)). PlazaNX2 keeps the original Vulkan rendering, NRO scanner, app icons and metadata, theme support, favorites, netloader and approved homebrew loader launch flow. The standard Switch system HOME menu is not modified.

## Features in development build 0.1.0

- **Plaza grid or Classic list:** live layout switching, 4/5/6-column grid with distinct icon sizes, paging, optional app labels, controller and touchscreen navigation.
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
| ZL / ZR | Previous / next grid page |
| Minus | Original theme browser |
| Plus | Exit |

In settings, Up/Down selects a row, Left/Right or A changes it. In Library, select an app or folder first, then open R; choose a destination from the folder list for Move, or create a folder using the on-screen keyboard. Touch taps select an app and a second tap opens it; swipe horizontally to change page. Settings tabs can also be tapped. Grid preferences and media switching are available without restarting PlazaNX2.

## Custom media

Use `/config/plazanx2/wallpapers/` (1280×720 JPEG), `music/` (Ogg Opus), or `sfx/` (short 48 kHz PCM16 WAV). From Appearance, choose the named assets or Default/None, and use Refresh media after adding files to the SD card. A local `menu.opus` in `/config/plazanx2/` is the Default music. See [media instructions](docs/MEDIA.md) for precise formats and limits.

## Build and installation

Development source only for now; **the native build compiles, but this exact menu has not been tested on a physical Switch 2.** Use the [ounce-devkit](https://github.com/ouncebrew/ounce-devkit) toolchain including libounce, OunceVK, devkitA64, the original upstream portlibs, opusfile and glslangValidator. Build from the repository root:

```sh
export DEVKITPRO=/opt/devkitpro
make -f switch2/Makefile
```

Output `build/nro/nro/hbmenu.nro`. For a cautious first hardware test, copy a test build under `/switch/PlazaNX2.nro` and launch it from an independently working homebrew menu. Test app launch and settings before considering replacing `sdmc:/hbmenu.nro`; keep a backup of the original. Do not change any firmware or NAND. The standard [ounce-hbloader](https://github.com/ouncebrew/ounce-hbloader) uses the SD root `hbmenu.nro`; a test NRO does not change it.

## Validation and credits

Native ARM64 build with pinned libounce 20261127 and OunceVK 20261123.1 completed. Host unit tests cover grid geometry, selection, recoverable preferences, safe organization, sorting/hiding helpers, bounded media discovery, validated filenames and WAV decoding. A physical console is required to validate the GPU presentation, input, software keyboard, audio and actual launch/return flow. Do not confuse these host tests with a hardware release.

Original [nx-hbmenu](https://github.com/switchbrew/nx-hbmenu) and ounce-hbmenu contributors retain credit. [ISC license](LICENSE.md) preserved; upstream licenses and source notices remain intact. NanoSVG is zlib-licensed. Independent software, not affiliated with Nintendo.
