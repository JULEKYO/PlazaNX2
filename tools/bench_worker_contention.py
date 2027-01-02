#!/usr/bin/env python3
"""Linux host-only real background worker + CPU raster contention benchmark."""
from pathlib import Path
import struct
import subprocess
import tempfile
import zlib

root = Path(__file__).resolve().parents[1]
def chunk(kind, data):
    return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind+data)&0xffffffff)
with tempfile.TemporaryDirectory(prefix="plz-contention-") as directory:
    d=Path(directory)
    w,h=640,360
    raw=b"".join(b"\0"+bytes(v for x in range(w) for v in ((x*13+y*3)%256,(x+y*11)%256,(x*7+y*5)%256,255)) for y in range(h))
    (d/"background.png").write_bytes(b"\x89PNG\r\n\x1a\n"+chunk(b"IHDR",struct.pack(">2I5B",w,h,8,6,0,0,0))+chunk(b"IDAT",zlib.compress(raw))+chunk(b"IEND",b""))
    exe=d/"bench"
    subprocess.run(["cc","-O2","-std=c11","-pedantic","-Wall","-Wextra","-Werror","-pthread","-Itests/native_graphics_stub","-Isrc/platform","-Isrc/ui","src/platform/background_worker.c","src/ui/background.c","src/ui/icon_decode.c","src/ui/raster.c","tests/bench_worker_contention.c","-o",str(exe)],cwd=root,check=True)
    subprocess.run([exe,d],cwd=root,check=True)
