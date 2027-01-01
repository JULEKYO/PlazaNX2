# Plaza-NX2 Spotify remote companion — isolated prototype

An original, opt-in **desktop** companion for a user's personal Spotify developer app. It controls an existing authorized Spotify Connect device. It is not a Spotify player, a streaming decoder, game soundtrack synchronization, a Switch 2 NRO, or a supported public-product integration. No Spotify account, real token, API key, audio, download or device accessed during testing.

## Manual setup (personal developer use only)

1. In your own [Spotify Developer Dashboard](https://developer.spotify.com/dashboard), create/select a personal application and register the exact redirect URI `http://127.0.0.1:8765/callback` (or another unprivileged port you choose). Check your account's Web API access tier and approved users. Do not send your account password, Client Secret, authorization code, access token or refresh token to anyone.
2. Run locally with Python 3.10+ from this directory. Replace the placeholder with your own **public** developer application Client ID (not the secret, not a token). The callback must exactly match your registered URI.

   ```sh
   python -m spotify_companion --client-id YOUR_32_HEX_CLIENT_ID --redirect-uri http://127.0.0.1:8765/callback
   ```

3. Open `http://127.0.0.1:8765` in your desktop browser. Click Start Spotify authorization, then click the official `accounts.spotify.com` authorization link. Verify the provider page and consent yourself. Use the same computer that runs this loopback server. If authorization succeeds, Refresh playback state to review your active Spotify device; click Resume, Pause, Previous or Next explicitly.
4. Stop the process with Ctrl+C or Disconnect locally to forget in-memory authorization. To revoke access at provider level, remove the app in your own Spotify account's app-access settings.

No admin privileges, service installation, local firewall change, public binding or external dependency is required for the browser-link flow. Optional QR rendering uses a locally installed `libqrencode` or a separately installed Python `qrcode` package; if neither exists, the verified official link still works. No external QR service is used. **Never expose this listener through a port-forward, tunnel, or LAN binding.**

## QR and phone limitation

Official Spotify [redirect URI instructions](https://developer.spotify.com/personal/documentation/web-api/concepts/redirect_uri) require exact registered loopback URI or approved HTTPS callback. The desktop app intentionally listens only on `127.0.0.1`. The generated QR contains the same actual authorization URL as the link and is independently decoded in tests. It is **not a working phone-to-console pairing flow**: scanning from another device takes its own browser to its own loopback when Spotify returns, not to this desktop.

A future phone companion needs an explicitly approved, registered HTTPS callback and a browser/session on that phone which owns the PKCE verifier and state. A separate authenticated, encrypted user-approved console-to-companion pairing channel could send only control intents and minimal approved state; Spotify credentials stay with the trusted companion, not in console SD configuration or logs. Neither HTTPS infrastructure nor a user-approved app callback is supplied here; this is the exact blocker for independent console QR sign-in. No unauthorized proxy, credential relay, shared Client Secret or public server has been added.

## API behavior and constraints

Primary docs as of 2027-01-01:

- [PKCE flow](https://developer.spotify.com/personal/documentation/web-api/concepts/authorization-code-pkce-flow): single-use high-entropy state, S256 challenge, code exchange at official token endpoint, verifier held only in process. No client secret.
- [Playback status](https://developer.spotify.com/personal/documentation/web-api/reference/get-information-about-the-users-current-playback): request only user-read-playback-state.
- [Playback controls](https://developer.spotify.com/personal/documentation/web-api/tutorials/control-playback): request user-modify-playback-state; Resume/Pause PUT, Next/Previous POST. Commands go to existing active eligible Spotify device, not local audio. No playlist mutations or library scanning.
- [Refresh tokens](https://developer.spotify.com/personal/documentation/web-api/concepts/refresh-tokens): refresh before expiry; retain previous refresh token when response omits replacement; clear on rejected credentials. Only read GET is retried once after authorization-expiry refresh. Player writes never retried automatically; after any write outcome the active-device review is invalidated.
- [Access tiers](https://developer.spotify.com/personal/documentation/web-api/concepts/access-tiers) and [User Management](https://developer.spotify.com/personal/documentation/web-api/concepts/user-management): Personal tier is for personal, non-commercial projects, currently the app owner plus up to five approved other users. App owner requires Premium; playback commands require eligible Premium user/device and correct scope. Disallowed users and missing Premium can yield 403. Broad public product distribution requires approved Business tier, not just shipping a Client ID; no business access/approval is assumed.
- [Spotify Developer updates](https://developer.spotify.com/personal/blog/2026-12-08-updates-to-spotify-for-developers): newer Personal/Business distinction supersedes old Development Mode terminology. Official local playback SDKs for supported desktop OS/browser are distinct from Web API; no supported native Switch 2 Spotify playback runtime was established, so this code does not stream or reproduce protected music.
- [Playback command reference](https://developer.spotify.com/personal/documentation/web-api/reference/start-a-users-playback), [Pause](https://developer.spotify.com/personal/documentation/web-api/reference/pause-a-users-playback), [Next](https://developer.spotify.com/personal/documentation/web-api/reference/skip-users-playback-to-next-track), [Previous](https://developer.spotify.com/personal/documentation/web-api/reference/skip-users-playback-to-previous-track): 204 acknowledges command; no proof of audible result. Device identifier is included only after active-device review and a fresh check, so a change between initial review and command prevents writing. Explicit Refresh reads current actual state afterward.

No real provider request performed during development. Real transport uses exact official HTTPS endpoints, TLS trust verification, no HTTP redirects, no ambient proxies, bounded response reads, timeouts and Retry-After enforcement. A recognized 403/404/429 is shown in fixed redacted language. No automatic account polling or player command. Private-session track metadata suppressed; only ephemeral title/artist/device display, no album art fetching, audio or telemetry upload.

## Security model

- Default and only supported binding is numeric loopback IPv4. Local browser POST requires exact Host and Origin plus random CSRF token. Cross-origin frames/resources denied, no CORS, no referrers, no external scripts, no external image endpoints.
- Only one OAuth request pending at a time; PKCE state expires after five minutes, verified with constant-time comparison, duplicate callback parameters rejected, state consumed once before exchange. Callback 303 returns to a clean local URL without rendering authorization code. A mismatched state never contacts provider.
- Access/refresh token strings, OAuth verifier, provider HTTP response, device ID and callback queries are not included in logs, pages or exception messages. Token objects and requests suppress their meaningful repr. Tokens live in memory only; Python doesn't guarantee memory zeroization against a local process with arbitrary access, crash dumps, or compromised OS.
- Local companion has no external transport listener and is not a production authentication service. No credential storage, password prompt, third-party credential extraction, or public auth endpoint implemented.

## Discord scope clarification

Discord's [official OAuth2 documentation](https://docs.discord.com/developers/topics/oauth2) defines specific scopes, including identify / other explicitly granted metadata, and messages.read for local RPC with access restrictions; broad privileged scopes may require approved partner access. OAuth authorization is not general permission to automate a user's Discord account or messages. The [Discord self-bot policy](https://support.discord.com/hc/en-us/articles/115002192352-Automated-User-Accounts-Self-Bots) prohibits automation of ordinary user accounts outside sanctioned OAuth/bot APIs. Approved Social SDK integration and bot installations are different supported mechanisms. No Discord credential or chat access, bot creation, or selfbot functionality is contained here.

## Test

From this directory:

```sh
python -m unittest discover -s tests -v
```

12 tests pass on the development host: RFC7636 known vector; loopback configuration and official URL/endpoint allowlist; state/expiry/duplicate/replay/denial; exact PKCE exchange; scope rejection; active-device review/change/restriction/private-session guard; refresh and read retry; no automatic player write retry; rate limit; malformed/oversize transport redaction; real local QR generated via installed libqrencode and independently decoded by installed ZBar; actual loopback HTTP flow with synthetic provider responses, Host/Origin/CSRF checks, escaped metadata, no secrets exposed and disconnect. QR decoder test requires local QR and ZBar libraries; no raw provider response, callback code or token printed. No real Spotify account, production network/TLS endpoint, Windows or Switch 2 runtime was tested.
