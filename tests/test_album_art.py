#!/usr/bin/env python3
from pathlib import Path
import tempfile,subprocess,os,hashlib
from album_art_fixtures import png,audio
root=Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory() as td:
    d=Path(td);music=d/"Music";music.mkdir()
    red=d/"red.png";green=d/"green.png";jpeg=d/"green.jpg";large=d/"large.png"
    png(red,144,96,(255,0,255));png(green,96,144,(0,255,0));png(large,513,10,(0,0,255))
    subprocess.run(["ffmpeg","-v","error","-nostdin","-y","-i",str(green),"-frames:v","1",str(jpeg)],check=True)
    audio(music/"A.mp3","libmp3lame",red);audio(music/"B.flac","flac",jpeg);audio(music/"NoCover.flac","flac")
    audio(music/"Oversize.flac","flac",large)
    b=bytearray((music/"A.mp3").read_bytes());i=b.index(b"\x89PNG\r\n\x1a\n");b[i]=0;(music/"Bad.mp3").write_bytes(b)
    (music/"Link.mp3").symlink_to(music/"A.mp3");(music/"alias").symlink_to(music,target_is_directory=True)
    before={p:hashlib.sha256(p.read_bytes()).digest() for p in music.iterdir() if p.is_file()}
    exe=d/"test_art";flags=["-g","-no-pie","-fsanitize=address,undefined"] if os.environ.get("PLZ_HOST_SANITIZE")=="1" else ["-O2"]
    subprocess.run(["cc","-pthread","-std=c11","-pedantic","-Wall","-Wextra","-Werror",*flags,"-DPLZ_HOST_RECORDING",*["-I"+str(root/p) for p in ("src/audio","src/ui","src/platform","tests","tests/native_graphics_stub")],*[str(root/p) for p in ("src/audio/album_art.c","src/platform/album_art_worker.c","src/ui/icon_decode.c","tests/test_album_art.c")],"-Wl,--wrap=plz_album_read","-o",str(exe)],check=True)
    subprocess.run([exe,d],check=True)
    assert before=={p:hashlib.sha256(p.read_bytes()).digest() for p in before}
