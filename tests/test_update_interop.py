#!/usr/bin/env python3
"""C/Python transaction compatibility and actual CLI entry points (host only)."""
import hashlib
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

root=Path(__file__).resolve().parents[1]
REL=Path("switch/Plaza-NX2/Plaza-NX2.nro")
COMMIT="1234567890abcdef1234567890abcdef12345678"
py=[sys.executable,str(root/"tools/plaza_update.py")]
c=[os.environ.get("PLZ_UPDATECTL",str(root/"build-host/plaza_updatectl" if (root/"build-host/plaza_updatectl").exists() else root/"plaza_updatectl"))]
def run(args,success=True):
 p=subprocess.run([str(x) for x in args],capture_output=True,text=True,timeout=20)
 if (p.returncode==0)!=success:raise AssertionError((args,p.returncode,p.stdout,p.stderr))
 return p.stdout+p.stderr
def sha(data):return hashlib.sha256(data).hexdigest()
def nro(seed,version,title=b"Plaza-NX2 Test"):
 b=bytearray(128+56+0x4000);b[0]=seed;b[16:20]=b"NRO0";struct.pack_into("<I",b,24,128)
 b[128:132]=b"ASET";struct.pack_into("<QQ",b,128+24,56,0x4000)
 b[184:184+len(title)]=title
 b[184+0x200:184+0x200+len(b"Plaza-NX2")]=b"Plaza-NX2"
 b[184+0x3060:184+0x3060+len(version)]=version
 return bytes(b)
def package(root,data):
 p=root/REL;p.parent.mkdir(parents=True)
 p.write_bytes(data);(root/"SHA256SUMS.txt").write_text(f"{sha(data)}  {REL.as_posix()}\n",encoding="ascii")
 (root/"BUILD-COMMIT.txt").write_text(COMMIT+"\n",encoding="ascii")
def python_stage(sd,pkg,old,new,success=True):
 return run(py+["stage","--sd",sd,"--package",pkg,"--confirm-current",old,"--confirm-candidate",new,"--confirm-commit",COMMIT],success)
def python_status(sd,new,phase):
 assert f"State: {phase}" in run(py+["status","--sd",sd,"--request",new])
with tempfile.TemporaryDirectory(prefix="plz-update-interop-") as tmp:
 t=Path(tmp);sd=t/"sd";live=sd/REL;live.parent.mkdir(parents=True)
 old=nro(1,b"0.1.0");new=nro(2,b"0.2.0");n2=nro(3,b"0.3.0");n3=nro(4,b"0.4.0")
 live.write_bytes(old);(sd/"hbmenu.nro").write_bytes(b"untouched root")
 (live.parent/"config").mkdir();(live.parent/"config/settings.v1").write_bytes(b"untouched settings")
 pkg=t/"package";package(pkg,new)
 assert sha(new) in run(py+["probe","--sd",sd,"--package",pkg])
 assert sha(old) in run(c+["probe",sd,pkg])
 run(c+["stage",sd,pkg,sha(old),sha(new),COMMIT])
 assert live.read_bytes()==old
 python_status(sd,sha(new),"pending")
 run(py+["apply","--sd",sd,"--request",sha(new)],False)
 run(py+["apply","--sd",sd,"--request",sha(new),"--offline-confirm"])
 assert live.read_bytes()==new
 assert "Applied to offline SD" in run(c+["status",sd,sha(new)])
 run(c+["rollback",sd,sha(new),sha(old),"--offline-confirm"])
 assert live.read_bytes()==old
 python_status(sd,sha(new),"rolled-back")
 pkg2=t/"package2";package(pkg2,n2)
 python_stage(sd,pkg2,"0"*64,sha(n2),False)
 python_stage(sd,pkg2,sha(old),sha(n2))
 assert "Staged; not applied" in run(c+["status",sd,sha(n2)])
 run(c+["apply",sd,sha(n2),"--offline-confirm"])
 python_status(sd,sha(n2),"applied")
 run(py+["rollback","--sd",sd,"--request",sha(n2),"--confirm-previous","0"*64,"--offline-confirm"],False)
 assert live.read_bytes()==n2
 run(py+["rollback","--sd",sd,"--request",sha(n2),"--confirm-previous",sha(old),"--offline-confirm"])
 assert live.read_bytes()==old
 pkg3=t/"package3";package(pkg3,n3);python_stage(sd,pkg3,sha(old),sha(n3))
 tx=live.parent/".plaza-update"/sha(n3);(tx/"install.tmp").write_bytes(n3);live.rename(tx/"previous.bin")
 python_status(sd,sha(n3),"recovery-required")
 live.write_bytes(b"unexpected user file")
 run(py+["recover","--sd",sd,"--request",sha(n3),"--confirm-previous",sha(old),"--offline-confirm"],False)
 assert live.read_bytes()==b"unexpected user file";live.unlink()
 run(py+["recover","--sd",sd,"--request",sha(n3),"--confirm-previous",sha(old),"--offline-confirm"])
 assert live.read_bytes()==old and (tx/"previous.bin").read_bytes()==old
 assert "Previous executable restored" in run(c+["status",sd,sha(n3)])
 # Reject manifest path differing by even one character before any stage.
 pkg4=t/"package4";bad=nro(5,b"0.5.0");package(pkg4,bad)
 (pkg4/"SHA256SUMS.txt").write_text(f"{sha(bad)}  switch/Plaza-NX2/Plaza-NX2xnro\n")
 run(py+["probe","--sd",sd,"--package",pkg4],False)
 assert not (live.parent/".plaza-update"/sha(bad)).exists()
 # Symlink source and root rejected. Strict host checks are actual Linux tests.
 path=pkg4/REL;path.unlink();path.symlink_to(live)
 (pkg4/"SHA256SUMS.txt").write_text(f"{sha(old)}  {REL.as_posix()}\n")
 run(py+["probe","--sd",sd,"--package",pkg4],False)
 link=t/"sd-link";link.symlink_to(sd,target_is_directory=True)
 run(py+["probe","--sd",link,"--package",pkg],False)
 assert (sd/"hbmenu.nro").read_bytes()==b"untouched root" and (live.parent/"config/settings.v1").read_bytes()==b"untouched settings"
 print("PASS C stage -> Python apply -> C rollback, Python stage -> C apply -> Python rollback, Python interruption recovery, strict source and confirmation, root/config preserved")
