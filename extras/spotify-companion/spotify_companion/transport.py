"""Strict official-HTTPS transport, no redirects, no ambient proxy credentials."""
from __future__ import annotations

import ssl
import urllib.error
import urllib.request
from urllib.parse import parse_qs, urlsplit

from .core import MAX_RESPONSE, PLAYER_URL, TOKEN_URL, CompanionError, Request, Response

class _NoRedirect(urllib.request.HTTPRedirectHandler):
    def redirect_request(self, req, fp, code, msg, headers, newurl):
        return None


def allowed(request: Request) -> bool:
    """Only these documented endpoints and methods are permitted."""
    try:
        u = urlsplit(request.url)
        port = u.port
    except ValueError:
        return False
    if u.scheme != "https" or u.username or u.password or u.fragment or port is not None:
        return False
    if request.url == TOKEN_URL:
        return (request.method == "POST" and request.body is not None
                and request.headers.get("Content-Type") == "application/x-www-form-urlencoded"
                and "Authorization" not in request.headers)
    if u.netloc != "api.spotify.com":
        return False
    if not request.headers.get("Authorization", "").startswith("Bearer ") or request.body is not None:
        return False
    if request.url == PLAYER_URL:
        return request.method == "GET"
    expected = {"/v1/me/player/play":"PUT", "/v1/me/player/pause":"PUT", "/v1/me/player/next":"POST", "/v1/me/player/previous":"POST"}
    try:
        q = parse_qs(u.query, strict_parsing=True, max_num_fields=1)
    except ValueError:
        return False
    return (expected.get(u.path) == request.method and set(q) == {"device_id"}
            and len(q["device_id"]) == 1 and 1 <= len(q["device_id"][0]) <= 256)


class OfficialHTTPS:
    def __init__(self, *, timeout=10.0):
        self.timeout = timeout
        self.opener = urllib.request.build_opener(
            urllib.request.ProxyHandler({}), _NoRedirect(),
            urllib.request.HTTPSHandler(context=ssl.create_default_context()),
        )

    def send(self, request: Request) -> Response:
        if not allowed(request):
            raise CompanionError("Unsupported provider request.")
        req = urllib.request.Request(request.url, data=request.body, headers=request.headers, method=request.method)
        if request.method == "PUT" or request.method == "POST" and request.body is None:
            req.add_header("Content-Length", "0")
        try:
            response = self.opener.open(req, timeout=self.timeout)
        except urllib.error.HTTPError as e:
            response = e  # no redirect follow; caller sees explicit status
        except (urllib.error.URLError, OSError, TimeoutError, ValueError):
            raise CompanionError("Official HTTPS connection failed.") from None
        try:
            with response:
                body = response.read(MAX_RESPONSE+1)
                if len(body) > MAX_RESPONSE:
                    raise CompanionError("Provider response exceeded size limit.")
                # Only expose the retry header to service model, no cookies.
                headers = {"Retry-After": response.headers["Retry-After"]} if response.headers.get("Retry-After") else {}
                return Response(int(response.status), headers, body)
        except (OSError, TimeoutError, ValueError):
            raise CompanionError("Official HTTPS response failed.") from None
