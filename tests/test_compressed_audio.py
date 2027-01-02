#!/usr/bin/env python3
"""Synthetic non-musical sine wave fixtures, no external recordings."""
import os,pathlib,subprocess,tempfile,shutil
root=pathlib.Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory() as td:
    d=pathlib.Path(td);music=d/"Music";music.mkdir()
    def ff(*args):subprocess.run(["ffmpeg","-v","error","-nostdin","-y",*args],check=True)
    ff("-f","lavfi","-i","sine=frequency=997:sample_rate=48000:duration=1","-ac","2","-c:a","flac",str(music/"Tone.flac"))
    ff("-i",str(music/"Tone.flac"),"-f","s16le",str(d/"reference.raw"))
    ff("-f","lavfi","-i","sine=frequency=733:sample_rate=44100:duration=1","-ac","2","-c:a","libmp3lame","-b:a","128k",str(music/"Tone.mp3"))
    ff("-f","lavfi","-i","sine=frequency=811:sample_rate=32000:duration=0.5","-ac","1","-c:a","libmp3lame","-b:a","64k",str(music/"Mono.MP3"))
    bad=(music/"Tone.mp3").read_bytes();(music/"Bad.mp3").write_bytes(bad[:-29])
    trunc=(music/"Tone.flac").read_bytes();(music/"Trunc.flac").write_bytes(trunc[:len(trunc)*2//3])
    shutil.copyfile(music/"Tone.flac",d/"music.flac")
    exe=d/"test_codec";flags=["-g","-no-pie","-fsanitize=address,undefined"] if os.environ.get("PLZ_HOST_SANITIZE")=="1" else ["-O2"]
    subprocess.run(["cc","-DPLZ_HAVE_COMPRESSED","-std=c11","-pedantic","-Wall","-Wextra","-Werror",*flags,"-I"+str(root/"src/audio"),*[str(root/p) for p in ("src/audio/mixer.c","src/audio/compressed_source.c","src/audio/vorbis_source.c","src/audio/track_tags.c","src/audio/local_player.c","src/audio/local_catalog.c","src/audio/music_source.c","tests/test_compressed_audio.c")],"-lm","-o",str(exe)],check=True)
    subprocess.run([exe,d],check=True)
