import contextlib
import io
import json
import threading
import unittest
import urllib.parse
import urllib.request
import unittest.mock as mock
from discord_companion import *

class CompanionTests(unittest.TestCase):
    def setUp(self):
        self.flow = Flow.new('123456789012345678')

    def callback(self, **kw):
        data = {'state': self.flow.state, 'iss': ORIGIN, 'code': 'fake-code'}
        data.update(kw)
        return CALLBACK + '?' + urllib.parse.urlencode(data)

    def test_pkce(self):
        parts = urllib.parse.urlsplit(self.flow.url())
        q = urllib.parse.parse_qs(parts.query)
        self.assertEqual(parts.netloc, 'discord.com')
        self.assertEqual(q['scope'], ['identify'])
        self.assertEqual(q['redirect_uri'], [REDIRECT])
        self.assertEqual(q['code_challenge_method'], ['S256'])
        self.assertEqual(q['code_challenge'], [base64.urlsafe_b64encode(hashlib.sha256(self.flow.verifier.encode()).digest()).decode().rstrip('=')])
        self.assertNotIn(self.flow.verifier, self.flow.url())
        self.assertNotEqual(self.flow.state, Flow.new(self.flow.client_id).state)
        self.assertEqual(q['prompt'], ['consent'])

    def test_callback_rejections(self):
        self.assertEqual(self.flow.callback(self.callback()), 'fake-code')
        for path in [self.callback(state='wrong'), self.callback(iss='https://evil.invalid'),
                     self.callback(code=''), self.callback(code='with\r\n'), self.callback()+'&code=duplicate',
                     self.callback(state='é'), '/wrong?code=x', self.callback(error='access_denied'),
                     self.callback() + '&x=' + 'x'*4096]:
            with self.subTest(path=path[:80]), self.assertRaises(CompanionError):
                self.flow.callback(path)

    def test_loopback(self):
        received = []
        jobs = []
        def fake_browser(_url):
            def visit():
                opener = urllib.request.build_opener(urllib.request.ProxyHandler({}))
                for path in (self.callback(state='wrong'), self.callback()):
                    try:
                        with opener.open(f'http://127.0.0.1:{PORT}'+path, timeout=3) as r:
                            received.append(r.status)
                            self.assertEqual(r.headers['Cache-Control'], 'no-store')
                            self.assertNotIn(b'fake-code', r.read())
                    except urllib.error.HTTPError as e:
                        received.append(e.code); e.close()
            job = threading.Thread(target=visit, daemon=True)
            jobs.append(job)
            job.start()
            return True
        self.assertEqual(wait_for_code(self.flow, fake_browser, 4), 'fake-code')
        jobs[0].join(4)
        self.assertFalse(jobs[0].is_alive())
        self.assertEqual(received, [400, 200])

    def test_cancel_timeout_no_browser(self):
        with self.assertRaisesRegex(CompanionError, 'system browser'):
            wait_for_code(self.flow, lambda _: False)
        with self.assertRaisesRegex(CompanionError, 'timed out'):
            wait_for_code(self.flow, lambda _: True, 0.1)

    def test_profile_allowlist_minimization(self):
        calls = []
        def fake(path, form=None, token=None):
            calls.append(path)
            if path == '/oauth2/token':
                self.assertEqual(form['code_verifier'], self.flow.verifier)
                self.assertEqual(form['redirect_uri'], REDIRECT)
                self.assertNotIn('client_secret', form)
                return {'token_type':'Bearer','scope':'identify','expires_in':3600,'access_token':'synthetic-token','refresh_token':'not-retained'}
            self.assertEqual(token, 'synthetic-token')
            return {'id':'1234','username':'mock_user','global_name':'Test Account','email':'unrequested','mfa_enabled':True}
        p = read_profile(self.flow, 'fake-code', fake)
        self.assertEqual(p, {'username':'mock_user','display_name':'Test Account'})
        self.assertEqual(calls, ['/oauth2/token','/users/@me'])

    def test_opt_in_guilds(self):
        flow = Flow.new(self.flow.client_id, True)
        def fake(path, **kw):
            if path.endswith('/token'):
                return {'token_type':'Bearer','scope':'guilds identify','expires_in':3600,'access_token':'test-token'}
            if path.endswith('@me'):
                return {'id':'123','username':'mock','global_name':None}
            self.assertEqual(path, '/users/@me/guilds?limit=200')
            return [{'id':'456','name':'Test Guild','permissions':'8','icon':'fake'}]
        self.assertEqual(read_profile(flow,'fake-code',fake), {'username':'mock','display_name':'mock','guild_names':['Test Guild']})

    def test_reject_token_scope_and_header_injection(self):
        base={'token_type':'Bearer','scope':'identify','expires_in':3600,'access_token':'test-token'}
        for changes in ({'scope':'identify guilds'}, {'scope':'email'}, {'token_type':'Bot'}, {'access_token':'x\r\nsecret'}, {'expires_in':0}, {'expires_in':True}):
            with self.subTest(changes=changes), self.assertRaises(CompanionError):
                exchange(self.flow,'fake-code',lambda *_a,**_k:{**base,**changes})
        for path in ('/users/@me/messages','https://evil.invalid','/gateway','/users/@me/connections'):
            with self.assertRaises(CompanionError):
                request_json(path,token='synthetic-token')

    def test_invalid_unicode_metadata(self):
        for value in ('\x1b[31m','x\ny','\u202eabc','', 'x'*101):
            with self.assertRaises(CompanionError): clean_name(value)

    def test_declined_gate(self):
        with mock.patch('sys.argv',['companion','--client-id',self.flow.client_id]), mock.patch('builtins.input',return_value='no'), mock.patch('discord_companion.wait_for_code') as browser, contextlib.redirect_stdout(io.StringIO()) as stdout:
            self.assertEqual(main(),0)
            browser.assert_not_called()
            self.assertIn('Cancelled',stdout.getvalue())

    def test_transport_no_redirect_no_proxy(self):
        self.assertIsNone(NoRedirect().redirect_request(None,None,None,None,None))
        for code,msg in ((429,'rate limit'),(401,'authorization failed'),(302,'request failed')):
            with mock.patch('urllib.request.build_opener') as build:
                build.return_value.open.side_effect=urllib.error.HTTPError('https://discord.com/api/v10/users/@me',code,'sensitive body',{},io.BytesIO(b'sensitive-token'))
                with self.assertRaisesRegex(CompanionError,msg): request_json('/users/@me',token='test-token')
                self.assertIsInstance(build.call_args.args[0], urllib.request.ProxyHandler)
                self.assertEqual(build.call_args.args[0].proxies,{})
                self.assertIsInstance(build.call_args.args[1], NoRedirect)

if __name__ == '__main__': unittest.main()
