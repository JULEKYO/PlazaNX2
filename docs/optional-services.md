# Optional services and external runtimes

## Host PC streaming — implemented handoff

Open Settings > Advanced > Host PC streaming. The tool looks only at known upstream installation filenames for Super Moonlight NX2. It shows missing/unreadable/unmatched entries and recognized candidates, actual self-reported version and local SHA-256 prefix. This is recognition, not cryptographic upstream authentication. Install the trusted NRO yourself from the upstream release.

Actual upstream releases and build declarations:
- https://github.com/davidkalil10/super-moonlight-nx2/releases
- https://github.com/davidkalil10/super-moonlight-nx2
- https://github.com/davidkalil10/super-moonlight-nx2/blob/main/src/rust/build.py (production NACP title)
- https://github.com/davidkalil10/super-moonlight-nx2/blob/main/src/rust/nro/Makefile (NACP publisher)

Documented paths probed: /switch/moonlight-nx2/moonlight-nx2.nro, /switch/moonlight-nx2.nro, /switch/moonlight-nx2/super-moonlight-nx2.nro, /switch/super-moonlight-nx2.nro. Only matching production NACP title and publisher (sanitized by existing reader), bounded valid NRO/ASET and complete local hash become candidates. Worker scans only when explicitly opened/refreshed, up to 128 MiB per NRO; cancellation is checked during hashing. Controller/touch selection asks if the user trusts their installed source and agrees to exit Plaza. Confirmation checks the selected generation, same path/content SHA; changed or missing file disallows launch. A final same-file size/stat/path/header recheck occurs in the existing ordinary NRO loader callback after cleanup. Because the ABI takes filenames, not open handles, this is not atomic against a concurrent malicious file replacement. No custom arguments or raw process hooks. Normal library freshness and loader availability still apply. Build or loader acceptance does not verify actual stream functionality.

Use the streaming client to pair with Sunshine on your host computer: https://github.com/LizardByte/Sunshine . Pairing is separate; Plaza never reads host configuration, credentials or private keys. Upstream documents H.264 fallback for reported AV1 startup/decoding issues. Its Tailscale QR is optional network authentication, not Steam login. A host PC is required; this is not local native PC game execution.

## Capability matrix (as of Jan 1, 2027)

| Feature | Actual primary source / mechanism | Plaza status and blocker |
|---|---|---|
| Super Moonlight NX2 | Upstream link above; actual Switch 2 NRO and Sunshine pairing instructions | Local source recognition + explicit ordinary handoff tested on host fixtures; Switch 2 stream untested |
| Steam Remote Play | https://partner.steamgames.com/doc/features/remoteplay | Valve's supported clients are distinct. No verified console-native Steam login/library/frontend; remote streaming alternative above |
| Steam game library | https://partner.steamgames.com/doc/webapi/iplayerservice | Requires authorized API access and visible game details; no credential storage/extraction implemented, not claimed compatible |
| Streamgator | Exact name researched, no primary-source Switch 2 backend verified | Super Moonlight alternative exists; no invented Streamgator launch API |
| Spotify remote control | https://developer.spotify.com/personal/documentation/web-api/concepts/authorization-code-pkce-flow and https://developer.spotify.com/personal/documentation/web-api/tutorials/control-playback | Requires registered application, redirect, user scope consent, eligible account and active Spotify device; separate browser PKCE companion is possible, not implemented |
| Spotify local audio | https://developer.spotify.com/business/documentation/web-playback-sdk | Web Playback SDK needs supported browser runtime and eligible accounts; no console-native authorized audio decoder was established; local player is independent and uses files only |
| Discord | https://docs.discord.com/developers/topics/oauth2 and https://docs.discord.com/developers/discord-social-sdk/development-guides/setting-rich-presence | Official OAuth/Social SDK and supported client required. No account or selfbot integration; third-party presence plugin https://github.com/Pyro1992/switch2-discord-activity does not implement full chat and is not installed |
| Ultrahand C menu | https://github.com/ppkantorski/Ultrahand-Overlay and https://github.com/ppkantorski/nx-ovlloader | Existing C binding untouched; separate ounce/libultrahand builds use existing loader. Optional status package below source-validated, hardware test pending |
| Local PC executable emulation, upscaling or frame generation | No verified runtime in this integration | No fake native PC game compatibility, FPS multiplier or arbitrary OS hooks |

## Optional Ultrahand read-only status package

Optional source package in extras/ultrahand/Plaza-NX2-Status/. It is an UltraScript package, not a compiled C overlay, and does not replace or configure Ultrahand, nx-ovlloader, any key combination or kaiHEN plugins. Its documented table and polling fields display live firmware, kaiHEN, Ultrahand, loader, system volume, brightness and airplane-state values from the existing runtime; existing clock/status widget is requested, not a fabricated temperature sensor. No scripts, startup/exit hooks, file writes, downloads, process control, system changes or credentials.

Requirements: user already has official Switch 2 Ultrahand 2.7.0 or above. Copy only Plaza-NX2-Status folder to /switch/.packages/ (if already exists, preserve existing user data); open existing Ultrahand menu and navigate to Packages manually. No auto-install, no binding changes. New package can be removed separately without touching overlay loader. Verified syntax from upstream documentation:
- https://github.com/ppkantorski/Ultrahand-Overlay/wiki/Package-Reference
- https://github.com/ppkantorski/Ultrahand-Overlay/wiki/Command-Reference

This project supplies original small read-only table source. Runtime placeholder values and actual visibility/widget behavior require real Ultrahand hardware test; static lint does not emulate interpreter. Native C++ overlay is a separate libultrahand ABI and would need pinned official toolchain and hardware validation; current package avoids loading new binary into overlay process. No C-button hooks or keyboard takeover.

## QA

Portable source test, native worker thread model and controller/touch/paint bounds test passed. Native recording-stub regression exercises seven streaming scenarios: missing, consent canceled, canceled verification, unavailable loader and modified SHA result in zero requests; loader rejection produces exactly one request and zero accepted handoffs; success produces one ordinary accepted handoff. No actual Moonlight binary downloaded or executed, only synthetic NRO fixtures. Original source/device files remain untouched by the scan except existing launcher metadata persistence on successful launch. ASan/UBSan focused worker/view tests run with LeakSanitizer disabled under ptrace. Actual Switch 2 hardware and service login are not verified.
