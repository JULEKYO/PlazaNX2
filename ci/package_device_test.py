#!/usr/bin/env python3
"""Stage version-matched ordinary NRO only, with bounded output and SHA256."""
import argparse, hashlib, pathlib, re, shutil, struct

def stage(nro: pathlib.Path, root: pathlib.Path, commit: str, docs: pathlib.Path):
    if not re.fullmatch(r"[a-f0-9]{40}",commit):
        raise SystemExit("Expected exact source commit SHA")
    n=nro.stat().st_size
    if n<128 or n>8*1024*1024:
        raise SystemExit("Invalid or oversized test NRO")
    data=nro.read_bytes()
    if data[16:20]!=b"NRO0":
        raise SystemExit("Not a native NRO")
    nro_size=struct.unpack_from("<I",data,24)[0]
    if nro_size<128 or nro_size+56>len(data) or data[nro_size:nro_size+4]!=b"ASET":
        raise SystemExit("Missing bounded asset header")
    nacp_offset,nacp_size=struct.unpack_from("<QQ",data,nro_size+24)
    if nacp_size!=0x4000 or nacp_offset<56 or nro_size+nacp_offset+nacp_size>len(data):
        raise SystemExit("Missing bounded NACP")
    dest=root/"switch"/"Plaza-NX2"/"Plaza-NX2.nro"
    dest.parent.mkdir(parents=True,exist_ok=False)
    dest.write_bytes(data)
    shutil.copyfile(docs,root/"TEST-PL.md")
    (root/"BUILD-COMMIT.txt").write_text(commit+"\n",encoding="ascii")
    hash_value=hashlib.sha256(data).hexdigest()
    (root/"SHA256SUMS.txt").write_text(hash_value+"  switch/Plaza-NX2/Plaza-NX2.nro\n",encoding="ascii")
    print("Device-test NRO:",n,hash_value,commit)
if __name__=="__main__":
    p=argparse.ArgumentParser()
    p.add_argument("--nro",type=pathlib.Path,required=True)
    p.add_argument("--out",type=pathlib.Path,required=True)
    p.add_argument("--commit",required=True)
    p.add_argument("--docs",type=pathlib.Path,default=pathlib.Path("docs/DEVICE-TEST.pl.md"))
    a=p.parse_args()
    stage(a.nro,a.out,a.commit,a.docs)
