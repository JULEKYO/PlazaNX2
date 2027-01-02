#!/usr/bin/env python3
# SPDX-License-Identifier: ISC
"""Offline verification of Plaza diagnostic/SD-ready ZIPs. Never extracts or executes."""
import argparse
import hashlib
import pathlib
import re
import stat
import struct
import zipfile

MAX_ZIP = 64 * 1024 * 1024
MAX_TOTAL = 128 * 1024 * 1024
MAX_NRO = 32 * 1024 * 1024
APP = "switch/Plaza-NX2/"
NRO_PATHS = {
    APP + "Plaza-NX2.nro",
    "switch/Plaza-NX2-CPU-diagnostic/PlazaNX2-CPU-diagnostic.nro",
    "switch/Plaza-NX2-GPU-experimental/PlazaNX2-GPU-experimental.nro",
    "switch/Plaza-NX2-GPU-lab/PlazaNX2-GPU-lab.nro",
    "switch/Plaza-NX2-GPU-scale-lab/PlazaNX2-GPU-scale-lab.nro",
    "switch/Plaza-NX2-FTP-experimental/PlazaNX2-FTP-experimental.nro",
    "switch/Plaza-NX2-HTTPS-diagnostic/PlazaNX2-HTTPS-metadata-diagnostic.nro",
    "switch/Plaza-Music/Plaza-Music.nro",
    "switch/Plaza-NX2-Interpolation-Lab/PlazaNX2-Synthetic-Interpolation-Lab.nro",
    "switch/Plaza-NX2-CPU-Benchmark-Lab/PlazaNX2-CPU-Serial-Benchmark-Lab.nro",
}
class Invalid(ValueError):
    pass

def path_ok(name):
    parts = name.rstrip("/").split("/")
    return (len(name) <= 256 and len(parts) <= 8 and
            all(p and p not in (".", "..") and not p.endswith((" ", ".")) for p in parts)
            and not any(ord(c) < 32 or ord(c) == 127 or c in '\\:*?"<>|' for c in name)
            and all(p.split(".")[0].upper() not in {"CON","PRN","AUX","NUL",*("COM"+str(i) for i in range(1,10)),*("LPT"+str(i) for i in range(1,10))} for p in parts))

def sha_file(path):
    if not path.is_file() or path.is_symlink() or path.stat().st_size > MAX_ZIP:
        raise Invalid("Invalid local ZIP file or size.")
    h = hashlib.sha256()
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(1024 * 1024), b""):
            h.update(chunk)
    return h.hexdigest()

def validate_nro(data):
    if not 128 <= len(data) <= MAX_NRO or data[16:20] != b"NRO0":
        raise Invalid("Invalid NRO header or size.")
    size = struct.unpack_from("<I", data, 24)[0]
    if size < 128 or size + 56 > len(data) or data[size:size+4] != b"ASET":
        raise Invalid("Missing bounded NRO asset header.")
    off, length = struct.unpack_from("<QQ", data, size+24)
    if length != 0x4000 or off < 56 or size+off+length > len(data):
        raise Invalid("Missing bounded application metadata.")

