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
controller browsing (B cycle, A open folder, X favourite save) is now covered by the native recording-stub test. Folder editing and hardware validation are tracked below.


## Controller organization tools
Press Y or MINUS on the library view to open the context tools. Create a
virtual folder using the controller keyboard; select a folder to rename or
delete it, with an explicit confirmation defaulting to Cancel. Entries can be
moved to a selected folder, removed from a folder, hidden/unhidden or marked
favourite. Existing source paths are never altered. Name ascending/descending,
favourites-first and discovery-order sort work for the current session.
Configuration changes use the same validated Plaza-only persistence boundary.
The keyboard is ASCII-oriented; multilingual native keyboard, custom entry
names/icons, folder colors/styles and persistent manual/recent sort remain
future work. Native device testing is still required.
