# Optional components and homebrew catalog

## Status

Independent C11 source prototype; tested on Linux only. It is not a
finished Store screen, device service, network downloader, compatible NRO
installer or runtime plug-in system. No external application was installed
or launched, and no existing save or user configuration was touched.
Native console compilation, FAT power-loss tests and integration with the
launcher's worker/UI are still required.

## Real catalog source

Ouncebrew publishes the actual Switch 2 package manager [HPAK](https://github.com/ouncebrew/hpak)
(GPLv3; keep it separate from the ISC launcher), with [releases](https://github.com/ouncebrew/hpak/releases)
and the [package repository](https://github.com/ouncebrew/hpak-repo).
The [publisher implementation](https://github.com/ouncebrew/hpak-repo/blob/main/tools/publish.py)
documents the generated repository JSON fields, version-addressed payload
location, SHA-256 and exact size. Public indexes:

- https://hpak.ouncebrew.org/core/repo.json
- https://hpak.ouncebrew.org/community/repo.json

Read-only HTTPS requests succeeded on 1 January 2027, using certificate
validation, no redirects and a 2 MiB response cap. The exact downloaded
core JSON (11,094 bytes, SHA-256
`f0f69c94508c983c356359f5e9afb2813753934f2ffef7db419720b286528e91`)
and community JSON (32,795 bytes, SHA-256
`3e9b41140de1ad8f362c354ee8889700bcf6e8618b898933791db5c4ca4e87ff`)
were parsed by this adapter: 9 + 22 entries, zero rejected, zero conflicting;
24 NRO, 2 ZIP, five other assets. These are catalog records, not hardware
compatibility tests. No payload was downloaded. Snapshot files are not
included in the source contribution. Actual catalogs vary over time.

HPAK 1.0.3 is published upstream. Its package metadata describes a loader
introduced in 1.0.2; the main NRO is deliberately hidden. Do not infer the
public launch path from the main payload name. A future ordinary HPAK
handoff must use an existing, validated user-selected loader application.

## Independent catalog adapter

`src/addons/hpak_catalog.h`:

- `plz_hpak_index_url` returns the exact official index per repository.
- `plz_hpak_parse` validates bounded JSON and refreshes one repository,
  preserving the previous catalog on structural failure. It consumes only
  the known schema fields; arbitrary install paths, deletion instructions,
  dependency scripts, and external source URLs are ignored.
- Exact HTTPS payload URL must equal the official version-addressed
  directory plus validated filename. Size and lower-case SHA-256 are required.
  Exact duplicate records merge; conflicting same-ID/version offers are
  separately marked and cannot pass verification. No automatic newest-version
  choice is made.
- `plz_hpak_matches` searches title/name/author/description and category,
  ASCII case-insensitively with intact UTF-8 bytes for other scripts.
- `plz_hpak_verify` validates an already-downloaded regular file against
  the selected exact size and hash, rejecting symlinks and conflict rows.
  A matching hash proves equality with the catalog, not authenticity of
  arbitrary publisher code or device compatibility.
- JSON is capped at 2 MiB, entries at 512, nesting at 32. Descriptive fields
  preserve valid UTF-8 and are truncated at codepoint boundaries; control
  and bidirectional override characters are normalized. Bad required row
  values are rejected and counted for the most recent refresh.

Catalog metadata is untrusted display data. Do not follow instructions
embedded in names, descriptions or unknown fields. Actual supported
installation remains the job of the separately installed upstream
manager until a device-tested, explicit, safe installer exists. In
particular, HPAK's root ZIP extraction and package deletion directives
are **not** implemented or mirrored here. A direct download requires a
future asynchronous TLS transport, explicit user selection and confirmation,
payload format validation, and a per-package protected installation plan.
No arbitrary system or save writes.

## Original Plaza data add-on format

`src/addons/addon_package.[ch]` is an original data-only optional component
container. It has no dynamic code loader and does not execute programs.
Optional resources currently include artwork, data, or documentation.
An inactive package consumes zero active resource loads. It is deliberately
not a substitute for NRO packages or an Ultrahand plugin ABI.

The deterministic `PLZADDON1` archive is a canonical LF text header followed
by raw concatenated file bytes:

```
PLZADDON1
id example
version 1.0
name Example
description Optional data
target nx2
depends base@1.2
file <decimal-size> <lower-case-sha256> assets/data.bin
end
<raw file bytes>
```

Dependency rows are optional, at most eight, before file rows. There are
1–64 unique member paths. File data are capped at 64 MiB total. Names,
versions and member components use bounded safe ASCII. The parser rejects
absolute paths, dot segments, backslashes, trailing dots, uppercase names,
duplicates, file/directory prefix conflicts, invalid lengths, changed
content, truncation, and appended bytes.

Unlike extracting a ZIP, the virtual archive is stored as one immutable
generation. A resource is read by an exact validated member name using
`plz_addon_read`; no file is extracted to a source-controlled path. The
storage root on console is fixed to `sdmc:/switch/Plaza-NX2/addons`. Each
ID has immutable whole-archive-SHA generations plus a bounded active state.
Host developer tests require an absolute root and reject symlink ancestors.
The caller must serialize changes; concurrent external mutation of the
owned directory is outside this single-writer prototype's guarantees.

- `plz_addon_inspect` validates all member contents and returns full
  archive hash, ID, version, name, description, dependencies, offsets.
- `plz_addon_install(root, path, exact_sha, confirmed)` requires explicit
  approval and exact whole-archive checksum, verifies dependencies,
  copies exclusively into a staging file, revalidates the bytes and
  commits a new immutable generation without replacing a preexisting file.
  A preexisting unknown staging or corrupt generation causes an error.
- `plz_addon_state`, `plz_addon_active_info`, `plz_addon_list` provide
  bounded installed state accounting, including disabled/removed/error
  states. A missing root is an empty list and does not cause writes.
- Enable, disable, reversible uninstall and rollback require confirmation.
  Uninstall only clears the active pointer; it retains all package bytes
  so restoration is possible. Permanent removal of retained bytes is not
  implemented. State transitions use Plaza's FAT-aware config transaction
  (fully flushed primary, backup, temporary candidate; no overwriting
  unknown reserved files).
- Dependencies must be active and exact version; nested dependencies are
  checked with a 16-level/64-node budget, cycle detection and checksum
  validation. Disabled dependencies prevent resource use; no dependency
  is automatically installed or enabled. Check operations are synchronous
  and must run on a worker, not on the render thread.
- An active metadata pointer does not itself execute or activate external
  code. The eventual module consumer should hold verified resource state
  or cache opened assets; avoid re-reading archives each frame.

## Host commands and tests

From the repository root after copying the independent source files:

```sh
cc -std=c11 -pedantic -Wall -Wextra -Werror -O2 -Isrc/core -Isrc/addons \
    src/addons/addon_package.c src/core/sha256.c tests/test_addon_package.c -o /tmp/test-addon
/tmp/test-addon
cc -std=c11 -pedantic -Wall -Wextra -Werror -O2 -Isrc/core -Isrc/addons \
    src/addons/hpak_catalog.c src/core/sha256.c tests/test_hpak_catalog.c -o /tmp/test-hpak
/tmp/test-hpak
cc -std=c11 -pedantic -Wall -Wextra -Werror -O2 -Isrc/core -Isrc/addons \
    src/addons/addon_package.c src/core/sha256.c tools/addonctl.c -o /tmp/addonctl
```

The Python authoring tool creates a new package only and prints the digest:

```sh
python3 tools/pack_addon.py data-dir sample.plzpkg --id sample --version 1.0 \
    --name Sample --description "Optional data"
/tmp/addonctl inspect sample.plzpkg
/tmp/addonctl install /absolute/isolated/addons sample.plzpkg --confirm-sha EXACT_DIGEST
/tmp/addonctl list /absolute/isolated/addons
/tmp/addonctl remove /absolute/isolated/addons sample --confirm
/tmp/addonctl rollback /absolute/isolated/addons sample --confirm
```

Strict host tests and ASan/UBSan pass (LeakSanitizer cannot operate under
the executor's tracing sandbox; detect_leaks=0, no leak result asserted).
An end-to-end synthetic author → inspect → install → list → remove → rollback
workflow passed. Tests include paths, duplicate members, SHA mismatch,
missing/disabled/transitive/cyclic dependencies, source/destination symlink
rejection, corrupted active generation, existing staging conflict and
unmodified synthetic save bytes. Live index parser checks also passed.

## Device-screen integration

Advanced → Store & add-ons opens a three-tab, palette-aware screen. L/R
switch catalog, inbox and installed tabs; D-pad selects, ZL/ZR page;
touch buttons mirror controls. On Catalog, Y opens a local abstract
keyboard and Minus changes the category. Press X to read current local
index files. Save the two official index JSON files under
`sdmc:/switch/Plaza-NX2/store/core.json` and
`sdmc:/switch/Plaza-NX2/store/community.json`. Catalog browsing operates
on these saved snapshots, not automatically fetched data; missing and
invalid snapshots are explicit. Source code does not bundle catalog
metadata or third-party payloads.

A separate data add-on inbox accepts existing .plzaddon or .plzpkg files
in `sdmc:/switch/Plaza-NX2/addon-inbox/`. In Inbox, A previews the
complete package hash split into two visible lines, exact archive size,
version, description, member/dependency counts and whether an active
generation already exists. Confirm A to install data; B cancels. Installed
tab provides A toggle, Y reversible removal, + rollback, each with a
separate confirmation. The previous installed state and package digest
are revalidated before mutation. New preview results consume the current
input frame, preventing the same button press as the result from
silently confirming installation. Limits: 128 inbox files, 64 installed
IDs, 4096 inbox entries examined. Partial results are reported.

All file reads, hashing, list generation and state transactions run on a
dedicated bounded worker thread. It exists only while the screen is
open. Rendering receives owned snapshots and does no package filesystem
I/O. Busy operations block extra mutations, not frame presentation.
Thread joins on close/exit; a bounded in-progress filesystem operation
must finish. No live performance claim is made.

Catalog + requests an ordinary handoff to an existing official HPAK
1.0.3 loader, following explicit confirmation. Its [actual tagged
source](https://raw.githubusercontent.com/ouncebrew/hpak/1.0.3/hpakldr/source/main.cpp)
reveals startup migration/removal of old direct NRO files and automatic
download of missing run payload. Therefore Plaza checks both exact
published [release-asset hashes](https://github.com/ouncebrew/hpak/releases/expanded_assets/1.0.3),
requires the installed `switch/hpak/run/hpak_main.nro`, rejects duplicate
root/nested loader copies, legacy bin/NRO, staged main.new and other
direct lowercase .nro entries that this upstream loader would remove.
Unknown/different releases remain manual. Only a fresh verified
ordinary library entry can be handed to the existing loader interface;
loader/main files and both HPAK directories are stamped during exact hash
verification and rechecked immediately in the ordinary loader callback.
This catches observed changes, not malicious concurrent mutation in FAT timestamp granularity.
no arguments beyond its normal NRO path. Plaza does not obtain a new
HPAK binary, trigger download, modify another app's configuration or
automatically start the external manager. Once the user opens HPAK,
its own subsequent network/installation behavior belongs to that
separate upstream application.

Focused host recording with actual worker threads passes all three tabs,
search, canceled preview, changed package rejection, confirmed install,
disable, reversible remove, rollback, six palette geometry checks and
preserved synthetic save. The HPAK precondition helper is tested with
synthetic fingerprints only (never embedded in a production build).
Full launcher host recording tests drive Advanced → Store → inspect →
confirm → remove → rollback, with native-style lifecycle and no game
launch. Actual console execution, HPAK handoff, device FPS, installed
NRO compatibility, package installation from online catalogs and
FAT power interruption remain unverified.
