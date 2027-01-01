"""Offline-only local QR generation. No cloud QR/image APIs.

Uses already installed libqrencode dynamically when available, or optional
Python qrcode package. Never passes URL through command line or writes it.
"""
from __future__ import annotations
import ctypes
import ctypes.util
import re
from urllib.parse import urlsplit, parse_qs

from .core import CompanionError, Config, SCOPES


def verify_auth_url(url: str) -> bool:
    try:
        u = urlsplit(url)
        q = parse_qs(u.query, strict_parsing=True, max_num_fields=8)
    except (ValueError, TypeError):
        return False
    basic = (u.scheme == "https" and u.netloc == "accounts.spotify.com" and u.path == "/authorize"
            and not u.fragment and not u.username and not u.password
            and set(q) == {"response_type", "client_id", "redirect_uri", "state", "code_challenge_method", "code_challenge", "scope"}
            and all(len(v) == 1 for v in q.values())
            and q["response_type"] == ["code"] and q["code_challenge_method"] == ["S256"]
            and frozenset(q["scope"][0].split()) == SCOPES
            and len(url) <= 1024)
    if not basic:return False
    try:Config(q["client_id"][0],q["redirect_uri"][0])
    except CompanionError:return False
    return bool(re.fullmatch(r"[A-Za-z0-9_-]{43}",q["state"][0]) and re.fullmatch(r"[A-Za-z0-9_-]{43}",q["code_challenge"][0]))


def _qr_native(data: bytes):
    lib = ctypes.util.find_library("qrencode")
    if not lib:
        return None
    class QRCode(ctypes.Structure):
        _fields_ = [("version", ctypes.c_int), ("width", ctypes.c_int), ("data", ctypes.POINTER(ctypes.c_ubyte))]
    try:
        dll = ctypes.CDLL(lib)
        dll.QRcode_encodeString8bit.argtypes = [ctypes.c_char_p, ctypes.c_int, ctypes.c_int]
        dll.QRcode_encodeString8bit.restype = ctypes.POINTER(QRCode)
        dll.QRcode_free.argtypes = [ctypes.POINTER(QRCode)]
        dll.QRcode_free.restype = None
    except (OSError, AttributeError):
        return None
    # Auto-select QR version; QR_ECLEVEL_M (15% correction), normal QR.
    code = dll.QRcode_encodeString8bit(data, 0, 1)
    if not code:
        raise CompanionError("Local QR encoder could not encode the authorization URL.")
    try:
        w = code.contents.width
        if not 21 <= w <= 177 or (w-21)%4 or not code.contents.data:
            raise CompanionError("Invalid local QR encoder output.")
        raw = ctypes.string_at(code.contents.data, w*w)
        return [[bool(raw[y*w+x]&1) for x in range(w)] for y in range(w)]
    finally:
        dll.QRcode_free(code)


def qr_matrix(url: str):
    if not verify_auth_url(url):
        raise CompanionError("Refusing QR for an unrecognized authorization URL.")
    value = _qr_native(url.encode("ascii"))
    if value is not None:
        return value
    try:
        import qrcode
    except ImportError:
        raise CompanionError("QR encoder unavailable. Use the official sign-in link on this desktop.") from None
    qr = qrcode.QRCode(error_correction=qrcode.constants.ERROR_CORRECT_M, border=0)
    qr.add_data(url.encode("ascii"))
    qr.make(fit=True)
    return qr.get_matrix()


def svg_for_auth(url: str) -> bytes:
    matrix = qr_matrix(url)
    width = len(matrix)
    # Quiet zone >= four modules; generated SVG contains only module geometry.
    path = []
    for y, line in enumerate(matrix, 4):
        for x, dark in enumerate(line, 4):
            if dark:
                path.append(f"M{x} {y}h1v1h-1z")
    side = width+8
    return (f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {side} {side}" '
            'shape-rendering="crispEdges" role="img" aria-label="Local authorization URL QR">'
            f'<rect width="{side}" height="{side}" fill="white"/><path d="{"".join(path)}" fill="black"/></svg>').encode("ascii")