def verify(path, expected_commit=None, expected_sha=None):
    digest = sha_file(path)
    if expected_sha and digest != expected_sha.lower():
        raise Invalid("ZIP SHA-256 differs from expected value.")
    with zipfile.ZipFile(path) as z:
        infos = z.infolist()
        if not 1 <= len(infos) <= 256 or sum(i.file_size for i in infos) > MAX_TOTAL:
            raise Invalid("Archive count/expanded size exceeds limit.")
        names = {}
        folded = set()
        for i in infos:
            clean = i.filename.rstrip("/")
            typ = stat.S_IFMT(i.external_attr >> 16)
            if (not path_ok(i.filename) or clean.casefold() in folded or i.flag_bits & 1
                or typ not in (0, stat.S_IFREG, stat.S_IFDIR)
                or i.file_size > MAX_NRO or (i.is_dir() and i.file_size != 0)
                or (typ == stat.S_IFDIR and not i.is_dir())):
                raise Invalid("Unsafe archive entry.")
            folded.add(clean.casefold())
            if not i.is_dir():
                names[i.filename] = i
        # Reject file/parent collisions even if no explicit directory records.
        all_files = {n.casefold() for n in names}
        if any("/".join(n.split("/")[:j]).casefold() in all_files for n in names for j in range(1,len(n.split("/")))):
            raise Invalid("File/directory collision.")
        if z.testzip() is not None:
            raise Invalid("CRC failed.")
        sd = APP + "notices/BUILD-COMMIT.txt" in names
        if sd:
            manifest = APP + "notices/SHA256SUMS.txt"
            commit_file = APP + "notices/BUILD-COMMIT.txt"
            if any(not (n == APP + "Plaza-NX2.nro" or n in (APP + "builtin/quiet-orbit.opus", APP + "builtin/cloud-lantern.mp3", APP + "builtin/click.wav")
                        or (n.startswith(APP + "notices/") and "/" not in n[len(APP+"notices/"):] and (n.endswith((".txt",".md")) or n == APP+"notices/optional-click.wav")))
                   for n in names):
                raise Invalid("Unexpected contents in clean SD layout.")
        else:
            commit_file = "BUILD-COMMIT.txt"
            manifest = "SHA256SUMS.txt" if "SHA256SUMS.txt" in names else "SHA256SUMS"
            for n in names:
                if n in NRO_PATHS: continue
                if n in (APP + "sfx/click.wav", "optional/sfx/click.wav",
                         "optional/builtin/quiet-orbit.opus", "optional/builtin/cloud-lantern.mp3", "optional/QUIET-ORBIT.txt"): continue
                if n.startswith("gpu-notices/") and not n.lower().endswith((".nro",".exe",".dll",".so",".bat",".cmd",".ps1",".sh")): continue
                if "/" not in n and (n.endswith((".txt",".md")) or n == "SHA256SUMS"): continue
                raise Invalid("Unexpected diagnostic package entry.")
        if commit_file not in names or manifest not in names or names[commit_file].file_size > 64 or names[manifest].file_size > 4096:
            raise Invalid("Missing/oversized manifest.")
        commit = z.read(commit_file).decode("ascii").strip()
        if not re.fullmatch(r"[a-f0-9]{40}",commit) or (expected_commit and commit != expected_commit.lower()):
            raise Invalid("Source commit mismatch.")
        matched = {}
        for line in z.read(manifest).decode("ascii").splitlines():
            m = re.fullmatch(r"([0-9a-f]{64})  (.+)", line)
            if not m or m[2] in matched or m[2] not in NRO_PATHS or m[2] not in names:
                raise Invalid("Invalid executable manifest.")
            data = z.read(m[2])
            validate_nro(data)
            if hashlib.sha256(data).hexdigest() != m[1]:
                raise Invalid("NRO manifest hash mismatch.")
            matched[m[2]] = (len(data),m[1])
        if not matched or set(matched) != {n for n in names if n.lower().endswith(".nro")}:
            raise Invalid("Missing/unexpected NRO.")
        return digest, commit, "SD-ready" if sd else "diagnostic", matched

if __name__ == "__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("zip",type=pathlib.Path)
    p.add_argument("--commit")
    p.add_argument("--sha256")
    a=p.parse_args()
    try:
        h,c,layout,files = verify(a.zip,a.commit,a.sha256)
    except (OSError,ValueError,RuntimeError,zipfile.BadZipFile,UnicodeError) as error:
        print("REJECTED:",error)
        raise SystemExit(1)
    print("PASS",layout,"ZIP SHA-256",h,"commit",c)
    for name,(size,digest) in files.items():
        print(f"{size:>9}  {digest}  {name}")
    if not a.sha256:
        print("Self-consistency only. Supply a trusted expected ZIP SHA-256 to compare provenance.")
