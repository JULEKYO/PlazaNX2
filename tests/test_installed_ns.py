#!/usr/bin/env python3
"""Generate synthetic raw-DEFLATE NACP language fixtures, compile actual provider against NS API doubles."""
from pathlib import Path
import subprocess, tempfile, zlib, os
root=Path(__file__).resolve().parents[1]
def record(idx,name,publisher):
    data=bytearray(0x6000)
    data[idx*0x300:idx*0x300+len(name)]=name
    data[idx*0x300+0x200:idx*0x300+0x200+len(publisher)]=publisher
    return data
def compress(data):
    c=zlib.compressobj(wbits=-15)
    return c.compress(data)+c.flush()
with tempfile.TemporaryDirectory() as tmp:
    tmp=Path(tmp)
    fixtures={'compressed':record(3,b'Localized title',b'Localized publisher'),'extended':record(27,b'Extended language 27',b'Extended publisher'),'short_stream':bytes(0x3000),'oversized':bytes(0x6001)}
    (tmp/'installed_ns_compressed_fixture.h').write_text('\n'.join('static const unsigned char '+k+'[]={'+','.join(map(str,compress(v)))+'};' for k,v in fixtures.items()))
    cmd=[os.environ.get('CC','cc'),'-std=c11','-pedantic','-Wall','-Wextra','-Werror','-Itests/native_graphics_stub','-Itests','-Isrc/core','-Isrc/app','-Isrc/platform','-Isrc/ui',f'-I{tmp}','src/platform/installed_ns.c','src/app/installed_titles.c','src/core/library.c','src/ui/icon_decode.c','tests/test_installed_ns.c','-o',str(tmp/'test')]
    subprocess.run(cmd,cwd=root,check=True)
    subprocess.run([str(tmp/'test')],check=True)
    subprocess.run(cmd+['-g','-no-pie','-fsanitize=address,undefined'],cwd=root,check=True)
    subprocess.run([str(tmp/'test')],check=True,env={**os.environ,'ASAN_OPTIONS':'detect_leaks=0'})
