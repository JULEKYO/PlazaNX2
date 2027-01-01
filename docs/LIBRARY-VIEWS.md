# Library views
The portable view controller rebuilds bounded indexes over the existing library.
All, Homebrew, Games (unverified NUP inventory), Favourites, Hidden, Folders
and per-folder filters are separate. Switch 1, Switch 2 and Unknown games are
additional filters, from fresh provider evidence only (never file extension). Name, favourites and discovery sorts
preserve stable selection by identity where the entry is still visible.
Virtual membership, hide and favourite commands update the in-memory library;
the existing session persistence boundary remains responsible for disk writes.
No game or homebrew path is renamed/deleted. NUP inventory does not imply a
supported launch action. The host test verifies all of these paths; native
controller browsing (B cycle, A open folder, X favourite save) is now covered by the native recording-stub test. Full folder editing and hardware validation remain pending.
