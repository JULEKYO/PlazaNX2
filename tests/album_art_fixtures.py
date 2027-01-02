"""Synthetic original non-musical sine fixtures and solid color test pixels."""
import pathlib,subprocess,struct,zlib
def png(path,w,h,rgb):
    def chunk(t,v):return struct.pack(">I",len(v))+t+v+struct.pack(">I",zlib.crc32(t+v)&0xffffffff)
    path.write_bytes(b"\x89PNG\r\n\x1a\n"+chunk(b"IHDR",struct.pack(">IIBBBBB",w,h,8,2,0,0,0))+chunk(b"IDAT",zlib.compress((b"\0"+bytes(rgb)*w)*h))+chunk(b"IEND",b""))
def audio(path,codec,cover=None,seconds=1):
    args=["ffmpeg","-v","error","-nostdin","-y","-f","lavfi","-i",f"sine=frequency=997:sample_rate=48000:duration={seconds}"]
    if cover:args+=["-i",str(cover),"-map","0:a","-map","1:v","-c:v","copy","-disposition:v","attached_pic","-metadata:s:v","comment=Cover (front)"]
    args+=["-ac","1","-c:a",codec]
    if codec=="libmp3lame":args+=["-id3v2_version","3"]
    args+=[str(path)];subprocess.run(args,check=True)
