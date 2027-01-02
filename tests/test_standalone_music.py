#!/usr/bin/env python3
"""Real standalone entrypoint, raster output, audio output and playlist worker."""
import os,pathlib,subprocess,tempfile,hashlib
from album_art_fixtures import png,audio
root=pathlib.Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory(prefix="plz-standalone-") as tmp:
    d=pathlib.Path(tmp); sd=d/"sdmc:"; (sd/"Music").mkdir(parents=True)
    cover=d/"cover.png";png(cover,64,64,(255,0,255))
    song=sd/"Music"/"Synthetic tagged tone.flac";audio(song,"flac",cover,25)
    music_hash=hashlib.sha256(song.read_bytes()).digest()
    marker=sd/"hbmenu.nro";marker.write_bytes(b"untouched")
    save=sd/"save";save.mkdir();(save/"user.dat").write_bytes(b"save")
    exe=d/"player"
    flags=["-g","-no-pie","-fsanitize=address,undefined"] if os.environ.get("PLZ_HOST_SANITIZE")=="1" else []
    sources=[]
    for line in (root/"Makefile.music-player").read_text().splitlines():
        if line.startswith("SOURCES := "):sources=line.split()[2:]
    import shlex
    opusflags=shlex.split(os.environ.get("PLZ_TEST_OPUS_CFLAGS",""))
    opuslibs=shlex.split(os.environ.get("PLZ_TEST_OPUS_LIBS",""))
    subprocess.run(["cc","-pthread","-std=c11","-Wall","-Wextra","-Werror","-pedantic","-O2","-DPLZ_HOST_RECORDING","-DPLZ_HAVE_COMPRESSED",*(["-DPLZ_HAVE_OPUSFILE"] if opuslibs else []),*opusflags,*flags,*["-I"+str(root/p) for p in ("tests/native_graphics_stub","src/audio","src/ui","src/core","src/platform")],*[str(root/p) for p in sources],str(root/"tests/test_standalone_music_native.c"),"-Wl,--wrap=plz_local_view_paint_art",*opuslibs,"-lm","-o",str(exe)],check=True)
    subprocess.run([exe],cwd=d,check=True,timeout=30)
    assert hashlib.sha256(song.read_bytes()).digest()==music_hash
    assert marker.read_bytes()==b"untouched" and (save/"user.dat").read_bytes()==b"save"
    config=sd/"switch/Plaza-NX2/config"
    assert (config/"local-playlist.v1").is_file()
    assert [p.name for p in config.iterdir()]==["local-playlist.v1"]
    print("Standalone: source media, root hbmenu and save unchanged; exclusively shared playlist created.")
