# Update Center — scope (2027-01-01)

Requested for Plaza-NX2, NX2 BreRun and official kaiHEN.

- Plaza: check only the project release page/API; show installed and latest
  version separately, stage a verified release separately from the live NRO,
  with explicit user confirmation, backup, and recovery. No updates during
  game/launch. A successful download is not an installed update.
- [NX2 BreRun official releases](https://github.com/byizmysh/nx2-brerun/releases):
  v1.3, released 28 December. Do not require an upgrade for Plaza; preserve any existing supported installation. When available, use BreRun's own R3 → Y updater; wait
  for backend recovery first. Preserve existing installation, profiles, paths
  and data; verify a backup before changing version.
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

## R12 implementation status
The Settings menu now has a dedicated Updates screen, reachable via PLUS, then
Updates. It lists all three components, official source URLs, installed/latest
versions and explicit unknown or error states. X performs a release check only
if the native HTTPS transport was built and can initialize; A on BreRun
requests ordinary handoff to the user's existing standard BreRun NRO (never
passes update flags or changes its configuration). No component is automatically
installed or replaced. Native installed-version discovery remains pending.

The optional C libcurl transport checks fixed GitHub API endpoints, rejects
redirects, keeps peer/hostname verification enabled, caps response size and
time, and requires asynchronous DNS. The bounded JSON parser rejects foreign
sources, duplicate relevant fields, drafts, prereleases and malformed payloads.
It does not interpret release notes as instructions. Host parser/comparison
fixtures, 12 C test binaries, ASan/UBSan and controller recording-stub tests pass.
The actual host curl diagnostic compiled; the live API is returning HTTP 403
rate-limit errors from this cloud IP, so live release retrieval is NOT passed.
The independently browsed official release pages are source evidence only.

Native optional build: use actual installed Switch libcurl portlib compile and
link flags with `PLZ_RELEASE_CURL=1 PLZ_CURL_CFLAGS=... PLZ_CURL_LIBS=...`
in `Makefile.graphics-switch2`. The libounce [socket API](https://github.com/ouncebrew/libounce/blob/00c83479fa023404d71736eaa9afe95fbfc303e8/nx/include/switch/runtime/devices/socket.h)
provides the documented initialization/cleanup. Do not disable certificate
validation or supply untrusted roots. Missing transport is shown explicitly.
The target SDK and TLS portlibs are not installed here, so no native compile,
device HTTP request, download or installation has been verified. Secure Plaza
update staging and platform version detection remain outstanding.
