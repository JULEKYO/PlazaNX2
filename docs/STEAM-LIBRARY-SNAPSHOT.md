# Imported desktop Steam Library — offline snapshot

Plaza reads no Steam account and no PC filesystem from the console. The
existing companion recognizes direct manifests in user-selected desktop
libraries and checks a conservative installed-candidate convention. The new
explicit export strictly limits data to candidate AppID, sanitized title and
reported UTC snapshot timestamp. Output is exclusive-create, local only and
does not overwrite. The user manually supplies the resulting
`steam-library.tsv`; the console only opens the single dedicated Plaza path
on an explicit Read local export action, on a separate worker.

The importer checks exact schema, UTC date, count, 32-bit ID, uniqueness,
bounded file length, strict UTF-8 and safe display characters, regular file
type and observed file-stamp consistency. Host rejects symlinks; FAT has no
symlinks. No signature or file authenticity is implied. Export data can be
stale or edited and is not ownership/current installation/game compatibility.
No network, account, login, QR, PC path enumeration, game artwork or launch
action exists in this view. The catalog is not the Steam client.

The original card grid uses category-initial groups, search by title/AppID,
real count, details, page arrows, keyboard/controller/touch input and a
reported timestamp. There are explicit missing/invalid/read-error/empty states.
The PC Gaming Center desktop information card opens this view via X or its
touch button. Standalone Steam Library is also a typed application found from All,
search, Home pin, normal virtual folders/favourites and customizable toolbar.
The alternate PC Center entry returns there on Back.

Verification: existing desktop companion tests plus explicit export with
synthetic manifests and strict no-overwrite/empty tests; C parser and worker
tests with malformed IDs, UTF-8, duplicate records, invalid date, bounds,
missing, symlink, file-change and cancel paths, six-style paint geometry.
Actual full-launcher CPU and Mesa focused host recorder enters through PC
Gaming Center, sees missing-file state, then reads local synthetic export
explicitly, searches, opens detail, returns to PC center and verifies no loader
calls or changes to export. No physical Switch 2, actual Steam account,
commercial game files or streaming performance tested.
