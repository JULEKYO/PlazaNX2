#!/usr/bin/env python3
"""Actual portable mixer and native-worker clock model; no console hardware claim."""
from pathlib import Path
import tempfile, subprocess, wave, struct, os
root=Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory(prefix="plz-player-device-") as tmp:
    d=Path(tmp)
    def tone(rel,value,seconds):
        p=d/rel;p.parent.mkdir(parents=True,exist_ok=True)
        with wave.open(str(p),"wb") as w:
            w.setparams((1,2,48000,0,"NONE","not compressed"))
            w.writeframes(struct.pack("<h",value)*48000*seconds)
    tone("sdmc:/switch/Plaza-NX2/music.wav",1000,2)
    tone("sdmc:/Music/nested/A track.wav",2222,30)
    tone("sdmc:/switch/Plaza-NX2/music/B track.wav",4444,30)
    (d/"sdmc:/Music/invalid.mp3").write_bytes(b"not audio")
    (d/"sdmc:/Music/invalid.wav").write_bytes(b"not WAV")
    (d/"sdmc:/Music/link.wav").symlink_to("nested/A track.wav")
    (d/"sdmc:/switch/Plaza-NX2/config").mkdir()
    exe=d/"player"
    flags=["-g","-no-pie","-fsanitize=address,undefined"] if os.environ.get("PLZ_HOST_SANITIZE")=="1" else []
    subprocess.run(["cc","-pthread","-std=c11","-Wall","-Wextra","-Werror","-pedantic","-O2",*flags,*["-I"+str(root/p) for p in ("tests/native_graphics_stub","src/audio","src/ui","src/core")],*[str(root/p) for p in ("src/platform/audio_switch2.c","src/audio/mixer.c","src/audio/music_source.c","src/audio/local_player.c","src/audio/local_catalog.c","src/audio/local_playlist.c","tests/test_local_device.c")],"-o",str(exe)],check=True)
    subprocess.run([exe],cwd=d,check=True,timeout=20)
    audio=d/"sdmc:/switch/Plaza-NX2/music/B track.wav";moved=audio.with_suffix(".missing");audio.rename(moved)
    subprocess.run([exe,"reload"],cwd=d,check=True,timeout=20)
    moved.rename(audio)
    subprocess.run([exe,"reload_after"],cwd=d,check=True,timeout=20)
    inbox=d/"sdmc:/switch/Plaza-NX2/playlist-inbox";inbox.mkdir()
    (inbox/"valid.m3u8").write_text("#EXTM3U\n" "switch/Plaza-NX2/music/B track.wav\n" "Music/nested/A track.wav\n")
    (inbox/"invalid.m3u").write_text("../A track.wav\n")
    (inbox/"url.m3u").write_text("https://example.invalid/audio.wav\n")
    (inbox/"missing.m3u").write_text("Music/does-not-exist.wav\n")
    (inbox/"duplicate.m3u").write_text("Music/nested/A track.wav\nMusic/nested/A track.wav\n")
    (inbox/"symlink.m3u").symlink_to("valid.m3u8")
    (inbox/"not-a-playlist.txt").write_text("ignored")
    subprocess.run([exe,"import"],cwd=d,check=True,timeout=20)

    # Bounded maximum catalog: constant synthetic PCM, no music content.
    for i in range(254):
        p=d/f"sdmc:/Music/sort/Sort {i:03}.wav";p.parent.mkdir(parents=True,exist_ok=True)
        with wave.open(str(p),"wb") as w:
            w.setparams((1,2,48000,0,"NONE","not compressed"))
            w.writeframes(b"\0"*192)
    subprocess.run([exe,"sort_many"],cwd=d,check=True,timeout=20)
