#!/usr/bin/env python3
"""Real binary USB-container round trips over injected stdio transport."""
import os, pathlib, struct, subprocess, tempfile
ROOT=pathlib.Path(__file__).resolve().parents[1]
def frame(op,tx,*a,kind=1):
    return struct.pack("<IHHI",12+4*len(a),kind,op,tx)+struct.pack("<"+"I"*len(a),*a)
def packet(pipe):
    h=pipe.read(12)
    assert len(h)==12,h
    n,t,op,tx=struct.unpack("<IHHI",h)
    assert 12<=n<=8*1024*1024+12
    b=pipe.read(n-12);assert len(b)==n-12
    return t,op,tx,b
class Client:
    def __init__(self,exe,sd):
        self.p=subprocess.Popen([exe,str(sd),"--confirm-read-only-share"],stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=subprocess.PIPE)
    def ask(self,op,tx,*a,data=False,rc=0x2001,params=b""):
        f=frame(op,tx,*a)
        # Native USB adapter must reassemble fragmented byte reads; stdio harness
        # exercises fragmented command header and payload via actual OS pipes.
        self.p.stdin.write(f[:5]);self.p.stdin.flush();self.p.stdin.write(f[5:]);self.p.stdin.flush()
        body=None
        if data:
            t,o,x,body=packet(self.p.stdout);assert (t,o,x)==(2,op,tx),(t,o,x,body)
        assert packet(self.p.stdout)==(3,rc,tx,params)
        return body
    def close(self,code=0):
        self.p.stdin.close();err=self.p.stderr.read();assert self.p.wait(timeout=5)==code,err;assert not self.p.stdout.read()
def read_str(b,at):
    n=b[at];at+=1
    if n==0:return "",at
    s=b[at:at+2*n].decode("utf-16le");assert s[-1]=="\0"
    return s[:-1],at+2*n
def arr16(b,at):
    n=struct.unpack_from("<I",b,at)[0]
    return struct.unpack_from("<"+"H"*n,b,at+4),at+4+2*n
