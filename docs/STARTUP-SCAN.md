# R41 discovery scope and startup performance

R39 reported fast startup but quick scans permanently discarded each known root after 2,048 directory entries, ignored root-level NRO files, and Full discovery/revalidation only recognized `/switch` applications. R41 fixes all three. No filesystem writes to discovered applications, game archives, saves, original HBMenu markers or protected/system directories.

## Scan scope

- **Quick:** asynchronous known roots `/switch`, `/roms`, `/Games` and documented BreRun/relink directories; plain NRO/recognized archive candidates at SD root. Every root is processed to completion incrementally, not abandoned after 2,048 entries. Common asset/resource directories are deferred to explicit Full. Protected private/system paths are never traversed, including kaiHEN, Nintendo, saves and profile trees. App-local `config`, `bin`, `plugins` can contain ordinary NROs and are allowed, while generic private root directories are excluded.
- **Background:** after Quick completes, one optional asynchronous refresh of nonstandard directories, including ordinary NROs outside `/switch`, nested folders, Unicode and spaces. Existing library/freshness from Quick is preserved. Background avoids repeating known roots and resource subtrees. Directories with untrusted names, symlinks, private/system roots are not traversed. A directory changed during traversal produces Partial, not a complete marker.
- **Full:** explicit user action, all authorized SD roots and valid NRO candidates in resource-named ordinary subdirectories. Always bypasses checkpoint. A header-recognized NRO with no metadata or missing artwork still appears. A malformed or unsupported header does not become an app. This is format recognition, not guaranteed compatibility. Ordinary NRO launch revalidates the path immediately; the documented loader has a 511-byte path maximum (longer paths can be indexed but not launched). No raw game archive launch.

## Persistent background change hint

The marker `scan-background.v1` (current binary schema `PLZSCAN2`, prior `PLZSCAN1` read only as a migration hint) is written in Plaza's own config directory only after actual background DONE and successful library persistence (or already persisted unchanged library). Existing unknown/corrupt markers are never overwritten without a valid recovery generation. The marker carries a checksum, root and saved-library identity and up to 512 safe traversed directory stamps; each has the relative path, mtime/device/inode. No directory listing is needed on unchanged restart. Stat checks happen in the worker, not input/render path. If a nested directory changes, the next Background refresh enumerates it and other nonstandard roots; known-root quick scan remains independent. The marker expires after 24 hours even if timestamps match, to accommodate coarse FAT timestamps. Missing/zero timestamp or more than 512 scanned dirs marks index incomplete; startup work remains bounded, traversal itself remains complete. New or deleted paths beyond the bounded index may need daily Background or explicit Full. Canceled/Partial scans never save a completion marker and are restarted next session, not falsely reported complete. No claim of resumable cursor across reboot, which would be unsafe on changed FAT enumeration.

## Diagnostics and limits

`plz_session_scan_diagnostics` reports typed aggregate counts; `plz_session_scan_diagnostic_at` returns at most 128 recent records, default redacted basename, opaque 64-bit identifier and actual reason, with explicit local basename toggle. `plz_session_scan_reason` reports current known entry status, intentionally hidden status, recent rejected path or protected path policy without filesystem reads. Protected/resource subtrees are reported at root only; no per-file inspection of private contents. Real library storage capacity is surfaced: full library yields CAPPED with rejected count, never falsely reports accepted. The library's actual compile-time storage limit and loader ABI remain finite. No arbitrary default global traversal-entry cap; explicit caller limit and fixed path/depth safety limits remain.

## Actual host filesystem fixture results (not device timing)

| Fixture | Quick directory entries | Background directory entries | Full directory entries |
|---|---:|---:|---:|
| Existing unrelated/resource tree with technical kaiHEN files | 12 | n/a | 10,015 |
| R41 2,400 known-root files + 8,000 nonstandard + 2,000 deferred assets + 300 protected | 2,411 | 8,014 | 12,421 with added nested NRO |
| Unchanged persisted restart | known roots only | 0 enumerated; index stat-only | only manual |

Tests verify actual Unicode/root/outside-switch NROs, a late file beyond old cap, long paths, missing artwork and malformed reasons, protected resource exclusion, accepted ordinary NRO loader path/argv with recording stub, cached intentionally hidden and capacity behavior, marker only after persistence, changed nested directory with unchanged SD-root mtime, malformed marker preserved, 520 directory traversal versus bounded 512 stamp check, actual native-style pthread queue/backpressure/cancel/generation and worker-owned marker writing. Strict and ASan/UBSan tests passed. Physical device scan latency and actual owner's SD contents remain to be verified on device.
