# Plaza-NX2 — complete rewrite

This branch is the fresh implementation requested 2027-01-01. It does not contain the previous launcher, menu, renderer, or patches. The old implementation is preserved on the legacy branch. The same repository and optional user-provided local SFX/audio choices are retained. The complete specification is [docs/MEGAPROMPT-2027-01-01.md](docs/MEGAPROMPT-2027-01-01.md).

## R12: new menu surfaces, per-style color editor and ordinary NRO handoff (not a release)

- A new standalone portable C library model stores stable SD-relative application and unverified NUP inventory paths, virtual folders, membership, favourite and hidden flags, and bounded sizes. Rescan updates metadata without losing organization. Deleting a virtual folder never deletes or moves its contents. This core performs **no filesystem operations**.
- A separate [bounded read-only scanner](docs/DISCOVERY.md) now connects recognized NRO and unverified NUP candidates to the new library. [Versioned config persistence](docs/LIBRARY-CONFIG.md) is actual host-tested file I/O with validated rolling backup, no moves or writes to discovered game paths. New [session lifecycle](docs/SESSION.md) integrates load/scan, blocks stale NRO paths and unverified NUP from launch. A [native libounce smoke target](docs/SWITCH2-SMOKE.md) uses actual controller/console APIs; the host control-flow test uses explicit platform doubles. Native SDK compilation and hardware remain unverified. The new [six-style draw-command core](docs/MENU-VIEW.md) renders real layout primitives and exposes custom RGB overrides. Host preview is rendered from the same C draw functions with sample icons; a controller-operable color editor now has its own draw view and per-style versioned settings with tested backup recovery. A new [native graphics diagnostic](docs/GRAPHICS-SMOKE.md) binds six styles, palette editing and ordinary NRO handoff to a real software RGBA renderer, tested via host platform doubles. A separate [library view controller](docs/LIBRARY-VIEWS.md) and [bounded WAV mixer](docs/AUDIO.md) pass host tests; controller category browsing and favourite persistence are now host integration-tested; folder editing, installed title provider and native audio output remain pending. A host-tested [ordinary NRO handoff boundary](docs/NRO-HANDOFF.md) rejects stale or inventory-only entries and uses the documented next-load ABI via the platform adapter. Prior launcher code and previous test results are not counted as new implementation.
- No save data, game files, firmware, hbloader or system storage are modified. A BreRun save remains owned exclusively by the original authorized backend, same installation, game identity, method, account and active slot.
- Only a documented ordinary homebrew loader launch interface will be used. No DRM/security bypass, unsupported syscall or fabricated FPS, game launch, overlay or compatibility.

## Run actual current host unit tests

```sh
make test
make test-sanitize
```

This tests the new C core only. There is no compiled NRO or physical Switch 2 acceptance yet. Final root hbmenu.nro replacement is intended after separately launched physical stability testing and a verified original backup; underlying loader remains unchanged.

## Switch game integration

See [verified scope and compatibility boundaries](docs/SWITCH-GAME-INTEGRATION.md). Both generations belong to the same library. Header-only NSP/NSZ/XCI inventory, typed installed-title records and evidence-driven category filters are host-tested. Actual installed-title enumeration and game metadata still need the native provider. A format alone never proves a game can run. The new [in-menu Update Center](docs/UPDATES.md) has actual controller navigation, fixed official release catalogs and strict optional TLS transport; no silent installs. Native TLS is not yet demonstrated and the cloud API rate limit blocked live retrieval.

## Next milestones

1. Integrate the tested versioned config and read-only scanner into the new launcher; physical save-protection checks remain outstanding.
2. Compile the new Switch 2 smoke target with pinned official libounce and perform controlled separate NRO startup/exit testing; develop actual graphics/loader adapter thereafter.
3. Six distinct clean menu layouts and navigation; virtual folder UI, favourites, theme and local music/SFX.
4. Supported backend-generated NRO shortcuts, game inventory, accurate system data; overlay only if documented runtime supports it.
5. Native NRO, recovery and install ZIP; verify launch/exit, save preservation and actual hardware quality.
