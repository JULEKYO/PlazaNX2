# Plaza catalog (offline source index)

The default Store tab is independent of HPAK. Its curated catalog of 33 projects is
compiled into Plaza and available immediately, even without network access,
HPAK or an SD catalog. It supports text search, categories, rows, pagination
and project details from all six themes. The optional HPAK **local snapshot**
tab and local data-only package workflows remain separate. No new package
installer, executable download, remote index import or auto-launch is added.

Source metadata reviewed from the official repositories, 2027-01-02:

| Project | Source | License stated upstream | Evidence |
| --- | --- | --- | --- |
| 2048 | https://github.com/BernardoGiordano/2048 | MIT | README, published release 1.1.0 |
| Pixel Painter | https://github.com/16BitWonder/Pixel-Painter-Switch | MIT | README and license |
| Switch Breakout | https://github.com/Justin-Credible/switch-breakout | MIT | README and license |
| Space Game NX | https://github.com/vgmoose/space-nx | MIT | README and license statement |
| KaiPlayer | https://github.com/mizuiroame/kaiplayer | MIT | README, upstream Switch 2 claim |
| nx.js | https://github.com/TooTallNate/nx.js | MIT | README and license statement |
| SuperTux Classic | https://github.com/theheroGAC/SuperTux-Milestone-2-Multi-Console | GPL-3.0 | README names Switch release 1.00 |
| OpenTyrian NX | https://github.com/theflippedbit/opentyrian-nx | GPL-2.0 | README and license |
| OpenArena NX | https://github.com/faithvoid/OpenArenaNX | GPL-2.0 | README records standalone free game |
| OpenTTD | https://github.com/rsn8887/OpenTTD | GPL-2.0 | [Port maintainer's announcement](https://www.patreon.com/rsn8887/posts/release-openttd-25174947) documents 1.01, not asserted latest |
| The Powder Toy NX | https://github.com/VelocityRa/powder-nx | GPL-3.0 | README and license |
| eBookReaderSwitch | https://github.com/SeanOMik/eBookReaderSwitch | GPL-2.0 | README, archived by maintainer 2024-12-27 |
| BookReader | https://github.com/DigitalVlad/BookReader-for-Nintendo-Switch | AGPL-3.0-or-later | README version 0.2.0 and upstream OLED test claim |
| mGBA | https://github.com/mgba-emu/mgba | MPL-2.0 | [Release 0.11.0 lists a Switch build](https://github.com/mgba-emu/mgba/releases) |
| melonDS | https://github.com/melonDS-emu/melonDS-switch | GPL-3.0-or-later | Upstream port README |
| pPlay | https://github.com/Cpasjuste/pplay | GPL-3.0 | README; latest project-level release may not contain Switch build |
| NXMP | https://github.com/proconsule/nxmp | GPL-3.0 | README and release listing |
| Switchfin | https://github.com/dragonflylee/switchfin | Apache-2.0 | README and release listing |
| vgedit | https://github.com/vgmoose/vgedit | GPL-3.0 | README and release listing |
| ConsoleEditor | https://github.com/jiangyibin/ConsoleEditor | GPL-3.0 | README description and license |
| NXGallery | https://github.com/iUltimateLP/NXGallery | MIT | README documents Switch support and release |
| ScummVM | https://github.com/scummvm/scummvm | GPL-3.0 | [Official downloads](https://www.scummvm.org/en/downloads/) list Switch package for 2026.4.0 |
| EasyRPG Player | https://github.com/EasyRPG/Player | GPL-3.0 | [Official downloads](https://easyrpg.org/player/downloads/) list Switch release 0.8.2 |
| NooDS | https://github.com/Hydr8gon/NooDS | GPL-3.0 | README documents Switch automated builds |
| Calculator NX | https://github.com/EmmmaTech/Calculator_NX | MIT | Project README documents Switch calculator; no release version asserted |
| Snakey NX | https://github.com/Teddy312/Snakey-NX | MIT | Original project README documents Switch and local play |
| SuDokuL | https://github.com/Mode8fx/SuDokuL | MIT | [Release listing](https://github.com/Mode8fx/SuDokuL/releases) names Switch 1.5 package, 2026-05-10 (not independently tested) |
| Shattered Pixel Dungeon | https://github.com/SwitchGDX/shattered-pixel-dungeon-switchgdx | GPL-3.0 | SwitchGDX source-port README; maintainer org listing 2025-01-13 |
| Mindustry | https://github.com/SwitchGDX/Mindustry-SwitchGDX | GPL-3.0 | Source-port README names Switch target, missing controller support; maintainer org listing 2025-03-02 |
| Planet Generator | https://github.com/SwitchGDX/Planet-Generator-SwitchGDX | MIT | Source-port README names Switch target; maintainer org listing 2025-01-12 |
| Pixel Wheels | https://github.com/SwitchGDX/pixelwheels-switchgdx | GPL-3.0-or-later / Apache-2.0 | Port repository identifies Switch target, separate code licenses and CC BY-SA 4.0 assets, org listing 2025-01-13 |
| MilkyTracker NX | https://github.com/retronx-team/MilkyTrackerNX | GPL-3.0 / New BSD | Port README and [COPYING](https://github.com/retronx-team/MilkyTrackerNX/blob/nx/COPYING) identify tracker and player-library licenses |
| LOVE Potion | https://github.com/lovebrew/lovepotion | MIT / zlib (upstream components) | [License](https://github.com/lovebrew/lovepotion/blob/main/LICENSE.md) and [release 3.0.2 listing](https://github.com/lovebrew/lovepotion/releases); Switch target documented |

