#!/usr/bin/env python3
# SPDX-License-Identifier: ISC
"""Stage a clean, separate-app SD diagnostic from a verified CI package.

No root hbmenu, user config/save, or custom music replacement. Includes the original fallback in its reserved builtin directory.
The original diagnostic remains the input format for the local updater.
"""
import argparse
import hashlib
import pathlib
import re
import shutil
import stat

APP = pathlib.Path("switch/Plaza-NX2")
NRO = APP / "Plaza-NX2.nro"
NOTICES = ("LICENSE.md", "DEJAVU-FONT.txt", "PLAZA-JP-OFL.txt",
           "STB-LICENSE.txt", "DR-LIBS-LICENSE.txt", "KAIHEN-LICENSE.txt", "LUCIDE-LICENSE.txt")
META = ("BUILD-COMMIT.txt", "SHA256SUMS.txt", "TEST-PL.md", "HARDWARE-ACCEPTANCE.md")
OPTIONAL_CLICK = APP / "sfx/click.wav"
ORIGINAL_MUSIC = pathlib.Path("optional/builtin/quiet-orbit.opus")
CLOUD_LANTERN = pathlib.Path("optional/builtin/cloud-lantern.mp3")
MUSIC_NOTICE = pathlib.Path("optional/QUIET-ORBIT.txt")

def regular(path: pathlib.Path, limit: int) -> bytes:
    st = path.lstat()
    if not stat.S_ISREG(st.st_mode) or st.st_nlink != 1 or not 0 < st.st_size <= limit:
        raise ValueError(f"Invalid staged file: {path.name}")
    return path.read_bytes()

def stage(source: pathlib.Path, out: pathlib.Path):
    if out.exists() or out.is_symlink() or source.is_symlink():
        raise ValueError("Expected new output and regular source directory")
    expected = {str(NRO), str(OPTIONAL_CLICK), str(ORIGINAL_MUSIC), str(MUSIC_NOTICE), *NOTICES, *META}
    paths = {}
    for p in source.rglob("*"):
        if p.is_symlink():
            raise ValueError("Unexpected symbolic link")
        if p.is_file():
            paths[p.relative_to(source).as_posix()] = p
        elif not p.is_dir():
            raise ValueError("Unexpected special file")
    # Old diagnostic packages remain valid; new packages add one exact reserved path.
    if str(CLOUD_LANTERN) in paths:
        expected.add(str(CLOUD_LANTERN))
    if set(paths) != expected:
        raise ValueError("Unexpected diagnostic package contents")
    commit = regular(source / "BUILD-COMMIT.txt", 64)
    manifest = regular(source / "SHA256SUMS.txt", 255)
    if not re.fullmatch(rb"[0-9a-f]{40}\n", commit):
        raise ValueError("Invalid source commit")
    data = regular(source / NRO, 8 * 1024 * 1024)
    if manifest != (hashlib.sha256(data).hexdigest() + "  " + NRO.as_posix() + "\n").encode("ascii"):
        raise ValueError("Diagnostic hash mismatch")
    if data[16:20] != b"NRO0":
        raise ValueError("Not a native executable")
    files = {NRO: data}
    for name in (*NOTICES, *META):
        files[APP / "notices" / name] = regular(source / name, 512 * 1024)
    files[APP / "builtin" / "click.wav"] = regular(source / OPTIONAL_CLICK, 512 * 1024)
    files[APP / "builtin" / "quiet-orbit.opus"] = regular(source / ORIGINAL_MUSIC, 1024 * 1024)
    if str(CLOUD_LANTERN) in paths:
        files[APP / "builtin" / "cloud-lantern.mp3"] = regular(source / CLOUD_LANTERN, 1024 * 1024)
    files[APP / "notices" / "QUIET-ORBIT.txt"] = regular(source / MUSIC_NOTICE, 512 * 1024)
    files[APP / "notices" / "START-HERE.txt"] = (
        "Extract the switch folder to your SD card. This is a separate Plaza-NX2 test, not a root hbmenu replacement.\n"
        "Back up an existing Plaza-NX2.nro before replacing it. This package includes no configuration or saves.\n"
        "Built-in click is an original last-resort navigation sound; custom sfx files retain priority.\n"
        "Original Quiet Orbit and, when included, Cloud Lantern are separate last-resort fallbacks; local user audio takes precedence.\n"
        "Required license notices and source/build information are kept here. See TEST-PL.md.\n"
        "Use the original diagnostic ZIP, not this SD-ready layout, for local updater staging.\n"
    ).encode()
    out.mkdir(parents=True, exist_ok=False)
    try:
        for relative, content in files.items():
            dest = out / relative
            dest.parent.mkdir(parents=True, exist_ok=True)
            with dest.open("xb") as f:
                f.write(content)
    except Exception:
        shutil.rmtree(out)
        raise
    print("SD-ready separate app:", len(files), "files, no root extras or custom-file replacement")

if __name__ == "__main__":
    p = argparse.ArgumentParser()
    p.add_argument("--in", dest="source", type=pathlib.Path, required=True)
    p.add_argument("--out", type=pathlib.Path, required=True)
    args = p.parse_args()
    stage(args.source, args.out)
