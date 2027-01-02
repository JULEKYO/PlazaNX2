# Update Center: read-only local release review

The dedicated dashboard exposes verified metadata from the ordinary SD package
`sdmc:/switch/Plaza-NX2/Plaza-NX2.nro` and an explicitly supplied extracted release
in `sdmc:/switch/Plaza-NX2/update-inbox`.

Use A to refresh. Reads and hashing run on the existing background worker.
The dashboard reports the observed package version, file size and SHA-256,
and the candidate's version, matching digest and recorded source commit when
the complete manifest is valid. Identical and different bytes are distinguished.
Missing, invalid, changed or unreadable files are explicitly reported.
The on-card package version is not a claim about the currently running image.
Manifest matching proves consistency, not a publisher signature or authorization.
No network query, downloads, stage/apply, executable replacement, save or system
writes are available through this dashboard. Existing legacy update controls
are separate and unchanged.

The dashboard is a separate typed virtual app, stable ID 0x504c0006, registered
after Controller Manager. It is discoverable in All Applications and search,
can be favorited, moved to a virtual folder, manually placed or pinned to Home,
and can be assigned to the toolbar (action 17, toolbar format v6). Earlier
registered identities, v1-v4 organization records and v1-v5 toolbar records
remain readable. Back returns to the originating menu; the dedicated route
cannot open the legacy update/staging screen.

Host tests cover all menu palettes, first-time/missing-manifest status,
valid/changed/same bytes, repeated refresh, and unchanged on-card files. Host
CPU and actual Mesa GLES recording also cover All -> pin -> refresh -> Back,
Home restart, toolbar assignment/open and search result launch without legacy
update navigation or system action. Native hardware performance and operation
require subsequent console validation.
