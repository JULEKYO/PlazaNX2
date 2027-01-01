# Startup library scan (R39)

The persisted Plaza library is loaded before the scanner starts. Its entries,
virtual folder memberships and favourites remain available while the background
check runs. A cached ordinary NRO can be selected immediately, but the normal
loader handoff still requires a current valid path and NRO header. Cached game
inventory is not evidence that a game is launch-compatible or still exists.

## Quick startup versus Full Refresh

Normal startup and resume use the **quick** scope. It checks `/switch`, the
user's `/roms` library, `/Games`, and documented BreRun/relink library roots
(`/nx2-relink`, `/iz2s/modules/nx2-brerun`, `/nx2-brerun/games`, `/nx2`).
The `/switch` traversal already includes its BreRun/relink subdirectories;
they are not scanned twice. Standard BreRun hbmenu shortcuts created directly
under `/switch` remain ordinary NROs. A shallow SD-root candidate pass is capped
at 256 entries; it never enters unrelated root directories. Each known root
has an independent 2,048-entry budget so a large root does not starve the next.

Quick scope skips protected system, save, profile and cache paths and common
nested application resource directories (assets, shaders, audio, fonts, etc.).
A manual **Full Refresh** retains the bounded exhaustive SD scan and may find
ordinary NROs or game archives outside the startup scope. It still excludes
protected paths. A capped, partial, missing or unavailable scan never silently
erases saved rows or user organization. Current recognition and validated
metadata freshness are tracked separately from cached display metadata.

The normal scan remains on a worker; the render thread consumes at most 32
immutable results per tick. The discovery-dirty flag allows the caller to
checkpoint newly discovered entries to Plaza's own existing library config
at a safe time. No game, save, technical file or user artwork is changed by
scanning.

## Host evidence

`tests/test_quick_startup.c` creates 10,100 unrelated/resource/technical fixture
files, ordinary NROs, a standard shortcut, and NUP inventory in an uppercase
`ROMS` folder. On this fixture:

| Scan | Visited entries | Directories opened |
|---|---:|---:|
| Quick startup | 12 | 6 |
| Full refresh | 10,015 | 9 |

Tests also cover a cached library immediately visible before scanning,
new and removed files, an independently capped large root, and an unavailable
SD root preserving the saved library. These are source/host traversal counts,
not physical Switch 2 startup timing or FPS measurements.
