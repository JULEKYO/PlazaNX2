"""All Spotify responses are synthetic. No network except test loopback UI."""
import base64
import contextlib
import ctypes
import ctypes.util
import http.client
import io
import json
import socket
import threading
import unittest
from urllib.parse import parse_qs,urlsplit,urlencode

from spotify_companion.core import (
    Config, CompanionError, Request, Response, SpotifyCompanion,
    AUTHORIZE_URL, PLAYER_URL, TOKEN_URL, SCOPES, pkce_challenge
)
from spotify_companion.qr import verify_auth_url,qr_matrix,svg_for_auth
from spotify_companion.transport import allowed
from spotify_companion.web import LoopbackServer

CLIENT="0"*32
ACCESS="SYNTHETIC_ACCESS_TOKEN"
REFRESH="SYNTHETIC_REFRESH_TOKEN"
CODE="SYNTHETIC_AUTH_CODE"

class Clock:
    def __init__(self):self.t=1000.
    def __call__(self):return self.t
    def advance(self,n):self.t+=n

def response(code,obj=None,headers=None):
    return Response(code,headers or {},b"" if obj is None else json.dumps(obj).encode())

def token(access=ACCESS,refresh=REFRESH,seconds=3600,scope=True):
    data={"access_token":access,"token_type":"Bearer","expires_in":seconds}
    if refresh is not None:data["refresh_token"]=refresh
    if scope:data["scope"]=" ".join(sorted(SCOPES))
    return response(200,data)

def player(identity="device-one",active=True,restricted=False,private=False):
    return response(200,{"is_playing":True,"device":{"id":identity,"name":"Fixture <img src=x onerror=alert(1)>",
        "is_active":active,"is_restricted":restricted,"is_private_session":private},
        "item":{"name":"Fixture title & <script>","artists":[{"name":"Fixture artist"}]}})

class Mock:
    def __init__(self,*responses):self.responses=list(responses);self.requests=[]
    def send(self,r):
        assert allowed(r),"Request escaped official transport allowlist"
        self.requests.append(r)
        if not self.responses:raise RuntimeError("Unexpected mock request")
        value=self.responses.pop(0)
        if isinstance(value,Exception):raise value
        return value

def connected(mock=None,clock=None,**kwargs):
    mock=mock if mock is not None else Mock(token())
    c=SpotifyCompanion(Config(CLIENT,"http://127.0.0.1:8765/callback"),mock,clock=clock or Clock())
    url=c.begin(); q=parse_qs(urlsplit(url).query)
    c.callback(urlencode({"state":q["state"][0],"code":CODE}))
    return c,mock

