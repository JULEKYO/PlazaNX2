#!/usr/bin/env python3
"""Clocked host timing regression using synthetic PCM only."""
from pathlib import Path
import os, tempfile, subprocess, wave, struct
root = Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory(prefix="plz-audio-clock-") as temp:
    d=Path(temp); fixture=d/"sdmc:/switch/Plaza-NX2"; fixture.mkdir(parents=True)
    with wave.open(str(fixture/"music.wav"),"wb") as w:
        w.setparams((1,2,48000,0,"NONE","not compressed"))
        w.writeframes(struct.pack("<h",1000)*48000)
    (fixture/"sfx").mkdir()
    with wave.open(str(fixture/"sfx/click.wav"),"wb") as w:
        w.setparams((1,2,48000,0,"NONE","not compressed"))
        w.writeframes(struct.pack("<h",500)*1200)
    exe=d/"timing"
    subprocess.run(["cc","-pthread","-std=c11","-Wall","-Wextra","-Werror","-pedantic", "-O2",*(["-g","-no-pie","-fsanitize=address,undefined"] if os.environ.get("PLZ_HOST_SANITIZE")=="1" else []), *["-I"+str(root/p) for p in ("tests/native_graphics_stub","src/audio","src/ui","src/core")],*[str(root/p) for p in ("src/platform/audio_switch2.c","src/audio/mixer.c","src/audio/music_source.c","src/audio/local_player.c","src/audio/local_catalog.c","src/audio/local_playlist.c","tests/test_audio_timing.c")],"-o",str(exe)],check=True)
    subprocess.run([exe],cwd=d,check=True,timeout=10)

    builtin=fixture/"builtin";builtin.mkdir()
    with wave.open(str(builtin/"click.wav"),"wb") as w:
        w.setparams((1,2,48000,0,"NONE","not compressed"))
        w.writeframes(struct.pack("<h",800)*1200)
    subprocess.run([exe],cwd=d,env={**os.environ,"PLZ_EXPECT_SFX":"1500"},check=True,timeout=10)
    (fixture/"sfx/click.wav").unlink()
    subprocess.run([exe],cwd=d,env={**os.environ,"PLZ_EXPECT_SFX":"1800"},check=True,timeout=10)
