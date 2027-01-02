"""Independent ZBar decoding of the QR pixels painted by Plaza's actual view."""
import ctypes
import ctypes.util
from pathlib import Path
import subprocess
import sys
import tempfile

EXPECTED=(b"https://help.steampowered.com/en/login",b"https://accounts.spotify.com/en/login")

def check(directory: Path) -> None:
    files=sorted(directory.glob("*.pgm"))
    assert len(files)==12, len(files)
    lib=ctypes.util.find_library("zbar")
    if not lib:
        print("SKIP independent ZBar QR decode (local optional decoder unavailable)")
        return
    z=ctypes.CDLL(lib)
    def sig(name,args,ret):
        f=getattr(z,name); f.argtypes=args; f.restype=ret; return f
    ptr=ctypes.c_void_p
    scanner_create=sig("zbar_image_scanner_create",[],ptr)
    scanner_destroy=sig("zbar_image_scanner_destroy",[ptr],None)
    image_create=sig("zbar_image_create",[],ptr)
    image_destroy=sig("zbar_image_destroy",[ptr],None)
    image_format=sig("zbar_image_set_format",[ptr,ctypes.c_ulong],None)
    image_size=sig("zbar_image_set_size",[ptr,ctypes.c_uint,ctypes.c_uint],None)
    image_data=sig("zbar_image_set_data",[ptr,ptr,ctypes.c_ulong,ptr],None)
    scan=sig("zbar_scan_image",[ptr,ptr],ctypes.c_int)
    first=sig("zbar_image_first_symbol",[ptr],ptr)
    symbol_data=sig("zbar_symbol_get_data",[ptr],ptr)
    symbol_len=sig("zbar_symbol_get_data_length",[ptr],ctypes.c_uint)
    for path in files:
        _, wh, maximum, raw=path.read_bytes().split(b"\n",3)
        w,h=map(int,wh.split()); assert (w,h)==(222,222) and maximum==b"255" and len(raw)==w*h
        pixels=ctypes.create_string_buffer(raw); scanner=scanner_create(); image=image_create(); assert scanner and image
        try:
            image_format(image,int.from_bytes(b"Y800","little")); image_size(image,w,h)
            image_data(image,ctypes.cast(pixels,ptr),len(raw),None)
            assert scan(scanner,image)==1, path.name
            sym=first(image); assert sym
            decoded=ctypes.string_at(symbol_data(sym),symbol_len(sym))
            assert decoded == EXPECTED[int(path.stem.split("-")[-1])], (path.name,decoded)
        finally:
            image_destroy(image); scanner_destroy(scanner)
    print("PASS independent ZBar decoded 12/12 exact allowlisted HTTPS pages (two providers × six styles)")

if __name__=="__main__":
    with tempfile.TemporaryDirectory() as d:
        subprocess.run([sys.argv[1],d],check=True)
        check(Path(d))