with tempfile.TemporaryDirectory() as td:
    d=pathlib.Path(td);exe=d/"mtp"
    flags=["-g","-no-pie","-fsanitize=address,undefined"] if os.environ.get("PLZ_MTP_SANITIZE")=="1" else ["-O2"]
    subprocess.run(["cc","-std=c11","-pedantic","-Wall","-Wextra","-Werror",*flags,"-I"+str(ROOT/"src/transfer"),*[str(ROOT/p) for p in ("src/transfer/mtp_responder.c","src/transfer/mtp_posix_store.c","tools/plaza_mtp_stdio.c")],"-o",str(exe)],check=True)
    sd=d/"sd";share=sd/"switch/Plaza-NX2/transfer";share.mkdir(parents=True)
    private=sd/"save.dat";private.write_bytes(b"PRIVATE")
    config=share.parent/"config";config.mkdir();(config/"preferences").write_bytes(b"settings")
    root_hb=sd/"hbmenu.nro";root_hb.write_bytes(b"original")
    alpha=bytes(range(256))*257;beta=b"hello portable transfer"
    (share/"a.bin").write_bytes(alpha);(share/"b.txt").write_bytes(beta);(share/"empty.txt").write_bytes(b"")
    (share/".hidden").write_bytes(b"hidden");(share/"directory").mkdir();(share/"directory/inside.txt").write_bytes(b"inside")
    (share/"symlink").symlink_to(private);os.link(private,share/"hardlink");os.mkfifo(share/"fifo")
    (share/"bad:name").write_text("unsafe");(share/"bigger.bin").touch();os.truncate(share/"bigger.bin",8*1024*1024+1)
    def sentinels():return {private:private.read_bytes(),root_hb:root_hb.read_bytes(),config/"preferences":(config/"preferences").read_bytes()}
    before=sentinels()
    assert subprocess.run([exe,str(sd)],capture_output=True).returncode==2
    c=Client(exe,sd)
    dev=c.ask(0x1001,0,data=True);assert struct.unpack_from("<HIH",dev)==(100,0xffffffff,110)
    _,at=read_str(dev,8);at+=2
    ops,at=arr16(dev,at);assert 0x1009 in ops and 0x101b in ops and 0x9803 in ops and 0x100d not in ops
    for _ in range(3):a,at=arr16(dev,at);assert not a
    formats,at=arr16(dev,at);assert formats==(0x3000,)
    manufacturer,at=read_str(dev,at);assert manufacturer=="Plaza-NX2"
    assert c.ask(0x1007,0,0xffffffff,rc=0x2003) is None
    c.ask(0x1002,0,0,rc=0x201d);c.ask(0x1002,0,55)
    c.ask(0x1002,0,56,rc=0x201e,params=struct.pack("<I",55))
    st=c.ask(0x1004,1,data=True);assert struct.unpack("<II",st)==(1,0x10001)
    st=c.ask(0x1005,2,0x10001,data=True);assert struct.unpack_from("<HHHQQI",st)==(4,1,1,0,0,0xffffffff)
    c.ask(0x1004,2,rc=0x2004)
    c.ask(0x1006,3,0xffffffff,0,0xffffffff,params=struct.pack("<I",3))
    handles=c.ask(0x1007,4,0x10001,0,0xffffffff,data=True);assert struct.unpack("<4I",handles)==(3,1,2,3)
    info=c.ask(0x1008,5,1,data=True);assert struct.unpack_from("<IHHI",info)==(0x10001,0x3000,1,len(alpha))
    assert read_str(info,52)[0]=="a.bin"
    assert c.ask(0x1009,6,1,data=True)==alpha
    assert c.ask(0x1009,7,3,data=True)==b""
    assert c.ask(0x101b,8,2,6,7,data=True,params=struct.pack("<I",7))==beta[6:13]
    assert c.ask(0x101b,9,2,len(beta),0xffffffff,data=True,params=struct.pack("<I",0))==b""
    c.ask(0x101b,10,2,len(beta)+1,9,rc=0x201d)
    c.ask(0x1009,11,0xffffffff,rc=0x2009)
    c.ask(0x1007,12,0x9999,rc=0x2008)
    c.ask(0x1007,13,0x10001,0xa000,rc=0x2014)
    c.ask(0x1007,14,0x10001,0,2,rc=0x201a)
    q=c.ask(0x9801,15,0x3000,data=True);assert 0xdc07 in arr16(q,0)[0]
    desc=c.ask(0x9802,16,0xdc04,0x3000,data=True);assert struct.unpack_from("<HHB",desc)==(0xdc04,8,0)
    p=c.ask(0x9803,17,2,0xdc07,data=True);assert read_str(p,0)[0]=="b.txt"
    p=c.ask(0x9803,18,1,0xdc04,data=True);assert struct.unpack("<Q",p)==(len(alpha),)
    for tx,op in enumerate((0x100b,0x100c,0x100d,0x100f,0x1019,0x101a,0x9804,0x9806,0x9808),19):c.ask(op,tx,1,rc=0x200e)
    c.ask(0xdead,28,rc=0x2005)
    # Session handle survives no file substitution. New contents are not read
    # until user starts a fresh session (even then only the same dedicated share).
    (share/"b.txt").write_bytes(b"CHANGED")
    c.ask(0x1009,29,2,rc=0x200f)
    (share/"a.bin").unlink();(share/"a.bin").symlink_to(private)
    c.ask(0x1009,30,1,rc=0x200f)
    c.ask(0x1003,31);c.ask(0x1002,0,99)
    h=c.ask(0x1007,1,0xffffffff,data=True);assert struct.unpack("<3I",h)==(2,1,2)
    assert c.ask(0x1009,2,1,data=True)==b"CHANGED"
    # Move the authorized directory away and substitute another directory;
    # previously approved root identity becomes invalid and no object is read.
    renamed=share.with_name("formerly-transfer");share.rename(renamed);share.mkdir();(share/"b.txt").write_bytes(b"secret replacement")
    c.ask(0x1009,3,1,rc=0x200f);c.ask(0x1003,4);c.ask(0x1002,0,100,rc=0x2002);c.close()
    assert sentinels()==before
    (share/"b.txt").unlink();share.rmdir();renamed.rename(share)
    # Oversized/invalid/truncated container must disconnect instead of allocating
    # or treating arbitrary bytes as a filesystem path.
    for bad in (struct.pack("<IHHI",0xffffffff,1,0x1009,1),frame(0x100d,0,kind=2),struct.pack("<IHHI",11,1,0x1001,0),b"X"*5):
        c=Client(exe,sd);c.p.stdin.write(bad);c.close(3)
    # More than the cap is rejected before exposing a partial mapping.
    for i in range(129):(share/f"extra-{i:03}.txt").write_bytes(b"x")
    c=Client(exe,sd);c.ask(0x1002,0,1,rc=0x2002);c.close()
    # Symlink in fixed share path or selected root rejected.
    share.rename(renamed);share.symlink_to(renamed,target_is_directory=True)
    assert subprocess.run([exe,str(sd),"--confirm-read-only-share"],capture_output=True).returncode==2
    symlink=d/"alias";symlink.symlink_to(sd,target_is_directory=True)
    assert subprocess.run([exe,str(symlink),"--confirm-read-only-share"],capture_output=True).returncode==2
    assert subprocess.run([exe,str(sd)+"//not-a-root","--confirm-read-only-share"],capture_output=True).returncode==2
    assert sentinels()==before
print("PASS MTP binary responder: discovery, metadata, read-only properties, complete and partial exact bytes, strict transaction lifecycle, mutation/unknown handle/read-only rejection, path/symlink/hardlink/cap protection, malformed frame disconnect")
