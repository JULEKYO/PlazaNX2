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
