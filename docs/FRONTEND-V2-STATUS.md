# Frontend V2 — Home catalog and service application pass

## Visual verification (actual software renderer, 1280 × 720)

| Spotify | Discord |
|---|---|
| ![Spotify disconnected Home](media/FrontendV2-Spotify.png) | ![Discord disconnected server browser](media/FrontendV2-Discord.png) |

![Spotify official account webpage QR; not an OAuth session](media/FrontendV2-Spotify-QR.png)

These are actual native paint output from `PlzPaint` and the software rasterizer. They show the truthful disconnected state; they are not mock account data or screenshots of a proprietary client.

## Shipped in this pass

- On new profiles, every built-in app is directly visible on Home. Earlier 1–11-record app-organization files migrate so unassigned built-ins become visible; existing favorite flags and user-folder membership are retained. The next explicit organization save writes the complete typed record set. New-format files retain deliberate unpins across restart. Older launcher binaries cannot read the expanded record count; preserve the configuration backup before downgrading.
- The old local Music tile ID is now the Spotify app (including existing pinned placement and toolbar assignment). Discord, Moonlight, FTP & USB and PC Runtime Manager have individually registered typed identities. There is no standalone Plaza Music entry in the built-in catalog. Local theme/background audio and the existing audio management screens are not deleted.
- Existing native Steam Library, Theme Studio, Time Capsule, File Manager, System Monitor, Homebrew Store, Controller Manager, Update Center, Add-on Manager and PC Gaming Center remain. Moonlight opens the existing verified streaming-client workflow. Native FTP uses the same guarded transfer view when enabled at build time; other builds show unavailable status. The PC Runtime Manager uses the existing runtime review workflow without replacing the read-only PC Gaming Center catalog.
- Moved the existing guarded package/store and update workflows to their Home app entries; Settings Advanced contains maintenance actions instead of application launchers. Settings Diagnostics, Storage and About no longer launch Controller Manager, File Manager or Time Capsule. The library dock still opens Emulators and the library settings still provide favorite import. Local music management remains in Audio solely for independent local system audio.
- Spotify and Discord use different original native arrangements and navigation, new Home pictograms, explicit offline states, controller and touch/mouse actions, and return to the exact selected Home tile. Spotify account help displays the existing verified public website QR, explicitly not a console sign-in or authorization challenge. No passwords, tokens, identities, fabricated music, messages, devices or playback are added.
- Monitor and transfer back-navigation respect the originating Home view. Pinned game shortcuts use recorded play recency within the existing automatic Home groups. Discovery no longer jumps the initial selection past the default app catalog.

## Dot integration boundary

The new `src/ui/service_view.h` is deliberately independent of provider credentials, HTTP and streaming. It presently renders only unconnected service state. To enable real account-backed screens, Dot needs a user-approved, sandboxed provider session service; it should expose bounded read-only snapshots and capability flags, with explicit confirmed command intents for approved playback or social operations. Provider credentials and PKCE secrets must never enter renderer state, screenshots or SD theme files.

For Spotify, use provider-authorized redirect and callback architecture, playback/device capabilities, actual track metadata/artwork and real progress. The static official-page QR is not a pairing flow. For Discord, only approved identity/social interfaces and their grants may provide server/friend/message/voice state. The existing desktop prototypes are untouched. Steam Guard challenge generation and secure native login are not supplied by this frontend pass; keep the existing website shortcut accurately labeled. No unsupported QR, fake successful sign-in, simulated provider playback, or user-token login is implemented.

Still pending: full live service views backed by these interfaces; network status feed, live authentication, streaming and installation hardware acceptance; separate supported Ultrahand native overlay adapters and `.ovl` build targets; any remaining style/theme, emulator settings and app polish from the V2 brief. Existing 15-console rooms, art and prior theme layouts are retained, not newly redesigned in this change. No physical Switch 2, production provider service, overlay runtime or emulator execution is claimed tested.

## Checks

- `make test-frontend-v2-native`: compiled real native launcher with recording SDK stubs; new profile has all 15 typed Home apps, no standalone Music tile, renders Spotify and Discord, returns to exact selected tile, no loader/system launch (75 frames).
- `test_service_view`, `test_virtual_apps`, `test_home_view`, `test_virtual_folders`, `test_direct_drag`, `test_library_view`, `test_game_library`, `test_organization`, `test_console_art`, `test_rom_view`, `test_rom_catalog`: PASS. Includes legacy organization migration, new-format unpin persistence, bounds checks for all six theme palettes and controller/touch routing.
- `make test-console-rooms`: PASS (existing rooms, list/grid, touch and empty states).
- `make test-store test-update-dashboard`: PASS (existing guarded store/package and update review module host tests). These do not prove network installation on hardware.
- Rendered the three native screens above and inspected at 1280 × 720. No invented backend data is used.

The large pre-V2 CPU/GPU recording suite contains historical route scripts and pin-file assumptions (the old Music tile, old Advanced menu positions, compact v1–v3 organization serialization). Those scripts need migration to the new catalog and settings paths; the focused V2 target is an additional separate acceptance check, not a claim that the full older suite passes.

The first full CPU legacy run passed startup/error/tutorial and Steam-account shortcut scenarios, then failed at the former Music tile route. The account and local-music-group fixtures were migrated to Audio → Manage local music. A subsequent focused run (`PLZ_ACCOUNT_ROUTE_ONLY=1 python tests/test_native_graphics.py`) passed all startup/error/tutorial, Steam account, local music account, and real decoded music grouping scenarios. The remaining full historical CPU/GPU suites have not been re-run to completion.