class CoreTests(unittest.TestCase):
    def test_rfc7636_vector_and_config(self):
        self.assertEqual(pkce_challenge("dBjftJeZ4CVP-mB92K27uhbUJU1p1r_wW1gFWFOEjXk"),"E9Melhoa2OwvFrEMTJguCHaoeK1t8URWbuGJSstw-cM")
        for uri in ("http://localhost:8765/callback","http://192.168.0.2:8765/callback","https://example.test/callback","http://127.0.0.1:80/callback","http://127.0.0.1:8765/callback?token=x","http://x@127.0.0.1:8765/callback"):
            with self.assertRaises(CompanionError):Config(CLIENT,uri)

    def test_pkce_state_and_single_use(self):
        clock=Clock();m=Mock(token());c=SpotifyCompanion(Config(CLIENT,"http://127.0.0.1:8765/callback"),m,clock=clock)
        url=c.begin();self.assertTrue(verify_auth_url(url));q=parse_qs(urlsplit(url).query)
        self.assertEqual(q["scope"][0].split(),sorted(SCOPES))
        self.assertEqual(url.split("?")[0],AUTHORIZE_URL)
        with self.assertRaisesRegex(CompanionError,"state mismatch"):c.callback("state="+"0"*43+"&code="+CODE)
        with self.assertRaisesRegex(CompanionError,"Ambiguous"):c.callback("state="+q["state"][0]+"&state=x&code="+CODE)
        self.assertFalse(m.requests)
        callback=urlencode({"state":q["state"][0],"code":CODE})
        c.callback(callback)
        self.assertTrue(c.connected);self.assertIsNone(c.pending_url)
        body=parse_qs(m.requests[0].body.decode())
        self.assertEqual(m.requests[0].url,TOKEN_URL)
        self.assertEqual(body["grant_type"],["authorization_code"])
        self.assertEqual(body["redirect_uri"],[c.config.redirect_uri])
        self.assertEqual(body["code"],[CODE]);self.assertEqual(pkce_challenge(body["code_verifier"][0]),q["code_challenge"][0])
        self.assertNotIn("client_secret",body)
        self.assertNotIn(CODE,repr(m.requests[0]));self.assertNotIn(ACCESS,repr(c._tokens))
        with self.assertRaises(CompanionError):c.callback(callback)
        with self.assertRaises(CompanionError):c.begin()
        self.assertEqual(len(m.requests),1)

    def test_expires_and_denial(self):
        clock=Clock();m=Mock();c=SpotifyCompanion(Config(CLIENT,"http://127.0.0.1:8765/callback"),m,clock=clock)
        q=parse_qs(urlsplit(c.begin()).query);clock.advance(301)
        with self.assertRaisesRegex(CompanionError,"expired"):c.callback(urlencode({"state":q["state"][0],"code":CODE}))
        q2=parse_qs(urlsplit(c.begin()).query);self.assertNotEqual(q,q2)
        with self.assertRaisesRegex(CompanionError,"denied"):c.callback(urlencode({"error":"access_denied","state":q2["state"][0]}))
        self.assertFalse(c.connected);self.assertFalse(m.requests)

    def test_missing_scope_fails_closed(self):
        m=Mock(token(scope=False));c=SpotifyCompanion(Config(CLIENT,"http://127.0.0.1:8765/callback"),m)
        q=parse_qs(urlsplit(c.begin()).query)
        with self.assertRaisesRegex(CompanionError,"required playback scopes"):
            c.callback(urlencode({"state":q["state"][0],"code":CODE}))
        self.assertFalse(c.connected)

    def test_review_and_explicit_active_device(self):
        c,m=connected()
        with self.assertRaisesRegex(CompanionError,"Refresh"):c.command("pause")
        self.assertEqual(len(m.requests),1)
        m.responses += [player(),player(),response(204)]
        p=c.refresh_player()
        self.assertTrue(p.active);self.assertIn("Fixture",p.device_name)
        self.assertEqual(c.command("pause"),"Spotify acknowledged the remote command. Refresh to verify playback state.")
        req=m.requests[-1]
        self.assertEqual(req.method,"PUT");self.assertEqual(req.url,PLAYER_URL+"/pause?device_id=device-one")
        self.assertEqual(req.headers["Authorization"],"Bearer "+ACCESS)
        self.assertIsNone(c.player)
        with self.assertRaisesRegex(CompanionError,"Refresh"):c.command("next")
        self.assertEqual(len(m.requests),4)

    def test_block_changes_restricted_and_private(self):
        c,m=connected();m.responses += [player(),player("device-two")]
        c.refresh_player()
        with self.assertRaisesRegex(CompanionError,"changed"):c.command("next")
        self.assertTrue(all(r.method!="PUT" for r in m.requests))
        self.assertEqual(m.requests[-1].url,PLAYER_URL)
        m.responses += [player(restricted=True)]
        c.refresh_player()
        with self.assertRaises(CompanionError):c.command("resume")
        m.responses += [player(private=True)]
        p=c.refresh_player();self.assertFalse(p.title);self.assertFalse(p.artist)

    def test_refresh_and_read_retry(self):
        clock=Clock();m=Mock(token(seconds=60),token(access="NEW_ACCESS",refresh=None,scope=False),player())
        c,_=connected(m,clock);clock.advance(50);c.refresh_player()
        form=parse_qs(m.requests[1].body.decode())
        self.assertEqual(form["refresh_token"],[REFRESH]);self.assertEqual(form["grant_type"],["refresh_token"])
        self.assertNotIn("client_secret",form);self.assertEqual(c._tokens.refresh,REFRESH)
        self.assertEqual(m.requests[2].headers["Authorization"],"Bearer NEW_ACCESS")
        m.responses += [response(401),token(access="THIRD_ACCESS"),player()]
        c.refresh_player();self.assertEqual(m.requests[-1].headers["Authorization"],"Bearer THIRD_ACCESS")

    def test_rate_limit_and_write_no_retry(self):
        clock=Clock();c,m=connected(clock=clock);m.responses += [player(),player(),response(429,headers={"Retry-After":"5"})]
        c.refresh_player()
        with self.assertRaisesRegex(CompanionError,"rate limit"):c.command("next")
        n=len(m.requests)
        with self.assertRaisesRegex(CompanionError,"rate limited"):c.refresh_player()
        self.assertEqual(len(m.requests),n)
        clock.advance(5.1);m.responses += [player(),player(),response(401)]
        c.refresh_player()
        with self.assertRaisesRegex(CompanionError,"not retried"):c.command("previous")
        self.assertFalse(c.connected)
        self.assertEqual(m.requests[-1].method,"POST")

    def test_oversize_malformed_io_redacted(self):
        c,m=connected();m.responses += [RuntimeError("secret="+ACCESS)]
        with self.assertRaises(CompanionError) as err:c.refresh_player()
        self.assertNotIn(ACCESS,str(err.exception));self.assertIsNone(c.player)
        m.responses += [Response(200,{},b'{"item":{},"item":{}}')]
        with self.assertRaisesRegex(CompanionError,"Invalid provider response"):c.refresh_player()
        m.responses += [Response(200,{},b"x"*(1024*1024+1))]
        with self.assertRaises(CompanionError):c.refresh_player()

    def test_transport_allowlist(self):
        h={"Authorization":"Bearer "+ACCESS}
        for url in ("http://api.spotify.com/v1/me/player","https://evil.test/v1/me/player","https://api.spotify.com.evil.test/v1/me/player","https://api.spotify.com:443/v1/me/player","https://api.spotify.com/v1/me/player/transfer","https://api.spotify.com/v1/me/player?token=x","https://name@api.spotify.com/v1/me/player"):
            self.assertFalse(allowed(Request("GET",url,h)))
        self.assertTrue(allowed(Request("GET",PLAYER_URL,h)))
        self.assertFalse(allowed(Request("POST",PLAYER_URL+"/next?device_id=a&x=b",h)))
        self.assertTrue(allowed(Request("POST",PLAYER_URL+"/next?device_id=a",h)))

