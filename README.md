<div align="center">

# Plaza-NX2

**A customizable homebrew launcher for Nintendo Switch 2.**

[![Development status](https://img.shields.io/badge/status-active%20development-orange)](docs/STATUS.md)
[![Language](https://img.shields.io/badge/language-C-blue)](src/)
[![License](https://img.shields.io/badge/license-ISC-lightgrey)](LICENSE.md)

Plaza-NX2 aims to make your homebrew library feel like your own console dashboard: familiar layouts, personal themes, organized applications and a unified library of supported games.

<img src="docs/media/r52-six-styles-first-page.jpg" alt="Six distinct Plaza-NX2 styles rendered by the desktop test harness" width="100%">

*Actual desktop software-raster output with 500 synthetic entries; not physical Switch 2 screenshots.*

</div>

[Full Edition implementation status and outstanding device gates](docs/FULL-EDITION-STATUS.md)

## Features

| Feature | Development status |
|---|---|
| Six distinct console-inspired layouts and customizable RGB colors | Host-tested |
| Homebrew discovery, favourites, virtual folders and categories | Host-tested recursive safe-root discovery, cached quick startup, virtual folders, per-style manual/hybrid positions and direct Home hold-to-move |
| Custom toolbar | Six styles and declarative custom layouts; per-style shortcuts, feature/app assignment, original glyph selection and persistent reorder/restore, host-tested |
| NRO, NUP, NSP, NSZ and XCI inventory | Read-only header recognition and bounded NUP metadata/localized cover reading; host-tested |
| Switch 1 / Switch 2 / unknown game categories | Native NS adapter exercised against host doubles; console verification pending |
| Physical game-card guard | Host-tested exact card identity, missing/different/unknown guard, Retry/Cancel; device NS availability pending |
| Ordinary NRO launch handoff | Host-tested adapter; physical loader test pending |
| Local WAV / Ogg Opus and Vorbis / MP3 / FLAC music and sound effects | Real local library, persistent playlist, playback/seek/loop, theme music and original fallback host-tested; physical playback pending |
| Guarded SD file operations | Read-only browser by default; confirmed copy/move/rename/reversible trash of allowlisted user files, host and simulated FAT tests |
| Optional emulator library | Real local header-based catalog, search, favorites and persistent Home ROM shortcuts with explicit verified RetroArch Switch 2 handoffs; physical compatibility pending |
| Store and data add-ons | Offline official HPAK catalog snapshots, guarded HPAK handoff and confirmed local data-package staging/rollback; host-tested |
| Optional Steam desktop companion | Local manifest validation and confirmed desktop Steam URI handoff; not a Switch 2 streaming or login service |
| Host PC streaming | Verified installed Super Moonlight NX2 ordinary NRO route with explicit consent; actual stream pending |
| Local PC runtimes | Guarded ordinary NRO handoff to user-installed Butterscotch; other runtime candidates are informational |
| Developer metrics | Adjustable noninteractive overlay, system idle counters and optional GPU timer queries; native hardware observation pending |
| In-menu Update Center | Release metadata parser, local CPU update staging and offline apply/rollback host-tested; native network operation and platform-specific integrations not part of the current acceptance gate |
| Offline project history | Built-in Time Capsule with chronological exhibits and source references; original local gallery viewer |
| Optional read-only FTP transfer | Separate diagnostic build; loopback/native recording tests, real hardware pending |
| System time, battery/charging and storage | Native adapter exercised against host doubles; console verification pending |
| Declarative custom layouts and adjustable 3DS grid | Host-tested editor and persistence |
| USB mouse, Joy-Con 2 pointer and touch | Native API adapter exercised against host doubles; hardware verification pending |
| Local theme background images | Independent local PNG/JPEG wallpapers per style, preview/apply/cancel, aspect-fit and live reload host-tested; see [wallpaper inbox](docs/LOCAL-WALLPAPER-INBOX.md) |
| External fonts, additional archive metadata and supported game integration | In development |

The launcher does not include commercial games, firmware, keys or proprietary music. Startup uses a cached library and known-root Quick Scan, including /roms. A worker then checks nonstandard safe directories; the persisted directory-stamp index avoids unnecessary listings. Full Refresh remains explicit in Advanced. Discovery audit explains accepted, hidden, protected, malformed and other outcomes. Title catalog matches are advisory and never confer launch eligibility. Game and save compatibility depends on the existing supported backend. Plaza does not install game archives, change their contents or migrate existing saves.

For a custom cover, open Library tools → Information / custom icon. Copy your own PNG/JPEG to the exact displayed filename under `switch/Plaza-NX2/icons/` (maximum 256 KiB and 1024 × 1024); choose **Reload selected artwork** to recheck only that entry. Existing files are not changed by the validation worker. Invalid or removed files restore the embedded cover or generic application/game icon. No source game or NRO is changed.

Use the library context menu to rename an entry’s display label (without renaming its file), restore the original label, or change a virtual folder color and icon from eight original symbols. Folder presentation selects classic handheld folders or rounded plaza panels independently of the six menu styles. Select manual order and use Move earlier/later in Library tools to reorder entries or folders. Home displays virtual folder tiles alongside ungrouped homebrew (favourites first, then alphabetically). Games are kept in automatically generated Switch, Switch 2 or Unknown folders; a game can be pinned explicitly from Library tools. Game folders use system play history where available, with accepted launch requests as a separately tracked fallback. NUP discovery checks documented library locations and split first pieces, without modifying packages or saves.

Hold L+R while opening Plaza to enter a read-only recovery session: default visuals, no custom assets/audio, game scanning, system title service or optional pointer devices. B or PLUS exits recovery. See [device test instructions](docs/DEVICE-TEST.pl.md).

Existing compatible HBMenu `.filename.nro.star` files are imported for newly discovered ordinary NROs. Library → Import HBMenu favourites explicitly imports existing markers into Plaza. Removing a Plaza favourite does not remove a marker from HBMenu, and a normal rescan respects Plaza’s choice. See the [upstream marker convention](https://github.com/switchbrew/nx-hbmenu/blob/master/common/menu-entry.c#L574-L581).

Audio → Music source supports Default / theme and Homebrew Channel. Add your own `menu.opus` or `music.wav` and optional `homebrew-channel.opus` or `homebrew-channel.wav` to `switch/Plaza-NX2/`. The clean SD-ready candidate includes the original Quiet Orbit ambience and click in its reserved `builtin/` directory. Back up existing files before copying; custom audio takes priority. It is the last fallback in Default / theme, never a replacement for your files or the separate Homebrew Channel option.

Search across the entire indexed library using the configured Search button (default MINUS). L/R now navigate pages or scroll, never switch styles. Change styles in Settings → Appearance. Home shows folders alongside apps, supports multiple selection and virtual-only moves, and allows explicit game pins. Accessibility and Controls have their own persistent settings screens. The central settings sidebar includes Toolbar and Diagnostics, with the selected category’s actual options in the adjacent pane; X opens a confirmed, scoped default reset for Appearance, Themes, Layout, Audio, Accessibility or Controls. The appearance picker previews the actual layout geometry (cover images omitted) before applying it. Developer performance overlay reports measured paint, scan and present intervals, and GPU timer-query duration only when the supported extension is available. The separate experimental GLES3 NRO has compiled with the pinned Switch 2 SDK; physical acceleration and frame pacing are not yet verified.

## Project status

**The current main branch is under active development, not a production-ready release.** R70 passed 338 recorded host UI lifecycles and 242 real desktop Mesa GLES lifecycles. Both [native CPU CI](https://github.com/JULEKYO/PlazaNX2/actions/runs/53291491192) and [native GPU diagnostic CI](https://github.com/JULEKYO/PlazaNX2/actions/runs/53291491225) passed; archive manifests and checksums were independently checked. Physical acceptance and production packaging are still required. Do not replace your working `hbmenu.nro` with a diagnostic build.

- [Current test candidate and safety-first acceptance checklist](docs/TEST-CANDIDATE.md)
- [Development status and roadmap](docs/STATUS.md)
- [Releases](https://github.com/JULEKYO/PlazaNX2/releases)
- [Report an issue](https://github.com/JULEKYO/PlazaNX2/issues)

The earlier implementation is preserved on the [legacy branch](https://github.com/JULEKYO/PlazaNX2/tree/legacy). Older release artifacts are not builds of the current rewrite.

**Experimental GPU backend:** see [GPU renderer and safety](docs/GPU-RENDERER.md). The existing software renderer is retained as a separate fallback.

**BreRun 1.3 shortcuts:** see [explicit shortcut association](docs/BRERUN-ASSOCIATION.md). Plaza never guesses a game identity or changes BreRun save paths.

## Build and test

### Host tests (Linux / WSL)

Requirements: C11 compiler, Make and Python 3.

```sh
git clone https://github.com/JULEKYO/PlazaNX2.git
cd PlazaNX2
make test
make test-sanitize
```

Generate UI previews with Pillow installed:

```sh
python3 tools/render_menu_preview.py
```

### Switch 2 diagnostic build

Use the upstream community [ounce-devkit](https://github.com/ouncebrew/ounce-devkit) with the reviewed libounce version. Do not substitute Switch 1 libnx.

```sh
export DEVKITPRO=/opt/devkitpro
make -f Makefile.graphics-switch2
```

Expected output: `build/switch2-graphics/PlazaNX2-graphics-smoke.nro`. See [toolchain and smoke testing](docs/SWITCH2-SMOKE.md) and [graphics diagnostic controls](docs/GRAPHICS-SMOKE.md).

If you produce a diagnostic build, install it only as a **separate homebrew application** under a new folder in `switch/` on the SD card. Keep your existing launcher, loader and backups intact. Physical acceptance of the full UX, playback, system services and discovery path is still required. See the [current candidate checklist](docs/TEST-CANDIDATE.md) before testing.

## Documentation

- [Launcher architecture and session lifecycle](docs/SESSION.md)
- [Menu and appearance](docs/MENU-VIEW.md) · [Appearance settings](docs/APPEARANCE.md) · [Custom layouts](docs/CUSTOM-LAYOUT.md) · [Pointer controls](docs/POINTER.md)
- [Library and organization](docs/LIBRARY-VIEWS.md) · [Discovery](docs/DISCOVERY.md) · [Local icons](docs/LOCAL-ICONS.md) · [Config format](docs/LIBRARY-CONFIG.md)
- [Game integration and compatibility](docs/SWITCH-GAME-INTEGRATION.md) · [Physical game-card guard](docs/CARTRIDGE.md)
- [Audio](docs/AUDIO.md) · [Update Center](docs/UPDATES.md) · [System information](docs/SYSTEM-STATUS.md)
- [NRO handoff](docs/NRO-HANDOFF.md) · [Safety](docs/SAFETY.md)

## Contributing

Issues, hardware test reports and focused pull requests are welcome. Include the commit, toolchain, loader/backend version, exact steps and error message when reporting a problem. Do not include console keys, personal saves or game dumps. Keep host-test evidence separate from actual console results.

## Credits and license

See [LICENSE.md](LICENSE.md), the [DejaVu font license](licenses/DEJAVU-FONT.txt), [Japanese Noto fallback OFL](licenses/PLAZA-JP-OFL.txt) and [stb image decoder license](third_party/stb/LICENSE). The project uses the public Switch 2 homebrew ecosystem, including [libounce](https://github.com/ouncebrew/libounce), [kaiHEN](https://github.com/ouncebrew/kaihen) and supported integration with [NX2 BreRun](https://github.com/byizmysh/nx2-brerun). These are independent projects.

Plaza-NX2 is an unofficial homebrew project and is not affiliated with Nintendo. All trademarks belong to their respective owners.
