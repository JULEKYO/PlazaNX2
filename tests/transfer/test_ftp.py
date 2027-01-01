#!/usr/bin/env python3
"""Actual loopback FTP interoperability tests, no network external to host."""
import contextlib,ftplib,io,os,pathlib,socket,subprocess,tempfile,time
HERE=pathlib.Path(__file__).resolve().parents[1]
BIN=os.environ.get('PLZ_FTP_TEST_BIN','/tmp/plz-ftp-test-host')
NATIVE=os.environ.get('PLZ_FTP_NATIVE_RECORDING')=='1'
@contextlib.contextmanager
def server(root,upload=False,rate=0,limit=0):
 sr,sw=os.pipe();tr,tw=os.pipe();p=subprocess.Popen([BIN,str(root),str(sw),str(tr),str(int(upload)),str(rate),str(limit)],pass_fds=(sw,tr),stdout=subprocess.PIPE,stderr=subprocess.PIPE,text=False)
 os.close(sw);os.close(tr);info=b''
 while len(info)<34:
  data=os.read(sr,34-len(info))
  if not data:break
  info+=data
 os.close(sr);assert len(info)==34,(p.poll(),p.stderr.read() if p.poll() is not None else None)
 port=int.from_bytes(info[:2],'big');password=info[2:].decode('ascii');assert len(password)==32 and port>1024
 class Server:
  def close(self):
   if self.output is None:
    os.write(tw,b'x');os.close(tw);out,err=p.communicate(timeout=10);assert p.returncode==0,(p.returncode,err);assert password.encode() not in out+err;self.output=out.decode();assert 'running=0' in self.output
  output=None
  def login(self):
   f=ftplib.FTP();f.connect('127.0.0.1',port,timeout=5);assert 'UNENCRYPTED' in f.getwelcome();f.login('plaza',password);f.voidcmd('TYPE I');return f
  def raw(self):
   f=ftplib.FTP();f.connect('127.0.0.1',port,timeout=5);return f
 s=Server();s.port=port;s.password=password
 try:yield s
 finally:s.close()
def denied(fn):
 try:fn()
 except ftplib.error_perm:return
 raise AssertionError('Expected access rejection')
def get(f,name,rest=None):
 b=io.BytesIO();f.retrbinary('RETR '+name,b.write,rest=rest);return b.getvalue()