class QRTests(unittest.TestCase):
    def test_local_roundtrip(self):
        c=SpotifyCompanion(Config(CLIENT,"http://127.0.0.1:8765/callback"),Mock())
        url=c.begin();self.assertTrue(verify_auth_url(url))
        self.assertFalse(verify_auth_url(url.replace("accounts.spotify.com","evil.test")))
        self.assertFalse(verify_auth_url(url.replace("127.0.0.1","example.test")))
        matrix=qr_matrix(url);svg=svg_for_auth(url)
        self.assertNotIn(url.encode(),svg);self.assertTrue(svg.startswith(b"<svg"))
        lib=ctypes.util.find_library("zbar")
        if not lib:self.skipTest("Independent QR decoder not installed")
        z=ctypes.CDLL(lib)
        # ZBar image scanner API. Decode grayscale raster independently.
        def sig(name,args,ret):
            f=getattr(z,name);f.argtypes=args;f.restype=ret;return f
        ptr=ctypes.c_void_p
        scanner_create=sig("zbar_image_scanner_create",[],ptr)
        scanner_destroy=sig("zbar_image_scanner_destroy",[ptr],None)
        image_create=sig("zbar_image_create",[],ptr)
        image_destroy=sig("zbar_image_destroy",[ptr],None)
        image_format=sig("zbar_image_set_format",[ptr,ctypes.c_ulong],None)
        image_size=sig("zbar_image_set_size",[ptr,ctypes.c_uint,ctypes.c_uint],None)
        image_data=sig("zbar_image_set_data",[ptr,ptr,ctypes.c_ulong,ptr],None)
        scan=sig("zbar_scan_image",[ptr,ptr],ctypes.c_int)
        first=sig("zbar_image_first_symbol",[ptr],ptr)
        symbol_data=sig("zbar_symbol_get_data",[ptr],ptr)
        symbol_len=sig("zbar_symbol_get_data_length",[ptr],ctypes.c_uint)
        w=len(matrix);scale=5;side=(w+8)*scale
        pixels=bytearray()
        for y in range(-4,w+4):
            row=bytes(0 if 0<=y<w and 0<=x<w and matrix[y][x] else 255 for x in range(-4,w+4))
            scaled=b"".join(bytes((v,))*scale for v in row)
            pixels+=scaled*scale
        raw=ctypes.create_string_buffer(bytes(pixels))
        scanner=scanner_create();image=image_create()
        self.assertTrue(scanner and image)
        try:
            image_format(image,int.from_bytes(b"Y800","little"));image_size(image,side,side)
            image_data(image,ctypes.cast(raw,ptr),len(pixels),None)
            self.assertGreaterEqual(scan(scanner,image),1)
            sym=first(image);self.assertTrue(sym)
            decoded=ctypes.string_at(symbol_data(sym),symbol_len(sym)).decode()
            self.assertEqual(decoded,url)
        finally:
            image_destroy(image);scanner_destroy(scanner)

