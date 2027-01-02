# Plaza Music — local search

The built-in local player (and the separate local-player build recipe) can
search the current source, either All Tracks or My Playlist. From the first
track, press Up then A to open Search; from the controls, use the upper
Search button. Touch/mouse can select Search directly in the built-in player.
The on-screen keyboard supports partial matching of available title, artist,
album and relative filename/path, with ASCII case-insensitive comparison.
B/Done closes the keyboard; Clear restores the full view.

Search is a view-only projection of the existing indexed local tracks.
It computes a bounded original-row index map only when the query or catalog
generation changes. It never rescans the SD, changes playback, adopts a new
queue or reorders the playlist. The playing track remains identified by its
original source row and path, even if excluded by the current query. An
explicit selection uses the original row and catalog generation; the existing
worker rejects a stale or missing row. Add/remove uses the same mapping;
manual playlist reordering is disabled until Search is cleared.

The list now displays available artist and album together, with explicit
Unknown artist/album when missing. Selected/current track details and real
local artwork remain separate. No music, cover art or external streaming
service is supplied by this feature.

Host verification: real audio worker tests exercise matching, filtered source
identity, stale and missing rows, playback continuity with zero matching
rows, and generation-aware playlist reorder. Controller/touch view tests and
CPU/Mesa real painter tests exercise search/clear/empty/current-track and
exact mapped actions in all six palettes. Nintendo Switch 2 hardware execution
and latency remain unverified.

## Sort the current source (view only)

Choose the Sort button at upper right to cycle Queue order, Title, Artist and
Album. Controller users can focus Search from the first track, then Up to
Sort; the Source button also goes Up to Sort. A/touch/mouse cycles the mode.

Title uses available title (relative filename fallback); Artist uses artist,
then album, then title; Album uses album, then artist, then title. Missing
metadata sorts after present values and remains explicitly unknown. Equal
keys retain original source order. Comparison is ASCII-case-insensitive.

A bounded stable merge sort applies only to original row indices when the
query, sort setting or catalog generation changes. It never writes/reorders
the playlist or changes the playback queue. Selection follows its exact
source row across a sort within the same generation. Manual playlist
reordering requires Queue order and an empty search. The playing track's
identity, elapsed position, metadata and source order remain separate.

Tests include all four sort modes, absent metadata, stable ties, reversed
256-track playlist paged projection, original selection anchor, filtered
identity, real local PCM playback continuity, all six CPU/Mesa palettes,
and no-controller touch cycling through all sort modes. Hardware remains
untested.

## Import a local M3U/M3U8 playlist

The Import M3U button opens a separate local picker. Controller users can
focus Sort and move Left to Import; the same button works with touch/mouse.
Copy an already-authorized data-only `.m3u` or `.m3u8` file into
`sdmc:/switch/Plaza-NX2/playlist-inbox/` (create the folder yourself).
The picker lists up to 24 ordinary files, not folders or symlinks. A opens the
selected file for review. The playlist uses exact SD-root-relative local track
identities, for example:

    #EXTM3U
    Music/Example.wav
    switch/Plaza-NX2/music/Second example.flac

Only existing, decoder-probed tracks already indexed under the supported music
roots can be imported. Paths with `..`, absolute paths, URLs, other folders,
missing or invalid tracks, duplicate identities, oversized/empty files or
malformed records are rejected. The existing bounded M3U parser is reused;
UTF-8 BOM, LF/CRLF and comment lines are supported. This does not fetch files
or reveal host locations outside the SD music roots.

Review runs on the catalog worker, not the rendering or audio thread. It shows
the exact playlist identities with pages, and is read-only. Cancel is available
without touching the previous playlist or audio queue. While a track is
playing the review is allowed, but replacement is disabled; stop the track
and review again before committing. A second explicit A/Replace playlist
re-reads and currently probes all tracks and compares the complete ordered
identities to the reviewed candidate. Changed/missing/invalid results are
rejected rather than silently applying. On success only the existing atomically
saved My Playlist data is replaced, and its source is selected; playback is not
automatically started. No media file is moved, copied or modified, and no
game saves or system files are written.

Host tests cover preview during real local PCM playback, cancellation, stale
file/missing track rejects, exact persisted ordered replace, actual playback
from the replaced queue, all six CPU/Mesa UI palettes and no-controller touch
preview/confirmation on native host recording. Switch 2 hardware execution
and latency remain unverified.
