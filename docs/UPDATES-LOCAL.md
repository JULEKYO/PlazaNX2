# Plaza-NX2 local update staging and offline rollback

## Exact supported input

Only the separate Plaza-NX2 application at
`switch/Plaza-NX2/Plaza-NX2.nro` is managed. Root `hbmenu.nro`, system
software, kaiHEN, BreRun, configurations, assets and saves are not changed.
The graphics diagnostic CI package is version-addressed by source commit.
Its actual package recipe is `ci/package_device_test.py`.

The project's [official release page](https://github.com/JULEKYO/PlazaNX2/releases)
had no public releases when checked on 2 January 2027, so this is not an
online latest-release installer. Use a user-supplied, already extracted
official Actions artifact with:

- `BUILD-COMMIT.txt`: exact 40-character lower-case source commit on one LF line.
- `SHA256SUMS.txt`: one strict line consisting of 64 lower-case hexadecimal
  digest characters, two spaces, `switch/Plaza-NX2/Plaza-NX2.nro`, and LF.
- `switch/Plaza-NX2/Plaza-NX2.nro`: bounded ordinary application file.

There is no ZIP extraction, network download, automatic update check or
signature claim in this component. Verify the digest/commit independently
against the artifact source before approving. Manifest equality does not
prove that the user-supplied file is authentic. The candidate must contain
a valid bounded `NRO0` extent, `ASET` version zero, disjoint asset ranges,
an exact 0x4000-byte NACP with uncompressed titles, and a recognized
Plaza name/publisher and nonempty printable version. Accepted names:
Plaza-NX2 Test, Plaza-NX2, PlazaNX2; publishers: Plaza-NX2 or JULEKYO.
These self-described identity fields are an additional check, not a
cryptographic signature or proof of console compatibility. Current CI
uses Plaza-NX2 Test / Plaza-NX2 / 0.1.0; the commit and digest distinguish builds,
not the generic NACP version. Files are capped at 8 MiB, matching the CI
package bound. Older/unknown NRO identity is refused rather than overwritten.

## Stage-only API on the device

`src/updates/local_update.[ch]` provides:

- `plz_lu_probe(sd_root, package_root, &probe)`: read-only validation of
  both exact current and candidate image, and candidate commit.
- `plz_lu_stage(sd_root, package_root, &approved_probe, confirmed)`:
  demands confirmation bound to both digests, exact sizes and commit,
  re-probes the package and live image before staging, makes an exclusive
  verified candidate copy, then publishes an immutable request record.
  It never writes/replaces the live executable.
- `plz_lu_status(sd_root, candidate_sha, &status)`: inspect the actual
  retained candidate, previous backup, live executable and known pending
  temporary generations, validating hashes.
- `plz_lu_apply`, `plz_lu_rollback`, `plz_lu_recover`: **offline host
  only**. Native Switch/Switch2 builds return OFFLINE_REQUIRED unconditionally.
  No in-process rename of a running NRO is attempted.

Native stage API accepts only the SD root and fixed extracted package inbox
`sdmc:/switch/Plaza-NX2/update-inbox`. The user may copy the whole
extracted artifact layout there. Open Settings > Advanced > Updates, select Plaza-NX2 and press A to open
Local Plaza package. A starts the background read-only review; the next
screen shows full old/new SHA-256, sizes, commit and both versions. Compare
the full candidate hash independently. Press A again to approve those exact
bytes for staging or B to cancel without staging. The worker revalidates the
package before writing the immutable request. A successful stage is shown
as **Staged; not applied**, never “installed” or “updated”. Re-review the
same inbox after restart to inspect its retained transaction. The native
UI never applies or rolls back. Exit, power off, and use the offline tool
below. The inbox and transaction trees are excluded from app discovery.
The other Update Center paths are unchanged.

## Actual offline SD-card update helper

The independent Python 3 standard-library-only tool
`tools/plaza_update.py` is intended for a Windows/Linux/macOS computer
with an already-mounted removable SD. No admin permissions, third-party
packages, Unity, network or console access is needed. The same transaction
format is handled by the optional C host diagnostic `tools/plaza_updatectl.c`.
The Python helper's Linux behavior and interoperation are tested; real
Windows/macOS/FAT execution has not yet been verified.

**Power off the console, remove its SD card, and use one writer only.** Do
not use this helper against a card mounted by the console. Stop other
programs modifying these paths. A staged update can be applied without
any online service. Use full paths (the example drive letters are placeholders;
replace them with your actual SD and extracted artifact paths).

