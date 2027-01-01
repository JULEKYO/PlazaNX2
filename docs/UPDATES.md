# Update Center — scope (2027-01-01)

Requested for Plaza-NX2, NX2 BreRun and official kaiHEN.

- Plaza: check only the project release page/API; show installed and latest
  version separately, stage a verified release separately from the live NRO,
  with explicit user confirmation, backup, and recovery. No updates during
  game/launch. A successful download is not an installed update.
- [NX2 BreRun official releases](https://github.com/byizmysh/nx2-brerun/releases):
  v1.3, released 28 December. The user currently reports v1.2. Do not require
  an upgrade for Plaza. When available, use BreRun's own R3 → Y updater; wait
  for backend recovery first. Preserve existing installation, profiles, paths
  and data; user verifies backup before changing version.
- [Official kaiHEN releases](https://github.com/ouncebrew/kaihen/releases):
  latest observed 1.0.0, 29 December 2026, commit fc233a0. This release's notes
  warn about changes needed by many existing launchers. Confirm the user's
  exact fork, loader and version; do not compare a fork/datestamp to semver as
  though they were interchangeable. Introduce release notification and official
  notes first, not automatic system/boot-file replacement.
- Offline failure, unknown installed versions, missing checksums, upstream
  API errors, incompatibility and prereleases must be explicitly distinguished.
  Never expose tokens, keys, saves, title history or device identifiers.
- No Nintendo firmware update, hidden system changes, save migration or
  automatic modification of another app's configuration.

This is the scope document, not a finished updater. Native HTTPS and secure
staging require implementation and verification before any installation claim.
