# Virtual ROM Home shortcuts
The Emulators library's ZR “Pin” now creates a distinct virtual library item on
Home; the existing six layouts, virtual folders, favourite star and manual
positioning operate on its stable `rom:<64 lowercase SHA256 hex>` identity.
This hashes the catalog's case-folded canonical SD path, not game contents; the
main library never records the physical ROM path as an executable. A renamed or
moved file is a different identity. No icon artwork is invented: the fallback
explicitly says ROM / artwork unknown. ROMs do not enter Switch game categories.

Library codec PLZLIB08 is emitted only when virtual ROM shortcut records exist;
readers still accept PLZLIB01–07 with their original meanings. The existing
on_home flag means active pin for ROMs, independent of user folder membership.
Unpin retains the dormant record, favourite, alias, folder and manual position;
re-pin restores them. Main-library organization is authoritative and mirrored
to separate ROM preferences when the Emulators screen opens. Existing
ROM-only pins migrate only after their IDs are discovered in the catalog; an
explicit main-library unpin remains authoritative across a stale preference
generation or full reindex. The new reader retains ordinary source-only v1–7
encoding whenever no ROM record exists.
Existing config backup/CRC protection applies. Older releases cannot read
v8; back up the config directory before downgrading, and use the newer reader.
Neither preference file changes physical game files.

A opens the exact stable ID in the optional emulator panel. A linked compatible
core must be freshly verified by hash with the ordinary loader argv mechanism;
otherwise show the existing picker or error. The second explicit A confirms
experimental launch. Missing or renamed ROMs show an exact-identity retry/return dialog, with no
other catalog entry eligible as a substitute. Missing/changed cores, cancellation and
unrecognized formats never reach the direct content loader. Cartridge/digital
title services are never called for ROM shortcuts. No game save changes.

Evidence: strict host codec/navigation/placement tests include dormant slot
persistence and folder exclusion; native recording uses synthetic homebrew/core
fixtures only. Physical Switch 2 launch, audio, timings and emulator compatibility
remain unverified. Custom ROM cover selection and content-ID relocation are
not implemented.
