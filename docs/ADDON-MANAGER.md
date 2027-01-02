# Add-on Manager — local Plaza data

The dedicated manager is a local-data-only view, separate from the Homebrew
Store catalog. It starts with installed package status; L/R or touch switches
between Installed data packages and Local inbox. Y opens a search keyboard.
The installed view searches names, IDs and versions; the inbox searches
filenames. Matching is ASCII case-insensitive and partial. ZL/ZR changes pages.

The worker starts only when the view is opened and is released on close.
It reads the dedicated Plaza add-on inbox and installed generation list;
it does not read remote or stored HPAK catalogs. Inbox files require explicit
inspection of the actual package and digest before the separate confirmation
to install. Existing data-only allowlists and exact state/digest checks remain
unchanged. Installed status is read from the existing package validator and an
invalid active generation is not treated as verified. Enable, disable, reversible
remove and rollback retain explicit confirmations. A filtered row remains tied
to the exact package identity, not its unfiltered array index.

This manager cannot invoke HPAK, download anything, run executable add-ons,
modify the OS, move physical application files or write game saves. These
operations are not implemented. Ordinary supported Plaza data packages are
bounded and validated by the existing package manager.

Integration entry: `plz_store_view_open_addons`; existing
`plz_store_view_tick`, `plz_store_view_command`, `plz_store_view_touch`,
`plz_store_view_paint`, and `plz_store_view_close` provide the lifecycle.
Host tests exercise actual worker reads and data-only confirmation on
synthetic packages, search identity, changed-file rejection, validation
status and CPU/Mesa render paths for all six palettes. Nintendo Switch 2
hardware performance and actual launcher route remain to be tested.
