"""Synthetic constant PCM FLACs with controlled local metadata — no music."""
from pathlib import Path
import shutil,struct,subprocess,wave

def music_group_fixture(directory: Path) -> bool:
    ffmpeg=shutil.which("ffmpeg")
    if not ffmpeg:
        print("SKIP MUSIC_GROUP actual decoded FLAC fixture (ffmpeg unavailable)",flush=True)
        return False
    directory.mkdir()
    wavefile=directory/"No tags.wav"
    with wave.open(str(wavefile),"wb") as w:
        w.setparams((1,2,48000,0,"NONE","not compressed"))
        w.writeframes(struct.pack("<h",2222)*48000*45)
    for title,artist,album in (("Alpha","Group A","Shared"),("Beta","Group A","Shared"),("Gamma","Group A","Other"),("Delta","Group B","Shared")):
        subprocess.run([ffmpeg,"-hide_banner","-loglevel","error","-i",str(wavefile),"-metadata",f"title={title}","-metadata",f"artist={artist}","-metadata",f"album={album}",str(directory/(title+".flac"))],check=True)
    return True
