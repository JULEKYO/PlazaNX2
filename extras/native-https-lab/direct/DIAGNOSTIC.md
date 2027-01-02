# Standalone native HTTPS metadata diagnostic (R52)

**Optional test executable only, not part of Plaza's default build.** No automatic networking, updater installation, downloads, account, token, game/system/config-file writes or local installed-version inspection. This is a separate text-console NRO with two explicit button steps: A reviews the exact request, then A confirms. B declines without network. Only three fixed public latest-release metadata queries at `api.github.com:443` are permitted (Plaza-NX2, NX2 BreRun, kaiHEN). GitHub receives the ordinary network address; no local identifiers, paths or private content are sent.

The existing direct worker uses official pinned libounce TLS/HTTP service wrappers; the preexisting R47 link probe was compile/link verified in CI. The new NRO source and separate build recipe are supplied here; this new program has not yet been target-compiled, linked or executed on a console in this lab. Do not equate host recording tests with working Switch 2 networking. Native service access, trust roots, DNS, NIFM/firmware and error behavior remain device-test gates. No live network was opened in tests. No fallback to HTTP or certificate bypass; if a platform or GitHub framing differs, the worker fails closed.

## Console UX

- A reviews request list; A again explicitly approves one check. B cancels review and returns offline. + exits normally.
- While running, the screen shows actual worker stage, current source, and number of request attempts finished (not fake percentage or remaining time). UI polls atomically without network calls. There is no automatic retry, background scheduling, or parallel network owner.
- B requests cancellation; + requests cancellation followed by exit. The app retains the worker and socket/SSL ownership, shows waiting status, and joins only after terminal service teardown. OS-driven app exit also cancels/joins. Synchronous native service IPC may fail to honor its nominal deadline; no guarantee of instant exit on hardware. Never close services underneath in-flight work.
- Results show verified stable release tags or specific failed stage: socket/SSL initialization, DNS setup/resolution, TCP connection, TLS context/verification setup/handshake, HTTP write/read/framing or release metadata validation. Each successful provider can display separately; cancelled runs discard all results. These are failure stages, not invented diagnosis or raw credential/error contents. No installed version comparison is asserted or inferred. A requests fresh review, B returns offline, + exits.

## Build only if explicitly wanted

Use the official pinned Switch 2 devkit (same CI used by existing `Makefile.native-ssl`, explicit `libounce 20261127-1`, not Switch 1 libnx). This separate recipe never runs the NRO during build:

```sh
dkp-pacman -Q libounce | grep -Fx 'libounce 20261127-1'
make -f Makefile.native-release-diagnostic
```

Output `build/direct-native-release-diagnostic/PlazaNX2-HTTPS-metadata-diagnostic.nro`. It is not hbmenu. If a valid build is produced, optionally copy only that NRO into an independent `/switch/PlazaNX2-HTTPS-metadata-diagnostic/` folder on the user's existing authorized homebrew setup. Never replace Plaza or the loader. User chooses whether to launch and explicitly authorize the metadata check; no network on start. To remove, delete only this optional test NRO. No updater/install capability.

## Host evidence

```sh
python3 extras/native-https-lab/direct/test_diagnostic.py
ASAN_OPTIONS=detect_leaks=0 PLZ_HOST_SANITIZE=1 python3 extras/native-https-lab/direct/test_diagnostic.py
make test-native-https-lab
```

The first command compiles actual console UI + actual native worker against synthetic recording SDK declarations/hooks and POSIX wrappers; execution opens no network, account or real files. 13 cases pass: initial offline/decline/approved stable tags, certificate rejection, verify-bit rejection, socket init rejection, invalid HTTP, invalid release metadata, partial results, DNS cancellation, cancel/exit, OS stop joined, console init failure. Exact request count and cleanup assertions, explicit stage output, discarded results, no path/token requests, and no new files in synthetic working directory. ASan/UBSan results independently verified, with LeakSanitizer disabled because execution environment prohibits ptrace-based leak checks. Original strict parser framing/all truncations/upper bounds and worker tests still pass; worker tests now inspect terminal stage reports and mixed result handling. The SDK calls are stubs in these runs, not physical connectivity. The new target's actual AArch64 link and NRO packaging are pending native CI.

Source/architecture justification and signed SDK evidence: [existing direct worker README](README.md). Relevant primary sources are [official libounce SSL API](https://github.com/ouncebrew/libounce/blob/00c83479fa023404d71736eaa9afe95fbfc303e8/nx/include/switch/services/ssl.h), [resolver](https://github.com/ouncebrew/libounce/blob/00c83479fa023404d71736eaa9afe95fbfc303e8/nx/include/switch/runtime/resolver.h), [console API](https://github.com/ouncebrew/libounce/blob/00c83479fa023404d71736eaa9afe95fbfc303e8/nx/include/switch/runtime/devices/console.h). No change to production updater or main launcher.
