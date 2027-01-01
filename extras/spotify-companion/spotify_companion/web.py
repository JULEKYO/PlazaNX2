"""Single-user, loopback-only browser UI. No token ever reaches the page."""
from __future__ import annotations

import html
import hmac
import secrets
from http.server import BaseHTTPRequestHandler, HTTPServer
from urllib.parse import parse_qs, urlsplit

from .core import ACTIONS, CompanionError, SpotifyCompanion
from .qr import svg_for_auth

_STYLE = """
:root{color-scheme:dark;--bg:#101820;--card:#1a2934;--text:#eaf4f8;--accent:#70cdfa;--muted:#a1b3c0}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--text);font:16px system-ui,sans-serif}
main{width:min(720px,94%);margin:32px auto}h1{font-size:clamp(25px,6vw,36px);margin:0 0 12px}
h2{font-size:24px;margin:0 0 12px}p{line-height:1.55}.card{background:var(--card);border-radius:16px;padding:24px;margin:16px 0}
.note{color:var(--muted);font-size:14px}.banner{padding:14px 18px;border:1px solid var(--accent);border-radius:10px}
button,.button{font:inherit;text-decoration:none;display:inline-block;border:0;border-radius:12px;padding:14px 18px;margin:5px 5px 5px 0;
background:var(--accent);color:#082334;font-weight:650;cursor:pointer}button.secondary{background:#324955;color:var(--text)}
button:focus,a:focus{outline:3px solid white;outline-offset:3px}form{display:inline}
img.qr{max-width:100%;width:320px;height:auto;display:block;margin:20px auto;background:#fff;padding:6px;border-radius:4px}
.track{font-size:22px;font-weight:650;margin-bottom:4px;overflow-wrap:anywhere}code{overflow-wrap:anywhere}
"""

def escape(value) -> str:
    return html.escape(str(value), quote=True)


class LoopbackServer(HTTPServer):
    allow_reuse_address = True
    def __init__(self, companion: SpotifyCompanion):
        self.companion = companion
        self.csrf = secrets.token_urlsafe(32)
        self.notice = ""
        # Explicit IPv4 literal only; never bind INADDR_ANY, LAN or public IP.
        super().__init__(("127.0.0.1", companion.config.port), Handler)

    def get_request(self):
        sock, addr = super().get_request()
        sock.settimeout(5)
        return sock, addr

    def handle_error(self, request, client_address):
        # Base server traceback can include request/query in exception messages.
        # Deliberately suppress; callers get a fixed redacted error response.
        return


