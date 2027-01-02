#!/usr/bin/env python3
"""Real FFmpeg synthetic diagnostic tone fixtures. No downloaded music/artwork."""
import os,pathlib,subprocess,tempfile,hashlib,struct,shlex
root=pathlib.Path(__file__).resolve().parents[1]
def pages(b):
    pos=0
    while pos<len(b):
        n=27+b[pos+26]+sum(b[pos+27:pos+27+b[pos+26]])
        yield pos,n;pos+=n
def crc(b,pos,n):
    b[pos+22:pos+26]=b"\0"*4;c=0
    for v in b[pos:pos+n]:
        c^=v<<24
        for _ in range(8):c=((c<<1)^(0x04c11db7 if c&0x80000000 else 0))&0xffffffff
    struct.pack_into("<I",b,pos+22,c)
with tempfile.TemporaryDirectory() as td:
    d=pathlib.Path(td);music=d/"Music";music.mkdir()
    def ff(path,codec,*args,tags=True,title=None,artist=None):
        metadata=["-metadata","title="+(title if title is not None else "Próba — 日本語 🎵"),"-metadata","artist="+(artist if artist is not None else "Józef 東京"),"-metadata","album=Łąka / 蝶"] if tags else []
        subprocess.run(["ffmpeg","-v","error","-nostdin","-y","-f","lavfi","-i","sine=frequency=997:sample_rate=48000:duration=1","-ac","2","-c:a",codec,*args,*metadata,str(path)],check=True)
    ff(music/"V24.mp3","libmp3lame","-id3v2_version","4")
    ff(music/"V23.mp3","libmp3lame","-id3v2_version","3")
    ff(music/"Native.flac","flac");ff(music/"Vorbis.ogg","libvorbis");ff(music/"Opus.opus","libopus")
    ff(music/"Plain.mp3","libmp3lame",tags=False)
    ff(music/"Long.mp3","libmp3lame","-id3v2_version","4",title="x"*70000)
    ff(music/"Long.flac","flac",title="x"*70000)
    ff(music/"Boundary.flac","flac",title="日"*70,artist="A\nB")
    b=bytearray((music/"V24.mp3").read_bytes());i=b.index(b"TIT2");b[i+4:i+8]=b"\x7f\x7f\x7f\x7f";(music/"Corrupt.mp3").write_bytes(b)
    b=bytearray((music/"Native.flac").read_bytes());p=4
    while p<len(b):
        ty=b[p]&127;n=int.from_bytes(b[p+1:p+4],"big")
        if ty==4:struct.pack_into("<I",b,p+4,0xffffffff);break
        p+=4+n
    else:raise AssertionError("no Vorbis comments")
    (d/"BadComment.flac").write_bytes(b)
    b=bytearray((music/"Vorbis.ogg").read_bytes());i=b.index(b"\x03vorbis");struct.pack_into("<I",b,i+7,0xffffffff)
    for pos,n in pages(b):
        if pos<=i<pos+n:crc(b,pos,n);break
    (d/"BadComment.ogg").write_bytes(b)
    before={p:hashlib.sha256(p.read_bytes()).digest() for p in list(music.iterdir())+[d/"BadComment.flac",d/"BadComment.ogg"]}
    exe=d/"test_tags";flags=["-g","-no-pie","-fsanitize=address,undefined"] if os.environ.get("PLZ_HOST_SANITIZE")=="1" else ["-O2"]
    opusflags=shlex.split(os.environ.get("PLZ_TEST_OPUS_CFLAGS",""));opuslibs=shlex.split(os.environ.get("PLZ_TEST_OPUS_LIBS",""))
    if opuslibs:flags+=["-DPLZ_HAVE_OPUSFILE",*opusflags]
    subprocess.run(["cc","-DPLZ_HAVE_COMPRESSED","-std=c11","-pedantic","-Wall","-Wextra","-Werror",*flags,"-I"+str(root/"src/audio"),*[str(root/p) for p in ("src/audio/mixer.c","src/audio/compressed_source.c","src/audio/vorbis_source.c","src/audio/track_tags.c","src/audio/local_player.c","src/audio/local_catalog.c","tests/test_track_tags.c")],*opuslibs,"-lm","-o",str(exe)],check=True)
    subprocess.run([exe,d],check=True)
    assert before=={p:hashlib.sha256(p.read_bytes()).digest() for p in before},"probe altered source"
