#!/usr/bin/env python3
"""Host adapter control-flow regression, not libounce linking/console hardware."""
from pathlib import Path
import tempfile
import subprocess
import os
import struct
import hashlib

root=Path(__file__).resolve().parents[1]
src=[root/"src/platform/switch2_smoke.c", root/"src/app/session.c",
     root/"src/core/library.c", root/"src/discovery/scan.c",root/"src/discovery/nro_metadata.c",root/"src/discovery/nup_metadata.c",root/"src/core/sha256.c",
     root/"tests/native_smoke_stub/stub.c"]
with tempfile.TemporaryDirectory(prefix="plz-native-smoke-") as tmp:
    d=Path(tmp)
    exe=d/"smoke"
    command=["cc","-D__SWITCH2__","-std=c11","-pedantic","-Wall","-Wextra","-Werror",
             "-I"+str(root/"tests/native_smoke_stub"),
             "-I"+str(root/"src/app"),"-I"+str(root/"src/core"),
             "-I"+str(root/"src/discovery"),*(str(p) for p in src),"-o",str(exe)]
    subprocess.run(command,check=True)
    sd=d/"sdmc:"
    (sd/"switch").mkdir(parents=True)
    app=sd/"switch"/"test.nro"
    data=bytearray(128)
    data[16:20]=b"NRO0"
    struct.pack_into("<I",data,24,len(data))
    app.write_bytes(data)
    original=hashlib.sha256(data).hexdigest()
    fail=subprocess.run([exe],cwd=d,env={**os.environ,"PLZ_TEST_INIT_FAIL":"1"},capture_output=True,text=True)
    assert fail.returncode==1 and "HOST_STUB_EXIT updates=0" in fail.stdout
    assert not (sd/"switch/Plaza-NX2").exists()
    ok=subprocess.run([exe],cwd=d,capture_output=True,text=True,timeout=10)
    assert ok.returncode==0,ok.stderr
    assert "HOST_STUB_EXIT updates=44" in ok.stdout
    assert "Recognized entries: 1 / " in ok.stdout
    assert "NRO] test.nro" in ok.stdout
    assert "Scan: Complete" in ok.stdout
    assert not list((sd/"switch/Plaza-NX2/config").glob("*"))
    assert hashlib.sha256(app.read_bytes()).hexdigest()==original
    print("PASS host lifecycle adapter: real scanner/session, init-failure exit, rescan, + clean return, no config writes or source mutation")
