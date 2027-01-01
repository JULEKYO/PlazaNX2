"""One-shot, read-only Discord identity companion. No credential persistence."""
from __future__ import annotations
import argparse
import base64
import hashlib
import hmac
import http.server
import json
import re
import secrets
import ssl
import time
import urllib.error
import urllib.parse
import urllib.request
import webbrowser
from dataclasses import dataclass

ORIGIN = 'https://discord.com'
API = ORIGIN + '/api/v10'
PORT = 8765
CALLBACK = '/callback'
REDIRECT = f'http://127.0.0.1:{PORT}{CALLBACK}'
MAX_BODY = 2 * 1024 * 1024
SAFE_ID = re.compile(r'[1-9][0-9]{0,19}\Z')
SAFE_TOKEN = re.compile(r'[A-Za-z0-9_~.+/=-]{1,2048}\Z')

class CompanionError(Exception):
    """Only fixed safe error messages, never raw API responses or URLs."""

@dataclass(frozen=True)
class Flow:
    client_id: str
    state: str
    verifier: str
    scopes: tuple[str, ...]

    @classmethod
    def new(cls, client_id: str, guilds: bool = False) -> 'Flow':
        if not SAFE_ID.fullmatch(client_id):
            raise CompanionError('Invalid application ID.')
        return cls(client_id, secrets.token_urlsafe(32), secrets.token_urlsafe(48),
                   ('identify', 'guilds') if guilds else ('identify',))

    def url(self) -> str:
        challenge = base64.urlsafe_b64encode(hashlib.sha256(self.verifier.encode('ascii')).digest()).decode('ascii').rstrip('=')
        return ORIGIN + '/oauth2/authorize?' + urllib.parse.urlencode({
            'client_id': self.client_id, 'response_type': 'code',
            'redirect_uri': REDIRECT, 'scope': ' '.join(self.scopes),
            'state': self.state, 'code_challenge': challenge,
            'code_challenge_method': 'S256', 'prompt': 'consent'})

    def callback(self, path: str) -> str:
        if len(path) > 4096 or not path.startswith(CALLBACK + '?'):
            raise CompanionError('Invalid callback.')
        try:
            query = urllib.parse.parse_qs(path.split('?', 1)[1], strict_parsing=True,
                                          keep_blank_values=True, max_num_fields=12)
        except ValueError:
            raise CompanionError('Invalid callback.') from None
        if any(len(v) != 1 for v in query.values()):
            raise CompanionError('Invalid callback.')
        state = query.get('state', [''])[0]
        if not state.isascii() or not hmac.compare_digest(state, self.state):
            raise CompanionError('Callback state mismatch.')
        if query.get('iss', [''])[0] != ORIGIN:
            raise CompanionError('Callback issuer mismatch.')
        if 'error' in query:
            raise CompanionError('Authorization denied.')
        code = query.get('code', [''])[0]
        if not SAFE_TOKEN.fullmatch(code):
            raise CompanionError('Missing or invalid authorization code.')
        return code

class SilentHandler(http.server.BaseHTTPRequestHandler):
    def setup(self):
        self.request.settimeout(2)
        super().setup()

    def log_message(self, *_):
        pass

    def do_GET(self):
        if self.headers.get('Host') != f'127.0.0.1:{PORT}':
            self.finish_page(400, 'Invalid callback.')
            return
        try:
            code = self.server.flow.callback(self.path)
        except CompanionError as exc:
            if str(exc) == 'Authorization denied.':
                self.server.denied = True
            self.finish_page(400, 'Authorization not completed. Return to the companion.')
            return
        self.server.code = code
        self.finish_page(200, 'Authorization received. Close this tab and return to the companion.')

    def finish_page(self, status, message):
        body = message.encode('ascii')
        self.send_response(status)
        self.send_header('Content-Type', 'text/plain; charset=utf-8')
        self.send_header('Cache-Control', 'no-store')
        self.send_header('Referrer-Policy', 'no-referrer')
        self.send_header('Content-Security-Policy', "default-src 'none'; frame-ancestors 'none'")
        self.send_header('X-Content-Type-Options', 'nosniff')
        self.send_header('Content-Length', str(len(body)))
        self.end_headers()
        self.wfile.write(body)

class CallbackServer(http.server.HTTPServer):
    allow_reuse_address = False
    def handle_error(self, *_):
        pass

def wait_for_code(flow: Flow, open_browser=webbrowser.open, timeout: float = 180.0) -> str:
    try:
        server = CallbackServer(('127.0.0.1', PORT), SilentHandler)
    except OSError:
        raise CompanionError('Callback port unavailable. Close conflicting listener and retry.') from None
    with server:
        server.flow, server.code, server.denied = flow, None, False
        server.timeout = 0.25
        if not open_browser(flow.url()):
            raise CompanionError('Could not launch the system browser.')
        deadline = time.monotonic() + timeout
        while time.monotonic() < deadline and server.code is None and not server.denied:
            server.handle_request()
        if server.denied:
            raise CompanionError('Authorization denied.')
        if server.code is None:
            raise CompanionError('Authorization timed out.')
        return server.code

