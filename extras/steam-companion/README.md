# Plaza-NX2 companion — local desktop Steam handoff prototype

Standalone Python 3.10+ application, standard library only. It reads a **user-selected desktop Steam library**, identifies conservative installed application candidates and hands a reviewed numeric AppID to the OS-registered Steam URI handler. It neither implements Steam nor talks to a Steam account. It is not a Switch 2 component and cannot launch or stream a PC game on the console.

## Usage

From a local Windows PowerShell, Linux or macOS terminal with Steam already legitimately installed:

```powershell
py -3 steam_companion.py --library "C:\Program Files (x86)\Steam" list
py -3 steam_companion.py --library "C:\Program Files (x86)\Steam" launch 123
```

On Linux/macOS, substitute `python3` and your actual library root. Add another `--library PATH` before the command for each selected library. Use a numeric AppID from your own listing, not the synthetic example 123. A path can be the library root or its direct `steamapps` folder. No auto-discovery, broad disk search, background process, HTTP listener, QR login, or credentials. Nothing writes into Steam folders. The launch command requires an interactive terminal and typing `RUN <AppID>`, rereads the same manifest, then requests exactly `steam://run/<AppID>` via the OS desktop association. Steam decides any license, sign-in or game launch; completion is not inferred from the desktop opener's return code.

The prototype intentionally accepts only matching local `appmanifest_<appid>.acf` text KeyValues, AppState with exact StateFlags 4, legal uint32 AppID, identifiable install folder in `steamapps/common`, and no direct symlink or reparse-point manifest/install folders. Duplicate IDs in different selected libraries are excluded as ambiguous. The manifest format and StateFlags interpretation are conservative desktop-client conventions, **not an official stable Steam API**. An accepted directory is evidence of local data, not evidence of ownership, authorization, complete installation, compatibility or successful launch. Some valid applications, shared runtimes, updates, malformed manifests and future schema variants may be excluded. There is no game-type classifier; a candidate can also be a tool or runtime. Bounds: at most 16 library arguments, 4096 direct directory entries total, 1 MiB per manifest, 50k tokens/file, depth24. No recursive read of games or save directories. Terminal text is escaped for control/format characters; names and metadata never enter a command. No shell is invoked by our source. An OS URI association can itself be misconfigured: use only your trusted desktop.

Manifest bytes are read with a regular-file check, no-follow/nonblocking flags where available, and file stamp checks; the latest content hash and record must match during launch revalidation. A concurrent local filesystem attacker can still race path components/Steam itself, especially on Windows where portable no-follow handles are unavailable. This is not a security sandbox for hostile disk trees or a verification of Valve-signed files. Keep selected libraries under your control.

## Verification

```sh
python3 -m unittest discover -s tests -v
```

13 isolated host tests cover valid and repeated library selection, path injection, duplicate keys/IDs, conflicting IDs, missing/incomplete installations, symlinks, bounded parsing, exact URI, explicit consent, revalidation, mocked desktop dispatch, and terminal Unicode sanitation. No actual user library, Steam installation, account, launch, stream, Windows/macOS execution or Switch 2 hardware has been tested. There are no Steam credentials or real game files in the tests.

## Official platform capabilities and the precise blockers (checked 2027-01-02)

- [Steamworks ISteamApps](https://partner.steamgames.com/doc/api/ISteamApps) documents Steam URL game-launch behavior and the `steam://run/<appid>` form; this tool does not pass command-line or query parameters. [Steam Support library management](https://help.steampowered.com/en/faqs/view/4bd4-4528-6b2e-8327) identifies the desktop installation / `steamapps/common` location. Neither source guarantees the private ACF schema.
- [Steamworks authentication](https://partner.steamgames.com/doc/features/auth) supports browser-hosted OpenID login for third-party websites to verify a SteamID. It does not turn a third-party desktop/Switch app into a Steam client, supply arbitrary account data, or transfer a Steam client session. Steamworks publisher ownership APIs have publisher/app-specific key constraints. No login, Steam ticket interception, Web API key retrieval or account linking is implemented.
- [Official Remote Play supported devices](https://store.steampowered.com/remoteplay) lists Steam Link for iOS/Apple platforms, Android/TV, Raspberry Pi, Windows, Linux, macOS and specified Meta VR devices. Switch 2 is not listed. Remote Play requires a real running Steam host and supported client. A desktop URI does not carry video, audio or input, and is not a pairing protocol. Do not promise native Steam Remote Play on Switch 2 based on this companion.
- Plaza-NX2's separately implemented optional handoff to user-installed [Super Moonlight NX2](https://github.com/davidkalil10/super-moonlight-nx2) is a different streaming system; it requires a compatible independently installed host such as Sunshine and actual hardware testing. Its Tailscale QR is not Steam account authentication. This desktop companion can be independently invoked on the PC, but no remote-control bridge, trusted authenticated LAN protocol or streaming path is bundled. No unsupported or undocumented Steam client protocol is being reverse-engineered here.

A genuine Switch 2 streaming feature still needs compatible documented host/client implementations, explicit authorized pairing, robust video/audio and input paths, and physical performance/regression tests. A user-friendly OpenID flow would need a separate approved HTTPS website and verification callback, and would prove identity only, not grant streaming. Those are independent future tasks, not hidden placeholders in this module.

## Explicit offline metadata export

The export command uses the same conservative recognition pass as `list`.
It makes a new text file at an explicit user-selected output path and never
overwrites an existing file. Example, on a desktop where your own Steam
library is already present:

```text
python3 steam_companion.py --library "/path/to/your/SteamLibrary" export --output steam-library.tsv
```

Manually copy that file into the Plaza-NX2 folder on your own SD card
(`switch/Plaza-NX2/steam-library.tsv`). In the PC Gaming Center, open Desktop
Steam library, choose View imported desktop metadata, then Read local export.
Only then does Plaza read the single bounded export file from its own folder.
Do not include the actual appmanifest files or any other Steam files.

The versioned UTF-8 snapshot contains only the UTC time reported by the desktop,
record count and per-candidate AppID and sanitized display title. Every row
means a locally observed desktop installation candidate at the time of export.
No account ID, login data, local PC paths, credentials, game artwork, saves,
manifest content, or executable files are exported. There is no live status,
ownership/classification/compatibility proof, no network or Steam sign-in,
and no console launch. The snapshot can be stale or edited. Native import
supports 512 records or 600 KiB, whichever limit is reached first; export
refuses excess entries rather than silently truncating. The category labels
are title-initial groups, not invented Steam genres.
