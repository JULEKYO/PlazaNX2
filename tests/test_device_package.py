#!/usr/bin/env python3
"""Synthetic header test only; real native output is checked by CI."""
import hashlib, pathlib, struct, tempfile, subprocess
root=pathlib.Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory() as tmp:
    p=pathlib.Path(tmp)
    nro=p/"test.nro"
    out=p/"package"
    data=bytearray(128+56+0x4000)
    data[16:20]=b"NRO0"
    struct.pack_into("<I",data,24,128)
    data[128:132]=b"ASET"
    struct.pack_into("<QQ",data,128+24,56,0x4000)
    nro.write_bytes(data)
    args=["python3",str(root/"ci/package_device_test.py"),"--nro",str(nro),"--out",str(out),"--commit","a"*40,"--docs",str(root/"docs/DEVICE-TEST.pl.md")]
    subprocess.run(args,check=True)
    expected=hashlib.sha256(data).hexdigest()
    assert (out/"switch/Plaza-NX2/Plaza-NX2.nro").read_bytes()==data
    assert (out/"SHA256SUMS.txt").read_text().split()[0]==expected
    assert (out/"BUILD-COMMIT.txt").read_text().strip()=="a"*40
    assert sorted(str(f.relative_to(out)) for f in out.rglob("*") if f.is_file())==["BUILD-COMMIT.txt","SHA256SUMS.txt","TEST-PL.md","switch/Plaza-NX2/Plaza-NX2.nro"]
    assert subprocess.run(args,capture_output=True).returncode!=0
    data[16:20]=b"BAD!"
    nro.write_bytes(data)
    args[args.index("--out")+1]=str(p/"invalid")
    assert subprocess.run(args,capture_output=True).returncode!=0
    assert not (p/"invalid").exists()
print("PASS: bounded test NRO package, exact hash/commit, no root overwrite, malformed file rejected")
