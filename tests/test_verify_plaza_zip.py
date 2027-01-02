#!/usr/bin/env python3
# SPDX-License-Identifier: ISC
import hashlib, pathlib, struct, tempfile, zipfile, sys
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parents[1]/"tools"))
from verify_plaza_zip import verify,Invalid,APP
NRO=APP+"Plaza-NX2.nro"
data=bytearray(128+56+0x4000)
data[16:20]=b"NRO0";struct.pack_into("<I",data,24,128)
data[128:132]=b"ASET";struct.pack_into("<QQ",data,152,56,0x4000)
manifest=hashlib.sha256(data).hexdigest()+"  "+NRO+"\n"
with tempfile.TemporaryDirectory() as temp:
    path=pathlib.Path(temp)/"x.zip"
    def build(files):
        with zipfile.ZipFile(path,"w",zipfile.ZIP_DEFLATED) as z:
            for n,b in files: z.writestr(n,b)
    def bad(files,**kw):
        build(files)
        try: verify(path,**kw)
        except Invalid: return
        raise AssertionError("accepted invalid test")
    base=[(NRO,data),("BUILD-COMMIT.txt","a"*40+"\n"),("SHA256SUMS.txt",manifest)]
    build(base);assert verify(path,"a"*40)[2]=="diagnostic"
    sd=[(NRO,data),(APP+"notices/BUILD-COMMIT.txt","a"*40+"\n"),(APP+"notices/SHA256SUMS.txt",manifest),(APP+"builtin/quiet-orbit.opus",b"fixture"),(APP+"builtin/click.wav",b"fixture")]
    build(sd);assert verify(path)[2]=="SD-ready"
    build(sd+[(APP+"builtin/cloud-lantern.mp3",b"fixture")]);assert verify(path)[2]=="SD-ready"
    build(base+[("optional/builtin/cloud-lantern.mp3",b"fixture")]);assert verify(path)[2]=="diagnostic"
    bad(sd+[(APP+"builtin/other.mp3",b"x")])
    bad(base+[("optional/builtin/cloud-lantern.mp3",b"x"),("optional/builtin/cloud-lantern.mp3/child",b"x")])
    bad(sd+[("hbmenu.nro",data)])
    bad(base+[("../bad",b"x")])
    bad(base+[("build-commit.TXT",b"x")])
    bad(base+[("optional/sfx/click.wav/child",b"x")])
    bad(base+[("switch/Plaza-NX2/config/save.dat",b"x")])
    bad([(NRO,b"x"),*base[1:]])
    bad(base,expected_commit="b"*40)
    bad(base,expected_sha="b"*64)
    bad(base+[("optional/QUIET-ORBIT.txt",b"x"),("optional/QUIET-ORBIT.txt/child",b"x")])
print("PASS ZIP validation: exact NRO/hash/commit, clean layout, traversal, casefold, collision, config/root and hash rejection")
