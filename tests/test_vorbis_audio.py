#!/usr/bin/env python3
"""Synthetic non-musical sine fixtures only. Optional linked Opus regression."""
import os,pathlib,subprocess,tempfile,shutil,struct,shlex
root=pathlib.Path(__file__).resolve().parents[1]
def pages(b):
    pos=0
    while pos<len(b):
        assert b[pos:pos+4]==b"OggS"
        count=b[pos+26];n=27+count+sum(b[pos+27:pos+27+count])
        yield pos,n;pos+=n
    assert pos==len(b)
def repair_crc(b,pos,n):
    b[pos+22:pos+26]=b"\0"*4
    crc=0
    for v in b[pos:pos+n]:
        crc^=v<<24
        for _ in range(8):crc=((crc<<1)^(0x04c11db7 if crc&0x80000000 else 0))&0xffffffff
    struct.pack_into("<I",b,pos+22,crc)
with tempfile.TemporaryDirectory() as td:
    d=pathlib.Path(td);music=d/"Music";music.mkdir()
    def ff(*args):subprocess.run(["ffmpeg","-v","error","-nostdin","-y",*args],check=True)
    ff("-f","lavfi","-i","sine=frequency=997:sample_rate=48000:duration=2","-ac","2","-c:a","libvorbis",str(music/"Tone.ogg"))
    ff("-i",str(music/"Tone.ogg"),"-f","s16le",str(d/"reference.raw"))
    ff("-f","lavfi","-i","sine=frequency=733:sample_rate=44100:duration=1","-ac","1","-c:a","libvorbis",str(music/"Mono.OGG"))
    ff("-f","lavfi","-i","sine=frequency=811:sample_rate=48000:duration=1","-ac","2","-c:a","libopus",str(music/"Opus-as-ogg.ogg"))
    ff("-f","lavfi","-i","sine=frequency=811:sample_rate=48000:duration=1","-ac","6","-c:a","libvorbis",str(music/"Surround.ogg"))
    ff("-f","lavfi","-i","sine=frequency=811:sample_rate=96000:duration=1","-ac","2","-c:a","libvorbis",str(music/"HiRate.ogg"))
    orig=(music/"Tone.ogg").read_bytes()
    bad=bytearray(orig);bad[-8]^=0x40;(music/"CRC.ogg").write_bytes(bad)
    (music/"Truncated.ogg").write_bytes(orig[:-29]);(music/"Chain.ogg").write_bytes(orig+(music/"Mono.OGG").read_bytes())
    bad=bytearray(orig);bad[28:35]=b"UNKNOWN";repair_crc(bad,*next(pages(bad)));(music/"Unknown.ogg").write_bytes(bad)
    bad=bytearray(orig);pos,n=list(pages(bad))[-1];struct.pack_into("<Q",bad,pos+6,48000*7201);repair_crc(bad,pos,n);(music/"BigGranule.ogg").write_bytes(bad)
    bad=bytearray(orig);pos,n=list(pages(bad))[-1];struct.pack_into("<I",bad,pos+18,100);repair_crc(bad,pos,n);(music/"Sequence.ogg").write_bytes(bad)
    shutil.copyfile(music/"Tone.ogg",d/"music.ogg")
    exe=d/"test_vorbis";flags=["-g","-no-pie","-fsanitize=address,undefined"] if os.environ.get("PLZ_HOST_SANITIZE")=="1" else ["-O2"]
    opusflags=shlex.split(os.environ.get("PLZ_TEST_OPUS_CFLAGS",""));opuslibs=shlex.split(os.environ.get("PLZ_TEST_OPUS_LIBS",""))
    if opuslibs:flags+=["-DPLZ_HAVE_OPUSFILE",*opusflags]
    subprocess.run(["cc","-DPLZ_HAVE_COMPRESSED","-std=c11","-pedantic","-Wall","-Wextra","-Werror",*flags,"-I"+str(root/"src/audio"),*[str(root/p) for p in ("src/audio/mixer.c","src/audio/compressed_source.c","src/audio/vorbis_source.c","src/audio/track_tags.c","src/audio/local_player.c","src/audio/local_catalog.c","src/audio/music_source.c","tests/test_vorbis_audio.c")],*opuslibs,"-lm","-o",str(exe)],check=True)
    subprocess.run([exe,d],check=True)