```powershell
py -3 plaza_update.py probe --sd "E:\" --package "C:\Downloads\Plaza-artifact"
```

The output includes exact current SHA, candidate SHA and source commit.
Compare the candidate hash with the verified artifact information. If they
are correct, explicitly stage:

```powershell
py -3 plaza_update.py stage --sd "E:\" --package "C:\Downloads\Plaza-artifact" --confirm-current OLD_SHA --confirm-candidate NEW_SHA --confirm-commit COMMIT
py -3 plaza_update.py status --sd "E:\" --request NEW_SHA
```

If staged on the console previously, skip the stage command and use the exact
new SHA shown by the request. The live executable remains unchanged until
this explicit offline action:

```powershell
py -3 plaza_update.py apply --sd "E:\" --request NEW_SHA --offline-confirm
```

Status now says applied to the removable card, not device runtime verified.
Eject the card cleanly, insert it into the powered-off console, and launch the
separate Plaza NRO through the ordinary homebrew loader. The root hbmenu is
not modified. If the new build is defective, remove the card again and run:

```powershell
py -3 plaza_update.py rollback --sd "E:\" --request NEW_SHA --confirm-previous OLD_SHA --offline-confirm
```

If power/transfer interruption left the live executable **missing** after
backup rename, the status reports recovery-required. With the exact
previous digest from the known staged request, explicitly recover:

```powershell
py -3 plaza_update.py recover --sd "E:\" --request NEW_SHA --confirm-previous OLD_SHA --offline-confirm
```

Recovery does not overwrite unknown or changed live bytes. When a conflict
is reported, leave the retained transaction in place and inspect it; the
helper will not delete or overwrite an unrecognized file.

## Transaction model

All staged content is under the exact app-owned hidden folder
`.plaza-update/<candidate SHA-256>/`. The retained candidate is named
`candidate.bin`, not another visible NRO. `request` is the canonical
PLZUPD1 record (commit, full old/new hashes and sizes, fixed app path).
Neither is silently overwritten. A repeat identical pending request may
be accepted idempotently; reusing an already resolved, conflicting or
partially unknown request is refused.

Offline apply first copies the candidate to a vacant, checked temporary
file, flushes it, revalidates the old live image, then renames old live
to vacant `previous.bin` and promotes the verified temporary into the
vacant live path. It leaves original candidate and previous bytes retained.
Rollback copies exact previous into a new temporary, moves current new
to vacant `displaced.bin`, then promotes exact prior. Recovery is possible
when live is missing and verified previous is present, even if a known
install/rollback temporary remains.

Regular-file and path validation reject symlinks/reparse points in the
desktop helper; native FAT has no symlink support. No unknown reserved
file is overwritten or removed. Readable current/previous/candidate hashes
and the known request determine state rather than a guessed phase flag.
Every file copy is revalidated. File data are flushed; POSIX helper also
syncs directory metadata, but the Python Windows helper cannot provide
portable directory fsync. FAT two-rename replacement is not one atomic
operation across power loss. Explicit recovery and retained prior bytes
address the interruption gap; actual FAT power-loss behavior and concurrent
external mutation are not established. The design assumes an exclusive
offline single writer. A failed stage may leave an incomplete transaction;
it must not be automatically cleaned or treated as complete.

## Verification

Strict C11/pedantic/Wall/Wextra/Werror source, tests and CLI build.
ASan/UBSan focused test passes; LeakSanitizer disabled only in tracing
sandbox, no leak claim. Additional cross-language end-to-end CLI test:
C stage → Python apply → C rollback; Python stage → C apply → Python
rollback; Python interruption recovery. Native compile guard test proves
all executable rename methods return OFFLINE_REQUIRED, including when
confirmation flag is true. Fault fixtures cover exact checksum and source
commit; unexpected manifest path/multiple entries; bad ASET/NACP;
wrong approval; changed candidate/live; source and root symlinks; conflicting
transactions; interrupted apply and rollback; verified previous recovery;
absence of writes to root hbmenu, user config, assets and save fixtures.

Native host recording additionally exercises the actual Update Center and
background worker with synthetic NRO and manifest fixtures: approval, cancel,
changed candidate refusal, pending status after restart and no live executable
change. No physical SD, hardware execution, online download, release promotion,
or platform support outside tested Linux host was verified.
