"""OAuth2 PKCE and active-device remote control. Tokens stay in memory.

All provider I/O uses an explicitly supplied transport; tests use synthetic
responses. No credentials, account lookup, network listener or I/O on import.
"""
from __future__ import annotations

import base64
import hashlib
import hmac
import json
import re
import secrets
import time
from dataclasses import dataclass, field
from typing import Callable, Protocol
from urllib.parse import parse_qs, urlencode, urlsplit

AUTHORIZE_URL = "https://accounts.spotify.com/authorize"
TOKEN_URL = "https://accounts.spotify.com/api/token"
PLAYER_URL = "https://api.spotify.com/v1/me/player"
SCOPES = frozenset({"user-read-playback-state", "user-modify-playback-state"})
AUTH_TTL = 300
MAX_RESPONSE = 1024 * 1024
ACTIONS = {"resume": ("PUT", "/play"), "pause": ("PUT", "/pause"),
           "next": ("POST", "/next"), "previous": ("POST", "/previous")}
_URL_TOKEN = re.compile(r"[A-Za-z0-9._~-]{20,128}")
_SECRET = re.compile(r"[A-Za-z0-9._~+/-]+={0,2}")

class CompanionError(Exception):
    """Fixed, redacted error message; never includes provider responses/secrets."""


@dataclass(frozen=True)
class Config:
    client_id: str
    redirect_uri: str
    def __post_init__(self):
        if not re.fullmatch(r"[a-fA-F0-9]{32}", self.client_id):
            raise CompanionError("Configure the public developer application's Client ID (32 hexadecimal characters).")
        try:
            u = urlsplit(self.redirect_uri)
            port = u.port
        except ValueError:
            raise CompanionError("Register an exact loopback callback URI.") from None
        if (u.scheme != "http" or u.hostname != "127.0.0.1" or not port
                or not 1024 <= port <= 65535 or u.path != "/callback"
                or u.query or u.fragment or u.username or u.password
                or self.redirect_uri != f"http://127.0.0.1:{port}/callback"):
            raise CompanionError("Desktop prototype requires http://127.0.0.1:PORT/callback (registered exact port).")

    @property
    def port(self) -> int:
        return int(urlsplit(self.redirect_uri).port)

    @property
    def origin(self) -> str:
        return f"http://127.0.0.1:{self.port}"


@dataclass(frozen=True, repr=False)
class Request:
    method: str
    url: str
    headers: dict[str, str] = field(repr=False)
    body: bytes | None = field(default=None, repr=False)


@dataclass(frozen=True, repr=False)
class Response:
    status: int
    headers: dict[str, str]
    body: bytes = field(default=b"", repr=False)


class Transport(Protocol):
    def send(self, request: Request) -> Response: ...


@dataclass(repr=False)
class Pending:
    state: str
    verifier: str
    challenge: str
    url: str
    expires: float


@dataclass(repr=False)
class Tokens:
    access: str
    refresh: str | None
    expires: float
    scopes: frozenset[str]


@dataclass(frozen=True)
class PlayerState:
    # Provider identifiers are never sent to HTML or logs.
    device_id: str = field(repr=False)
    device_name: str
    title: str
    artist: str
    playing: bool
    active: bool
    restricted: bool
    confirmed_at: float = field(repr=False)


def b64url(data: bytes) -> str:
    return base64.urlsafe_b64encode(data).rstrip(b"=").decode("ascii")


def pkce_challenge(verifier: str) -> str:
    if not re.fullmatch(r"[A-Za-z0-9._~-]{43,128}", verifier):
        raise CompanionError("Invalid PKCE verifier.")
    return b64url(hashlib.sha256(verifier.encode("ascii")).digest())


def _json(response: Response) -> dict:
    if len(response.body) > MAX_RESPONSE:
        raise CompanionError("Provider response exceeded size limit.")
    try:
        # Reject duplicate fields rather than silently accepting ambiguous data.
        def object_pairs(items):
            obj = {}
            for k, v in items:
                if k in obj:
                    raise ValueError("duplicate key")
                obj[k] = v
            return obj
        obj = json.loads(response.body.decode("utf-8"), object_pairs_hook=object_pairs)
    except (ValueError, UnicodeError, RecursionError):
        raise CompanionError("Invalid provider response.") from None
    if not isinstance(obj, dict):
        raise CompanionError("Invalid provider response.")
    return obj


def _safe_label(value, limit=120):
    if not isinstance(value, str):
        return ""
    return "".join(c if c.isprintable() else " " for c in value)[:limit].strip()