class Handler(BaseHTTPRequestHandler):
    server: LoopbackServer
    server_version = "PlazaLocalCompanion/0.1"
    sys_version = ""

    def log_message(self, _format, *args):
        # Access logs normally include authorization callback query. Never log.
        return

    def send_error(self, code, message=None, explain=None):
        self._reply(int(code), b"Request rejected by local companion.", "text/plain; charset=utf-8")

    def _reply(self, status, body=b"", content_type="text/html; charset=utf-8", location=None):
        self.send_response(status)
        self.send_header("Content-Type", content_type)
        self.send_header("Cache-Control", "no-store")
        self.send_header("Pragma", "no-cache")
        self.send_header("Referrer-Policy", "no-referrer")
        self.send_header("X-Content-Type-Options", "nosniff")
        self.send_header("X-Frame-Options", "DENY")
        self.send_header("Cross-Origin-Resource-Policy", "same-origin")
        self.send_header("Content-Security-Policy",
                         "default-src 'none'; style-src 'unsafe-inline'; img-src 'self'; form-action 'self'; base-uri 'none'; frame-ancestors 'none'")
        if location is not None:
            self.send_header("Location", location)
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        if body:
            try: self.wfile.write(body)
            except (OSError, TimeoutError): pass

    def _redirect(self, path="/"):
        # Never pass externally supplied redirect location here.
        assert path in ("/", "/connect")
        self._reply(303, b"", location=path)

    def _host_allowed(self):
        expected = f"127.0.0.1:{self.server.companion.config.port}"
        hosts = self.headers.get_all("Host", [])
        return len(hosts) == 1 and hosts[0] == expected and self.client_address[0] == "127.0.0.1"

    def _form(self, target, label, *, action=None, secondary=False):
        assert target in ("/authorize", "/disconnect", "/cancel", "/refresh", "/player")
        hidden = f'<input type="hidden" name="csrf" value="{escape(self.server.csrf)}">'
        if action is not None:
            assert action in ACTIONS
            hidden += f'<input type="hidden" name="action" value="{escape(action)}">'
        style = ' class="secondary"' if secondary else ""
        return f'<form method="post" action="{target}">{hidden}<button{style}>{escape(label)}</button></form>'

    def _layout(self, body):
        notice = self.server.notice
        banner = f'<p class="banner" role="status">{escape(notice)}</p>' if notice else ""
        return ('<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">'
                '<title>Plaza-NX2 Spotify Companion</title><style>'+_STYLE+'</style><main><h1>Plaza-NX2 Remote Companion</h1>'
                '<p class="note">Spotify remote controls for an existing Spotify device. No local Spotify audio playback.</p>'
                +banner+body+'</main></html>').encode("utf-8")

    def _root(self):
        c = self.server.companion
        if not c.connected:
            content = ('<section class="card"><h2>Connect to Spotify</h2>'
                       '<p>Sign in on Spotify’s official page. This companion requests playback-state and playback-control scopes only. '
                       'Personal access requires the app owner’s Premium account, approved users, and an eligible Premium playback account/device.</p>'
                       +self._form("/authorize","Start Spotify authorization")+
                       '<p class="note">Registered callback: <code>'+escape(c.config.redirect_uri)+'</code></p></section>')
        else:
            p = c.player
            content = '<section class="card"><h2>Connected to Spotify</h2>'
            if not p:
                content += '<p>Press Refresh to review the currently active Spotify device.</p>'
            else:
                content += ('<p class="note">Active device review: '+escape(p.device_name)+'</p>'
                            '<div class="track">'+escape(p.title or "Playback item unavailable")+'</div>'
                            '<p>'+escape(p.artist)+'</p><p>'+("Playing" if p.playing else "Paused or stopped")+'</p>')
                if p.active and not p.restricted and p.device_id:
                    content += ('<p class="note">Controls target only this reviewed device; changed device is blocked. '
                                'A provider acknowledgment is not proof of actual sound.</p>'
                                +self._form("/player","Resume",action="resume")
                                +self._form("/player","Pause",action="pause")
                                +self._form("/player","Previous",action="previous")
                                +self._form("/player","Next",action="next"))
                else:
                    content += '<p>Device is inactive, restricted or lacks a usable identifier. Controls disabled.</p>'
            content += self._form("/refresh","Refresh playback state")+self._form("/disconnect","Disconnect locally",secondary=True)
            content += '<p class="note">Disconnect forgets tokens in this process only. Revoke app access separately in Spotify account settings.</p></section>'
        content += '<p class="note">Local-only prototype. No saved credentials, no automatic account polling or playback, no audio downloads.</p>'
        self._reply(200,self._layout(content))

    def _connect_page(self):
        url = self.server.companion.pending_url
        if not url:
            self._redirect()
            return
        content = ('<section class="card"><h2>Authorize in this desktop browser</h2>'
                   '<p>Review and approve access on <strong>accounts.spotify.com</strong>. The code returns only to the loopback address on this computer.</p>'
                   '<a class="button" rel="noreferrer" href="'+escape(url)+'">Open Spotify authorization</a>'
                   +self._form("/cancel","Cancel",secondary=True)+
                   '<img class="qr" src="/qr.svg" alt="Offline encoded authorization URL; use the desktop link if QR unavailable.">'
                   '<p class="banner"><strong>Phone QR limitation:</strong> scanning with a different phone will redirect to that phone’s own loopback address, '
                   'not this desktop. The QR demonstrates the real authorization URL only; use the desktop link to complete this local prototype. '
                   'A separately approved HTTPS callback/companion is needed for phone sign-in.</p>'
                   '<p class="note">The pending request expires after five minutes. Do not copy or share authorization codes.</p></section>')
        self._reply(200,self._layout(content))

    def do_GET(self):
        if not self._host_allowed():
            self.send_error(403)
            return
        try:
            u = urlsplit(self.path)
        except ValueError:
            self.send_error(400)
            return
        if u.netloc or u.scheme or u.fragment:
            self.send_error(400)
            return
        if u.path == "/" and not u.query:
            self._root()
        elif u.path == "/connect" and not u.query:
            self._connect_page()
        elif u.path == "/qr.svg" and not u.query:
            if self.headers.get("Sec-Fetch-Site") not in (None,"same-origin","none"):
                self.send_error(403);return
            url = self.server.companion.pending_url
            if not url:
                self.send_error(404);return
            try:
                self._reply(200,svg_for_auth(url),"image/svg+xml")
            except CompanionError:
                self.send_error(503)
        elif u.path == "/callback":
            try:
                self.server.companion.callback(u.query)
                self.server.notice = "Spotify authorization complete. Review the active device before controlling playback."
            except CompanionError as e:
                self.server.notice = str(e)
            self._redirect()
        else:
            self.send_error(404)

    def do_POST(self):
        c = self.server.companion
        if (not self._host_allowed() or self.headers.get_all("Origin", []) != [c.config.origin]
                or self.headers.get("Sec-Fetch-Site") not in (None,"same-origin","none")):
            self.send_error(403);return
        if self.path not in ("/authorize", "/disconnect", "/cancel", "/refresh", "/player"):
            self.send_error(404);return
        if self.headers.get("Transfer-Encoding") or self.headers.get_content_type() != "application/x-www-form-urlencoded":
            self.send_error(415);return
        try:
            size = int(self.headers.get("Content-Length", "0"))
            if not 0 < size <= 4096 or len(self.headers.get_all("Content-Length", [])) != 1:
                raise ValueError
            raw = self.rfile.read(size)
            if len(raw) != size: raise ValueError
            fields = parse_qs(raw.decode("ascii"),keep_blank_values=True,strict_parsing=True,max_num_fields=4)
        except (ValueError, UnicodeError, OSError):
            self.send_error(400);return
        expected = {"csrf","action"} if self.path=="/player" else {"csrf"}
        if set(fields)!=expected or any(len(v)!=1 for v in fields.values()):
            self.send_error(400);return
        csrf = fields["csrf"][0]
        if not csrf.isascii() or not hmac.compare_digest(csrf,self.server.csrf):
            self.send_error(403);return
        try:
            if self.path=="/authorize":
                c.begin()
                self.server.notice = ""
                self._redirect("/connect")
                return
            elif self.path=="/disconnect":
                c.disconnect()
                self.server.notice = "Local Spotify connection forgotten. No provider-side revocation performed."
            elif self.path=="/cancel":
                c.cancel()
                self.server.notice = "Pending authorization canceled."
            elif self.path=="/refresh":
                p=c.refresh_player()
                self.server.notice = "Playback state refreshed." if p else "No active Spotify playback device. Start Spotify on a supported device."
            elif self.path=="/player":
                self.server.notice=c.command(fields["action"][0])
        except CompanionError as e:
            self.server.notice=str(e)
        self._redirect()
