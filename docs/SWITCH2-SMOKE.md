# Native Switch 2 smoke

This target is deliberately a separate diagnostic NRO, not hbmenu.nro, a release, a game launcher, or the final GUI. It displays the real portable session's SD discovery progress, recognized ordinary NRO and NUP-inventory entries, and persisted-config load status. It offers D-pad paging, X rescan, and PLUS return to the existing loader. No launch, NUP execution, in-game overlay, title injection, firmware edits, loader overwrite, or save writes are implemented here.

## Verified API and toolchain

- Official libounce release 20261127 (commit `00c83479fa023404d71736eaa9afe95fbfc303e8`) provides the actual consoleInit/consoleUpdate/consoleExit routines, public `PrintConsole.consoleInitialised` guard, padConfigureInput/padInitializeDefault/padUpdate/padGetButtonsDown, and appletMainLoop. The console renderer uses libounce's framebuffer implementation; actual device initialization still needs a hardware trial. See [console header](https://github.com/ouncebrew/libounce/blob/20261127/nx/include/switch/runtime/devices/console.h), [console implementation](https://github.com/ouncebrew/libounce/blob/20261127/nx/source/runtime/devices/console.c), [Switch 2 framebuffer](https://github.com/ouncebrew/libounce/blob/20261127/nx/source/display/framebuffer.c) and [fsdev implementation](https://github.com/ouncebrew/libounce/blob/20261127/nx/source/runtime/devices/fs_dev.c) (lstat aliases stat because SD FAT has no symlinks).
- [Official build rules](https://github.com/ouncebrew/libounce/blob/20261127/nx/switch2_rules) require libounce rather than Switch 1 libnx; use the provided Switch 2 CPU flags, `-mtp=soft -fPIE`, libounce's specs and static library.
- [Official ounce-devkit](https://github.com/ouncebrew/ounce-devkit/tree/707bcc9f2ce4042bd34eff03b6d3f7eb2670aa2b) offers a signed package repository installer and Docker recipe. Use the actual authorized SDK, no private firmware files or patched licensing checks.

Linux/WSL with installed official device SDK:

```sh
export DEVKITPRO=/opt/devkitpro
dkp-pacman -Q libounce
# Expected reviewed package: libounce 20261127-1
make -f Makefile.switch2
sha256sum build/switch2-smoke/PlazaNX2-smoke.nro
```

Container route on a machine with authorized Docker and sufficient disk:

```sh
git clone https://github.com/ouncebrew/ounce-devkit.git /tmp/plaza-verified-devkit
git -C /tmp/plaza-verified-devkit checkout --detach 707bcc9f2ce4042bd34eff03b6d3f7eb2670aa2b
docker build -t plaza-verified-devkit /tmp/plaza-verified-devkit
docker run --rm -v "$PWD:/src" -w /src plaza-verified-devkit sh -ec '
  dkp-pacman -Q libounce | grep -Fx "libounce 20261127-1"
  "$DEVKITPRO/devkitA64/bin/aarch64-none-elf-gcc" --version
  make -f Makefile.switch2
  sha256sum build/switch2-smoke/PlazaNX2-smoke.nro
'
```

That Docker recipe downloads current signed dependencies from the SDK's own repositories; the libounce version check refuses an unreviewed newer package. It does not claim a bit-identical compiler image. If the expected package is no longer served, use the official archived package and revalidate the toolchain before changing the version.

## Optional CI, no costs/release

GitHub's [billing documentation](https://docs.github.com/en/billing/concepts/product-billing/github-actions) states standard hosted compute is free for public repositories; larger runners and storage can have separate costs. The inactive draft `ci/switch2-smoke-workflow.yml` uses standard ubuntu-24.04, manual dispatch, contents read-only, no publication, and retains no artifact by default. A workflow_dispatch workflow must be present on the default branch to be discovered; the clean rewrite now lives on main. A controlled manual build remains an option. Verify free artifact storage before retaining the optional one-day artifact. The new native-diagnostic workflow uses a standard public Ubuntu runner, read-only permissions, the official pinned SDK installer source and no artifact/cache storage. It compiles both diagnostics and records the actual installed package versions and SHA-256 digests. It is not a native hardware test, and it does not deploy or publish a release.

## Verification status and hardware checklist

Host `python3 tests/test_native_smoke.py` compiles the actual clean adapter and portable session/scanner/library with small host-only API doubles. It verifies init failure, successful recognized-file scan/rescan, normal PLUS exit, no config writes, and unchanged test file. It is not a native libounce compile or hardware emulator. No local installed devkitA64/compiler/container runtime was available; native target preflight failed correctly with the missing SDK error. Official SDK package URL probes returned access errors, so no alternate or unverified compiler/package was used.

When a native compile really succeeds:
1. Keep the existing working HBMenu at SD root and backup any existing Plaza app.
2. Copy the smoke under a fresh ordinary directory `sdmc:/switch/PlazaNX2-smoke/PlazaNX2-smoke.nro`; launch from your existing supported homebrew menu. Never replace root hbmenu.nro or the loader with this smoke.
3. Check text appears, D-pad movement, scan counts, X rescan, and PLUS return before doing anything else. Repeat at least five times, including early exit while scan is active and both handheld/dock. If initial render fails, stop and record the loader's result without modifying firmware.
4. Verify no config file writes, game changes or saves changed; only the project's config directory may be created. NUP is inventory only.
5. Result must be reported as actual console hardware testing by the owner; do not infer 60 FPS or a final visual launcher.

No NRO artifact, hardware startup, handheld/dock UI, audio or loader return has been verified here.


## Verified native diagnostic compilation
[R20 GitHub Actions run 53180808570](https://github.com/JULEKYO/PlazaNX2/actions/runs/53180808570)
successfully built both native NRO targets from commit
`ebf3a85b5dc1af4c5c801a1d5a419610c51d9d6e`, with libounce 20261127-1,
devkitA64 r31-1 and switch-tools 1.13.1-1. The build stored no artifact
and did not publish anything. Physical startup, rendering, audio and loader
return still need a separate-app device trial.

[R21 native run 53181640875](https://github.com/JULEKYO/PlazaNX2/actions/runs/53181640875) also passed the full diagnostics after adding the actual audio worker. Graphics NRO SHA-256: fc63c73d714ed823432f8df20de32c8d10682aeac3c25a816c6895f62b46de26. Still no physical hardware or stored artifact claim.