def _token_string(value):
    return isinstance(value, str) and 1 <= len(value) <= 8192 and _SECRET.fullmatch(value)


class SpotifyCompanion:
    def __init__(self, config: Config, transport: Transport, *, clock: Callable[[], float] = time.monotonic):
        self.config = config
        self.transport = transport
        self.clock = clock
        self._pending: Pending | None = None
        self._tokens: Tokens | None = None
        self.player: PlayerState | None = None
        self._blocked_until = 0.0

    @property
    def connected(self) -> bool:
        return self._tokens is not None

    @property
    def pending_url(self) -> str | None:
        p = self._pending
        if p and p.expires > self.clock():
            return p.url
        self._pending = None
        return None

    def begin(self) -> str:
        if self.connected:
            raise CompanionError("Disconnect first before connecting another Spotify account.")
        state = b64url(secrets.token_bytes(32))
        verifier = b64url(secrets.token_bytes(64))
        challenge = pkce_challenge(verifier)
        params = {
            "response_type": "code", "client_id": self.config.client_id,
            "redirect_uri": self.config.redirect_uri, "state": state,
            "code_challenge_method": "S256", "code_challenge": challenge,
            "scope": " ".join(sorted(SCOPES)),
        }
        url = AUTHORIZE_URL + "?" + urlencode(params)
        self._pending = Pending(state, verifier, challenge, url, self.clock() + AUTH_TTL)
        return url

    def cancel(self):
        self._pending = None

    def disconnect(self):
        # Local forgetting, not provider-side revocation. No account network calls.
        self._pending = None
        self._tokens = None
        self.player = None

    def callback(self, query: str):
        if len(query) > 16384:
            raise CompanionError("Invalid authorization callback.")
        try:
            q = parse_qs(query, keep_blank_values=True, strict_parsing=True, max_num_fields=12)
        except ValueError:
            raise CompanionError("Invalid authorization callback.") from None
        if any(len(v) != 1 for v in q.values()):
            raise CompanionError("Ambiguous authorization callback.")
        p = self._pending
        state = q.get("state", [""])[0]
        if (not p or p.expires <= self.clock()):
            self._pending = None
            raise CompanionError("Authorization expired or already used. Start again.")
        if not _URL_TOKEN.fullmatch(state) or not hmac.compare_digest(state, p.state):
            raise CompanionError("Authorization state mismatch; no token request sent.")
        # One-time state is consumed BEFORE any network operation.
        self._pending = None
        if "error" in q:
            raise CompanionError("Spotify authorization was denied or could not complete.")
        code = q.get("code", [""])[0]
        if not (1 <= len(code) <= 4096 and re.fullmatch(r"[A-Za-z0-9._~+/-]+={0,2}", code)):
            raise CompanionError("Invalid authorization code.")
        self._tokens = self._exchange({
            "grant_type": "authorization_code", "code": code,
            "redirect_uri": self.config.redirect_uri, "client_id": self.config.client_id,
            "code_verifier": p.verifier,
        })
        self.player = None

    def _send(self, request):
        if self.clock() < self._blocked_until:
            raise CompanionError("Spotify rate limited this companion. Wait before retrying.")
        try:
            response = self.transport.send(request)
        except Exception:
            # Transport errors may contain URL or headers. Redact even custom ones.
            raise CompanionError("Provider request failed. Check connectivity; do not retry repeatedly.") from None
        if not isinstance(response, Response) or len(response.body) > MAX_RESPONSE:
            raise CompanionError("Invalid or oversized provider response.")
        if response.status == 429:
            # Spotify documents seconds in Retry-After. If absent or invalid,
            # apply conservative one-minute delay. A long valid delay is honored.
            try:
                sec = int(next(v for k, v in response.headers.items() if k.lower() == "retry-after"))
                if not 0 <= sec <= 2**31 - 1:
                    raise ValueError
            except (ValueError, StopIteration, TypeError):
                sec = 60
            self._blocked_until = self.clock() + max(sec, 1)
            raise CompanionError("Spotify rate limit reached. Wait before retrying.")
        return response

    def _exchange(self, values: dict[str, str], prior: Tokens | None = None) -> Tokens:
        result = self._send(Request("POST", TOKEN_URL, {
            "Content-Type": "application/x-www-form-urlencoded", "Accept": "application/json",
        }, urlencode(values).encode("ascii")))
        if result.status != 200:
            if result.status == 400 or result.status == 401:
                self.disconnect()
            raise CompanionError("Spotify rejected the authorization or refresh. Reconnect in the official browser flow.")
        obj = _json(result)
        token = obj.get("access_token")
        refresh = obj.get("refresh_token", prior.refresh if prior else None)
        seconds = obj.get("expires_in")
        scope = obj.get("scope")
        scopes = frozenset(scope.split()) if isinstance(scope, str) else prior.scopes if prior else frozenset()
        if (not _token_string(token) or refresh is not None and not _token_string(refresh)
                or not isinstance(obj.get("token_type"), str)
                or obj["token_type"].lower() != "bearer"
                or not isinstance(seconds, int) or isinstance(seconds, bool) or not 1 <= seconds <= 86400
                or not SCOPES.issubset(scopes)):
            self.disconnect()
            raise CompanionError("Spotify did not return valid credentials with the required playback scopes.")
        return Tokens(token, refresh, self.clock()+seconds, scopes)

    def _refresh(self):
        old = self._tokens
        if not old or not old.refresh:
            self.disconnect()
            raise CompanionError("Spotify authorization expired. Reconnect.")
        self._tokens = self._exchange({
            "grant_type": "refresh_token", "refresh_token": old.refresh,
            "client_id": self.config.client_id,
        }, old)

    def _access(self):
        if not self._tokens:
            raise CompanionError("Connect your Spotify account first.")
        if self._tokens.expires <= self.clock() + 15:
            self._refresh()
        return self._tokens.access

    def _player_get(self, allow_refresh=True):
        token = self._access()
        r = self._send(Request("GET", PLAYER_URL, {"Authorization": "Bearer " + token, "Accept": "application/json"}))
        if r.status == 401 and allow_refresh:
            # A read-only GET may be retried once after refresh; actions never are.
            self._refresh()
            return self._player_get(False)
        if r.status == 401:
            self.disconnect()
            raise CompanionError("Spotify authorization expired. Reconnect.")
        if r.status == 204:
            return None
        if r.status != 200:
            raise CompanionError("Playback state unavailable. Check scope, account eligibility and active device.")
        data = _json(r)
        device = data.get("device")
        if not isinstance(device, dict):
            return None
        identity = device.get("id")
        active = device.get("is_active") is True
        restricted = device.get("is_restricted") is not False
        # A device may have no stable identifier. Never issue command in this case.
        if not isinstance(identity, str) or not 1 <= len(identity) <= 256 or any(not c.isprintable() for c in identity):
            identity = ""
        if device.get("is_private_session") is True:
            title = artist = ""
        else:
            item = data.get("item")
            title = _safe_label(item.get("name")) if isinstance(item, dict) else ""
            artists = item.get("artists") if isinstance(item, dict) else None
            artist = ", ".join(_safe_label(x.get("name"), 64) for x in artists[:4] if isinstance(x,dict))[:120] if isinstance(artists,list) else ""
        return PlayerState(identity, _safe_label(device.get("name")) or "Spotify device",
                           title, artist, data.get("is_playing") is True, active, restricted, self.clock())

    def refresh_player(self):
        # Never retain stale state across a failed refresh.
        self.player = None
        self.player = self._player_get()
        return self.player

    def command(self, action: str):
        if action not in ACTIONS:
            raise CompanionError("Unsupported remote action.")
        old = self.player
        if not old or not old.active or old.restricted or not old.device_id or self.clock() - old.confirmed_at > 120:
            raise CompanionError("Refresh and review a supported active Spotify device before controlling it.")
        self.player = None
        current = self._player_get()
        self.player = current
        if (not current or not current.active or current.restricted or not current.device_id
                or not hmac.compare_digest(current.device_id.encode("utf-8"),old.device_id.encode("utf-8"))):
            self.player = None
            raise CompanionError("Active device changed or is restricted. Refresh and review before another action.")
        method, path = ACTIONS[action]
        url = PLAYER_URL + path + "?" + urlencode({"device_id": current.device_id})
        # Invalidate review before issuing a write, even if response is lost.
        self.player = None
        r = self._send(Request(method, url, {"Authorization":"Bearer "+self._access(),"Accept":"application/json"}))
        # Do not retry writes or claim playback state changed without a fresh read.
        if r.status == 401:
            self.disconnect()
            raise CompanionError("Spotify authorization expired. Reconnect; command not retried.")
        if r.status == 403:
            raise CompanionError("Spotify refused remote control. Check Premium, scopes and device eligibility.")
        if r.status == 404:
            raise CompanionError("Spotify has no active device for this request.")
        if r.status != 204:
            raise CompanionError("Spotify did not acknowledge the remote command. Not retried.")
        return "Spotify acknowledged the remote command. Refresh to verify playback state."
