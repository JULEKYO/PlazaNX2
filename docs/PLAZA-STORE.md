# Plaza catalog (offline source index)

The default Store tab is independent of HPAK. Its curated catalog of 24 projects is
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

The index stores no third-party executable or copyrighted artwork and no
download links. Switch 1 is documented upstream for the twenty-three non-KaiPlayer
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
