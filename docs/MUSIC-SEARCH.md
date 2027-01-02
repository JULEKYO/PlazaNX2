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