with tempfile.TemporaryDirectory(prefix='plz-ftp-') as tmp:
 base=pathlib.Path(tmp);root=base/'Plaza-NX2'/'transfer';root.mkdir(parents=True);shared=root/'Shared Ω';shared.mkdir();incoming=root/'incoming';incoming.mkdir();(shared/'saves').mkdir();(shared/'saves'/'Private.bin').write_bytes(b'PRIVATE');(shared/'hello world.bin').write_bytes(b'0123456789');outside=base/'secret.bin';outside.write_bytes(b'KEEP');(shared/'symlink.bin').symlink_to(outside);(shared/'outside-link').symlink_to(base,target_is_directory=True);os.link(outside,shared/'hard.bin');(shared/'.hidden').write_bytes(b'HIDDEN')
 large=shared/'large.bin';size=5*1024**3+3
 with large.open('wb') as f:f.seek(size-3);f.write(b'END')
 with server(root) as s:
  f=s.raw();denied(lambda:f.sendcmd('PASV'));denied(lambda:f.login('plaza','incorrect'));f.login('plaza',s.password);f.voidcmd('TYPE I');f.cwd('Shared Ω');assert f.pwd()=='/Shared Ω';names=dict(f.mlsd());assert set(names)=={'hello world.bin','large.bin'},names;assert int(names['large.bin']['size'])==size;assert 'type=file;size=10;' in f.sendcmd('MLST hello world.bin');assert 'type=dir;' in f.sendcmd('MLST /Shared Ω');assert get(f,'hello world.bin')==b'0123456789';assert get(f,'hello world.bin',rest=4)==b'456789';assert f.size('large.bin')==size;assert get(f,'large.bin',rest=size-3)==b'END';denied(lambda:f.sendcmd('CWD ..'));denied(lambda:f.cwd('saves'));denied(lambda:get(f,'symlink.bin'));denied(lambda:get(f,'hard.bin'));denied(lambda:f.cwd('outside-link'));denied(lambda:f.sendcmd('PORT 127,0,0,1,1,1'));denied(lambda:f.storbinary('STOR /incoming/deny.bin',io.BytesIO(b'x')));assert not (incoming/'deny.bin').exists()
  # Same-subnet but different control peer must never receive the data.
  host,port=f.makepasv();evil=socket.socket();evil.bind(('127.0.0.2',0));evil.settimeout(4);evil.connect((host,port));legit=socket.create_connection((host,port),timeout=4);f.sendcmd('RETR hello world.bin');assert evil.recv(32)==b'';data=b''
  while True:
   part=legit.recv(64)
   if not part:break
   data+=part
  assert data==b'0123456789';legit.close();evil.close();f.voidresp();f.quit()
 assert outside.read_bytes()==b'KEEP'
 if NATIVE:
  assert 'native_recording' in s.output and 'maxoffset=5368709120' in s.output,s.output
 # A fresh session creates a different password; brute force closes after 3 failures.
 with server(root) as one:
  first=one.password
 with server(root) as two:
  assert first!=two.password;f=two.raw()
  for _ in range(3):denied(lambda:f.login('plaza','incorrect'))
  f.close();two.close();assert 'failures=3' in two.output
 if not NATIVE:
  with server(root,upload=True,limit=1024**2) as s:
   f=s.login();payload=bytes(range(256))*100;f.sendcmd(f'ALLO {len(payload)}');f.storbinary('STOR /incoming/first.bin',io.BytesIO(payload));assert (incoming/'first.bin').read_bytes()==payload
   f.sendcmd('ALLO 1');denied(lambda:f.storbinary('STOR /incoming/first.bin',io.BytesIO(b'!')));assert (incoming/'first.bin').read_bytes()==payload
   f.sendcmd('ALLO 1');denied(lambda:f.storbinary('STOR /Shared Ω/blocked.bin',io.BytesIO(b'!')));assert not (shared/'blocked.bin').exists()
   denied(lambda:f.storbinary('STOR /incoming/unknown.bin',io.BytesIO(b'abc')))
   f.sendcmd('ALLO 10');
   try:f.storbinary('STOR /incoming/short.bin',io.BytesIO(b'abc'))
   except ftplib.error_temp:pass
   else:raise AssertionError('Partial upload reported successful')
   assert not (incoming/'short.bin').exists();assert not any(x.name.startswith('.plz-upload') for x in incoming.iterdir());f.quit()
 # Real throttling and measured completion bytes; do not time the native device.
 (shared/'rate.bin').write_bytes(b'z'*65536)
 with server(root,rate=256*1024) as s:
  f=s.login();start=time.monotonic();assert get(f,'/Shared Ω/rate.bin')==b'z'*65536;elapsed=time.monotonic()-start;assert .20<=elapsed<5,elapsed;f.quit();s.close();assert 'bytes=65536 total=65536' in s.output,s.output
 if NATIVE:
  # Native is read-only. Cancel a long-lived throttled ordinary file download
  # and verify all native recording file/dir/socket handles close on join.
  with server(root,rate=1024) as s:
   f=s.login();d=f.transfercmd('RETR /Shared Ω/large.bin',rest=size-65536);assert d.recv(128);t=time.monotonic();s.close();assert time.monotonic()-t<3;d.close();f.close();assert 'state=6' in s.output and 'native_recording' in s.output,s.output
 else:
  # Cancellation while holding a partial active upload: temp never promoted.
  with server(root,upload=True,rate=1024) as s:
   f=s.login();f.sendcmd('ALLO 65536');d=f.transfercmd('STOR /incoming/cancel.bin');d.sendall(b'x'*1024);time.sleep(.03);t=time.monotonic();s.close();assert time.monotonic()-t<3;d.close();f.close();assert not (incoming/'cancel.bin').exists() and not any(x.name.startswith('.plz-upload') for x in incoming.iterdir());assert 'state=6' in s.output,s.output
 assert outside.read_bytes()==b'KEEP' and (shared/'saves'/'Private.bin').read_bytes()==b'PRIVATE'
print('PASS '+('native read-only Fs recording + real loopback sockets' if NATIVE else 'host passive FTP')+': auth/peer binding, fresh credentials and lockout, Unicode/space listing, 5 GiB sparse SIZE+REST, symlink/hardlink/private rejection, read-only default, bandwidth throttle, cancellation and cleanup'+(' (native uploads unavailable)' if NATIVE else ', declared-size atomic upload/no-clobber'))
