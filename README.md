# Plaza-NX2 — complete rewrite

This branch is the fresh implementation requested 2027-01-01. It does not contain the previous launcher, menu, renderer, or patches. The old branch remains recoverable through main/history until the new launcher is physically tested. The same repository and optional user-provided local SFX/audio choices are retained. The complete specification is [docs/MEGAPROMPT-2027-01-01.md](docs/MEGAPROMPT-2027-01-01.md).

## R1: foundation, not a release

- A new standalone portable C library model stores stable SD-relative application and unverified NUP inventory paths, virtual folders, membership, favourite and hidden flags, and bounded sizes. Rescan updates metadata without losing organization. Deleting a virtual folder never deletes or moves its contents. This core performs **no filesystem operations**.
- Native launcher platform adapter, actual render, saved config, real discovery UI and audio are not implemented yet in this rewrite. Prior launcher code and previous test results are not counted as new implementation.
- No save data, game files, firmware, hbloader or system storage are modified. A BreRun save remains owned exclusively by the original authorized backend, same installation, game identity, method, account and active slot.
- Only a documented ordinary homebrew loader launch interface will be used. No DRM/security bypass, unsupported syscall or fabricated FPS, game launch, overlay or compatibility.

## Run actual current host unit tests

```sh
make test
make test-sanitize
```

This tests the new C core only. There is no compiled NRO or physical Switch 2 acceptance yet. Final root hbmenu.nro replacement is intended after separately launched physical stability testing and a verified original backup; underlying loader remains unchanged.

## Next milestones

1. Versioned atomic config persistence with save-protection tests and new read-only discovery.
2. Dedicated Switch 2 platform adapter entry/exit resource lifecycle, followed by real build and controlled separate NRO tests.
3. Six distinct clean menu layouts and navigation; virtual folder UI, favourites, theme and local music/SFX.
4. Supported backend-generated NRO shortcuts, game inventory, accurate system data; overlay only if documented runtime supports it.
5. Native NRO, recovery and install ZIP; verify launch/exit, save preservation and actual hardware quality.