The nine additional rows are ordinary utilities, games, creative and development
projects. Source-port rows describe the documented target only; the existence of
a port repository does not establish a published compatible binary, functional
controller support, physical performance or the latest version. All nine are
Switch 1 target documented, Switch 2 unverified. No source code, artwork,
music, binaries or external project packages were imported.

The index stores no third-party executable or copyrighted artwork and no
download links. Switch 1 is documented upstream for the thirty-two non-KaiPlayer
entries; compatibility on Switch 2 has not been tested for **any** entry by
Plaza. KaiPlayer's Switch 2 designation is the upstream's claim, not a local
verification. Unverified version numbers are not guessed. "Release listed" means an upstream release page or announcement exists, not that a compatible package has been authenticated. "Source listing" means no specific release version verified. No ROMs, firmware, game data or third-party assets are bundled; emulators are listed only as source metadata for lawful content.

The compiled-in allowlist cannot be overwritten by external JSON and has the
same integrity as the Plaza binary. It is not a signed upstream manifest and
does not authenticate binaries. Refresh still refreshes the optional local
snapshot and data-only add-on views, not a live internet catalog. It is not yet a
complete graphical storefront: featured artwork, live aggregation, signed
download metadata, executable downloads/installation, automatic update discovery
and physical Switch 2 acceptance are outstanding.

A separate host-only proof attempted explicit read-only metadata retrieval for
three pinned ordinary projects. The real requests returned HTTP 403/rate-limit
or timed out; deterministic parser, size, malformed-data and error tests
passed. There is no verified live native metadata refresh or executable
installation in this release candidate. The curated local catalog and
existing opt-in data-only package workflows remain independent of HPAK.

## Compatibility browser

The built-in Store (read-only catalog) has a compatibility filter independent
of its category and current text search. Press **+** or select the compatibility
button by touch/mouse to cycle:

- All compatibility: baseline catalog.
- Switch 1 listings: the 32 curated Switch 1 source listings, not hardware-tested.
- Switch 2 upstream listings: KaiPlayer, the recorded upstream claim only.
- Switch 2 verified (none): explicitly empty; no supported hardware-test evidence.
- No Switch 2 evidence: the remaining curated entries and raw HPAK snapshots.

Category badges count entries matching compatibility, before text search. On a
source switch the existing search and category reset while compatibility stays
selected, so the provenance comparison remains consistent. A local HPAK
package's inclusion in an index, recorded length or digest is not compatibility
verification. Details show whether the metadata came from core, community or
both local snapshots. Missing local data and empty filter results have
different explanations. The UI does not request network access or packages.

The focused host test uses the real worker, keyboard and mapped pointer hit
paths, all six theme paint hooks and the real 1280x720 raster to assert
different visible result/filter states. It does not certify physical Switch 2
input/display or third-party project compatibility.