class NoRedirect(urllib.request.HTTPRedirectHandler):
    def redirect_request(self, *_args, **_kwargs):
        return None

def request_json(path: str, form=None, token=None):
    # Exact endpoint allowlist, TLS certificates validated, no redirect or proxies.
    if path == '/oauth2/token':
        if form is None or token is not None:
            raise CompanionError('Invalid request.')
    elif path in ('/users/@me', '/users/@me/guilds?limit=200'):
        if form is not None or not isinstance(token, str) or not SAFE_TOKEN.fullmatch(token):
            raise CompanionError('Invalid request.')
    else:
        raise CompanionError('Unsupported endpoint.')
    headers = {'Accept': 'application/json', 'User-Agent': 'Plaza-NX2-Desktop-Identity-Lab/0.1'}
    data = None
    if form is not None:
        data = urllib.parse.urlencode(form).encode('ascii')
        headers['Content-Type'] = 'application/x-www-form-urlencoded'
    else:
        headers['Authorization'] = 'Bearer ' + token
    opener = urllib.request.build_opener(urllib.request.ProxyHandler({}), NoRedirect(),
                                        urllib.request.HTTPSHandler(context=ssl.create_default_context()))
    try:
        with opener.open(urllib.request.Request(API + path, data=data, headers=headers), timeout=10) as response:
            if response.status != 200 or response.headers.get_content_type() != 'application/json':
                raise CompanionError('Unexpected API response.')
            body = response.read(MAX_BODY + 1)
            if len(body) > MAX_BODY:
                raise CompanionError('API response too large.')
            return json.loads(body)
    except urllib.error.HTTPError as error:
        status = error.code
        error.close()
        if status == 429:
            raise CompanionError('Discord rate limit. Retry later manually.') from None
        if status in (401, 403):
            raise CompanionError('Discord authorization failed.') from None
        raise CompanionError('Discord API request failed.') from None
    except (OSError, ValueError, RecursionError, urllib.error.URLError):
        raise CompanionError('Could not read Discord API response.') from None

def exchange(flow: Flow, code: str, request=request_json) -> str:
    payload = request('/oauth2/token', form={
        'grant_type': 'authorization_code', 'client_id': flow.client_id,
        'code': code, 'redirect_uri': REDIRECT, 'code_verifier': flow.verifier})
    if not isinstance(payload, dict) or str(payload.get('token_type', '')).lower() != 'bearer':
        raise CompanionError('Unexpected token response.')
    scopes = payload.get('scope')
    token = payload.get('access_token')
    expires = payload.get('expires_in')
    if (not isinstance(scopes, str) or set(scopes.split()) != set(flow.scopes) or
        not isinstance(token, str) or not SAFE_TOKEN.fullmatch(token) or
        type(expires) is not int or expires <= 0):
        raise CompanionError('Unexpected token scope or validity.')
    return token

def clean_name(value, maximum=100):
    if not isinstance(value, str) or not value or len(value) > maximum or not value.isprintable():
        raise CompanionError('Invalid profile metadata.')
    return value

def read_profile(flow: Flow, code: str, request=request_json) -> dict:
    token = exchange(flow, code, request)
    user = request('/users/@me', token=token)
    if not isinstance(user, dict) or not SAFE_ID.fullmatch(str(user.get('id', ''))) or not isinstance(user.get('id'), str):
        raise CompanionError('Invalid profile metadata.')
    username = clean_name(user.get('username'), 32)
    display = clean_name(user['global_name'], 32) if user.get('global_name') is not None else username
    result = {'username': username, 'display_name': display}
    if 'guilds' in flow.scopes:
        guilds = request('/users/@me/guilds?limit=200', token=token)
        if not isinstance(guilds, list) or len(guilds) > 200:
            raise CompanionError('Invalid guild metadata.')
        result['guild_names'] = [clean_name(g.get('name')) if isinstance(g, dict) else clean_name(None) for g in guilds]
    return result

def main():
    parser = argparse.ArgumentParser(description='Read-only Discord identity, no token storage or message access.')
    parser.add_argument('--client-id', required=True, help='Your Discord developer application ID (not a token)')
    parser.add_argument('--guilds', action='store_true', help='Also request basic server names')
    args = parser.parse_args()
    try:
        flow = Flow.new(args.client_id, args.guilds)
        print('This one-time request reads your Discord account name' + (' and server names.' if args.guilds else '.') + ' No files are saved.')
        if input('Open Discord in your browser and request authorization? Type YES: ') != 'YES':
            print('Cancelled. No network request made.')
            return 0
        profile = read_profile(flow, wait_for_code(flow))
        print('Account: ' + profile['display_name'] + ' (' + profile['username'] + ')')
        for name in profile.get('guild_names', []):
            print('Server: ' + name)
        print('Local session ended. Remove the application in Discord Authorized Apps if desired.')
        return 0
    except (KeyboardInterrupt, EOFError):
        print('Cancelled.')
        return 1
    except CompanionError as exc:
        print(str(exc))
        return 1

if __name__ == '__main__':
    raise SystemExit(main())