class WebTests(unittest.TestCase):
    def setUp(self):
        with socket.socket() as s:
            s.bind(("127.0.0.1",0));port=s.getsockname()[1]
        self.mock=Mock(token(),player(),player(),response(204))
        self.c=SpotifyCompanion(Config(CLIENT,f"http://127.0.0.1:{port}/callback"),self.mock,clock=Clock())
        self.server=LoopbackServer(self.c)
        self.assertEqual(self.server.server_address[0],"127.0.0.1")
        self.thread=threading.Thread(target=self.server.serve_forever,daemon=True);self.thread.start()

    def tearDown(self):
        self.server.shutdown();self.thread.join(3);self.server.server_close()
        self.c.disconnect()

    def call(self,method,path,fields=None,headers=None):
        h=dict(headers or {})
        body=None
        if fields is not None:
            body=urlencode(fields);h["Content-Type"]="application/x-www-form-urlencoded"
        conn=http.client.HTTPConnection("127.0.0.1",self.c.config.port,timeout=5)
        conn.request(method,path,body,h);r=conn.getresponse();data=r.read();out=(r.status,dict(r.getheaders()),data);conn.close();return out

    def post(self,path,**fields):
        return self.call("POST",path,{"csrf":self.server.csrf,**fields},{"Origin":self.c.config.origin,"Sec-Fetch-Site":"same-origin"})

    def test_actual_loopback_flow_security(self):
        # No GET root provider access, Host & Origin controls, no raw callbacks logged.
        code,h,b=self.call("GET","/")
        self.assertEqual(code,200);self.assertEqual(h["Cache-Control"],"no-store");self.assertFalse(self.mock.requests)
        self.assertEqual(self.call("GET","/",headers={"Host":"attacker.test"})[0],403)
        self.assertEqual(self.call("POST","/authorize",{"csrf":self.server.csrf})[0],403)
        self.assertEqual(self.call("POST","/authorize",{"csrf":"wrong"},{"Origin":self.c.config.origin})[0],403)
        self.assertFalse(self.mock.requests)
        self.assertEqual(self.post("/authorize")[1]["Location"],"/connect")
        code,h,b=self.call("GET","/connect")
        self.assertEqual(code,200);self.assertIn(b"accounts.spotify.com/authorize",b);self.assertIn(b"Phone QR limitation",b);self.assertNotIn(ACCESS.encode(),b)
        self.assertEqual(self.call("GET","/qr.svg",headers={"Sec-Fetch-Site":"cross-site"})[0],403)
        qr=self.call("GET","/qr.svg",headers={"Sec-Fetch-Site":"same-origin"})
        self.assertEqual(qr[0],200);self.assertEqual(qr[1]["Content-Type"],"image/svg+xml")
        state=parse_qs(urlsplit(self.c.pending_url).query)["state"][0]
        stderr=io.StringIO()
        with contextlib.redirect_stderr(stderr):
            r=self.call("GET","/callback?"+urlencode({"state":state,"code":CODE}))
        self.assertEqual(r[:1],(303,));self.assertEqual(r[1]["Location"],"/")
        self.assertNotIn(CODE,stderr.getvalue());self.assertNotIn(ACCESS,stderr.getvalue())
        b=self.call("GET","/")[2];self.assertIn(b"Connected to Spotify",b)
        self.assertNotIn(ACCESS.encode(),b);self.assertNotIn(REFRESH.encode(),b);self.assertNotIn(CODE.encode(),b)
        self.assertEqual(self.post("/refresh")[0],303)
        b=self.call("GET","/")[2]
        self.assertIn(b"&lt;img",b);self.assertNotIn(b"<img src=x",b);self.assertNotIn(b"device-one",b)
        self.assertEqual(self.post("/player",action="pause")[0],303)
        self.assertIn(b"acknowledged",self.call("GET","/")[2])
        self.assertEqual(len(self.mock.requests),4)
        self.assertEqual(self.post("/disconnect")[0],303);self.assertFalse(self.c.connected);self.assertEqual(len(self.mock.requests),4)

if __name__=="__main__":unittest.main()
