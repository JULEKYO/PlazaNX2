# Discord desktop identity lab (C11)

Independent, optional proof for Plaza-NX2. This is **not a Discord client on Switch 2**, a chat bot, or live presence. It shows the account name and, only if explicitly requested, the names of the signed-in user's servers on the user's own desktop terminal. No Discord account was used in tests.

## Setup by the application owner

1. Register an application in the [official Discord Developer Portal](https://discord.com/developers/applications). Obtain its Application ID (not the secret/token). This app does not need bot installation or bot privileges.
2. In OAuth2 redirect settings register the exact URI `http://127.0.0.1:8765/callback` and save. This fixed unprivileged loopback port must be free. Discord's [desktop SDK guide](https://docs.discord.com/developers/discord-social-sdk/getting-started/using-c%2B%2B) illustrates loopback callbacks; the custom port must be accepted by the application's portal registration. No real registration or authorization is claimed here.
3. Run Python 3.10+ from the lab folder: `python discord_companion.py --client-id YOUR_APPLICATION_ID`. On Windows use `py -3` if needed. Add `--guilds` only if you want to display your server names. The default does not request guild information.
4. Review the terminal explanation and type `YES` to open the system browser. Approve only the requested scopes on the official Discord authorization page. Ctrl+C cancels; declined browser consent sends no account API request. This is one-shot and no helper runs after it exits.
5. The terminal prints the authorized name(s), no account IDs or credentials. To remove the account-level authorization, use Discord User Settings > Authorized Apps. Dropping local tokens is not a server-side OAuth revocation, and terminal scrollback may retain the names.

No dependency installation, secret, token input, credential file, background daemon, mobile connection, external server or Switch 2 modification. Do not copy browser callback URLs, credentials or profile output into issue reports. Avoid sharing the terminal output if you chose guild metadata.

## What the actual API permits

- Discord [OAuth2 API](https://docs.discord.com/developers/topics/oauth2) documents S256 PKCE, including a code exchange without a client secret; it also documents state and issuer identification. This implementation uses only code flow, random state/verifier, `prompt=consent`, exact issuer (https://discord.com), exact redirect URI, and `identify` plus optional `guilds`. It verifies returned scopes exactly. It does not refresh tokens or use user/personal client credentials.
- Discord [User API](https://docs.discord.com/developers/resources/user) documents current-user identity with `identify`, and basic partial current-user guild metadata with `guilds`. The latter returns up to 200 entries. This implementation retains only names, not email, IDs, avatar, flags, permissions, connections, channels, messages, guild counts or any profile writes.
- Those scopes do not provide online status, friends, private chat, notification or presence management. Social SDK scopes and partner approvals are distinct. See Discord's [Social SDK guide](https://docs.discord.com/developers/discord-social-sdk/getting-started/using-c%2B%2B) and [OAuth2 scope list](https://docs.discord.com/developers/topics/oauth2#oauth2-scopes). A confidence indicator may say identity authorization completed in this local session, never that a Discord user is online.

## Safety and integration limits

Only the desktop system browser handles user credentials; the companion's listener is explicitly consented, IPv4 loopback-only, bounded to one callback and timeout, Host checked, callback contents never logged, no redirect following for API calls, validated TLS, no environment proxy, fixed endpoint allowlist, capped response body, fixed safe errors, and no retry on HTTP 429. Usernames are bounded and non-printable terminal characters rejected. Refresh token responses are not stored/used; access token is held in memory only for this execution (Python does not guarantee secure memory erasure). The request timeout does not promise a hard deadline against every possible local malicious slow client. No local listener starts until user confirms. Test fixture opens local callback only, not Discord.

Native Switch 2 support would require a separately verified official authorized route for console authentication and networking/TLS support on Plaza's actual target. The SDK guide describes device authorization for consoles; this is not evidence that the official SDK is licensed/available to third-party homebrew or that the documented desktop OAuth flow works in HOS. Do not transplant credentials into SD files or obtain them from the Discord client. The lab provides no console bridge, account persistence, phone QR/device-flow implementation, chat, voice, or Rich Presence. Future PC-to-console transfer would need independent authenticated, encrypted, explicit user-approved pairing and data-minimization review. Keep any Plaza menu route labeled desktop proof/not linked, never fake connected status.

## Verified locally

`PYTHONDONTWRITEBYTECODE=1 python3 -m unittest discover -s tests -v`

10/10 tests pass with mock HTTP APIs and one actual loopback callback. Tested S256/state/issuer, invalid callbacks, no-browser/timeout, explicit consent gate, identity-only/guild opt-in minimization, scope/token rejection, terminal control rejection, endpoint allowlist, no redirects/proxies, rate-limit/error handling. Live Discord authorization, app registration, callback acceptance by Discord, Windows-specific execution and native Switch 2 are untested. No external API hit, account queried or app registered during tests.
