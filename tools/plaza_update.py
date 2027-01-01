#!/usr/bin/env python3
"""Offline updater for the one separate Plaza-NX2 application on a removable SD card.

This program never connects to a console, network, or GitHub. It works on an
already-extracted, reviewed package using the Plaza local update transaction
format. Remove/unmount the SD card from the console before applying changes.
"""
from __future__ import annotations

import argparse
import hashlib
import os
from pathlib import Path
import re
import stat
import struct
import sys
from dataclasses import dataclass

RELATIVE = "switch/Plaza-NX2/Plaza-NX2.nro"
MAX_IMAGE = 8 * 1024 * 1024
MIN_IMAGE = 128 + 56 + 0x4000
HEX64 = re.compile(r"[0-9a-f]{64}\Z")
HEX40 = re.compile(r"[0-9a-f]{40}\Z")
TITLES = (b"Plaza-NX2 Test", b"Plaza-NX2", b"PlazaNX2")
AUTHORS = (b"Plaza-NX2", b"JULEKYO")


class UpdateError(Exception):
    pass


def reparse(st: os.stat_result) -> bool:
    return bool(getattr(st, "st_file_attributes", 0) & getattr(stat, "FILE_ATTRIBUTE_REPARSE_POINT", 0x400))


def lstat_optional(path: Path):
    try:
        return path.lstat()
    except FileNotFoundError:
        return None


def directory(path: Path, create: bool = False):
    st = lstat_optional(path)
    if st is None and create:
        path.mkdir(mode=0o700)
        st = path.lstat()
    if st is None or reparse(st) or not stat.S_ISDIR(st.st_mode):
        raise UpdateError(f"Missing or unsafe directory: {path.name}")
    return path


def root_path(path: Path) -> Path:
    if not path.is_absolute() or ".." in path.parts:
        raise UpdateError("Use an absolute root path without parent traversal.")
    if os.name != "nt" and path == Path("/"):
        raise UpdateError("Refusing filesystem root.")
    for ancestor in reversed(path.parents):
        directory(ancestor)
    return directory(path)


def same_stamp(a, b):
    return (a.st_dev, a.st_ino, a.st_size, a.st_mtime_ns, a.st_ctime_ns) == (
        b.st_dev, b.st_ino, b.st_size, b.st_mtime_ns, b.st_ctime_ns
    )


def ordinary(st, cap):
    return not reparse(st) and stat.S_ISREG(st.st_mode) and 0 <= st.st_size <= cap


def read_regular(path: Path, cap: int) -> bytes:
    before = path.lstat()
    if not ordinary(before, cap):
        raise UpdateError(f"Not a bounded ordinary file: {path.name}")
    flags = os.O_RDONLY | getattr(os, "O_NOFOLLOW", 0) | getattr(os, "O_BINARY", 0)
    fd = os.open(path, flags)
    with os.fdopen(fd, "rb") as f:
        opened = os.fstat(f.fileno())
        if not ordinary(opened, cap) or not same_stamp(before, opened):
            raise UpdateError("Input changed before reading.")
        data = f.read(cap + 1)
        if len(data) != opened.st_size or len(data) > cap:
            raise UpdateError("Input size changed.")
        after = os.fstat(f.fileno())
        path_after = path.lstat()
        if not ordinary(path_after, cap) or not same_stamp(opened, after) or not same_stamp(opened, path_after):
            raise UpdateError("Input changed during reading.")
    return data


@dataclass(frozen=True)
class Image:
    sha: str
    size: int
    name: str
    publisher: str
    version: str


@dataclass(frozen=True)
class Probe:
    current: Image
    candidate: Image
    commit: str


@dataclass(frozen=True)
class Record:
    old: str
    old_size: int
    new: str
    new_size: int
    commit: str


def image_bytes(data: bytes) -> Image:
    n = len(data)
    if not MIN_IMAGE <= n <= MAX_IMAGE or data[16:20] != b"NRO0":
        raise UpdateError("Not a bounded ordinary NRO.")
    end = struct.unpack_from("<I", data, 24)[0]
    if not 128 <= end <= n - 56 or data[end : end + 4] != b"ASET" or struct.unpack_from("<I", data, end + 4)[0] != 0:
        raise UpdateError("Missing or invalid bounded ASET.")
    io, il, no, nl, ro, rl = struct.unpack_from("<QQQQQQ", data, end + 8)
    left = n - end
    sections = ((io, il), (no, nl), (ro, rl))
    for off, length in sections:
        if length and not (56 <= off <= left and length <= left - off):
            raise UpdateError("Asset section out of bounds.")
        if not length and off > left:
            raise UpdateError("Asset offset out of bounds.")
    if nl != 0x4000:
        raise UpdateError("Missing exact NACP.")
    for i, (a, al) in enumerate(sections):
        for b, bl in sections[i + 1 :]:
            if al and bl and a < b + bl and b < a + al:
                raise UpdateError("Overlapping asset sections.")
    nacp = data[end + no : end + no + nl]
    if nacp[0x3215] != 0:
        raise UpdateError("Unsupported NACP title encoding.")
    name = author = None
    for i in range(16):
        title = nacp[i * 0x300 : i * 0x300 + 0x200]
        publisher = nacp[i * 0x300 + 0x200 : (i + 1) * 0x300]
        for t in TITLES:
            for a in AUTHORS:
                if title.startswith(t + b"\0") and publisher.startswith(a + b"\0"):
                    name, author = t.decode(), a.decode()
                    break
            if name:
                break
        if name:
            break
    if not name or not author:
        raise UpdateError("Unrecognized separate Plaza application identity.")
    version = nacp[0x3060 : 0x3070].split(b"\0", 1)[0]
    if not version or any(c < 33 or c > 126 for c in version):
        raise UpdateError("Invalid NACP version.")
    return Image(hashlib.sha256(data).hexdigest(), n, name, author, version.decode("ascii"))


def read_image(path: Path):
    return image_bytes(read_regular(path, MAX_IMAGE))


def app_paths(sd_root: Path):
    root_path(sd_root)
    switch = directory(sd_root / "switch")
    app = directory(switch / "Plaza-NX2")
    return app, app / "Plaza-NX2.nro", app / ".plaza-update"


def package_paths(package: Path):
    root_path(package)
    app = directory(directory(package / "switch") / "Plaza-NX2")
    line = read_regular(package / "SHA256SUMS.txt", 255)
    expected = re.fullmatch(rb"([0-9a-f]{64})  " + re.escape(RELATIVE.encode()) + rb"\n", line)
    if not expected:
        raise UpdateError("Manifest must name exactly the ordinary separate Plaza NRO.")
    commit = read_regular(package / "BUILD-COMMIT.txt", 255)
    if not re.fullmatch(rb"[0-9a-f]{40}\n", commit):
        raise UpdateError("Invalid source commit.")
    return app / "Plaza-NX2.nro", expected.group(1).decode(), commit[:-1].decode()


def probe(sd: Path, package: Path) -> Probe:
    _, live, _ = app_paths(sd)
    source, expected, commit = package_paths(package)
    candidate = read_image(source)
    current = read_image(live)
    if candidate.sha != expected:
        raise UpdateError("Candidate disagrees with SHA256SUMS.txt.")
    return Probe(current, candidate, commit)


def sync_dir(path: Path):
    # Windows does not provide portable directory fsync through this Python API.
    # Files themselves are always flushed. Eject the SD cleanly before removal.
    if os.name == "nt":
        return
    fd = os.open(path, os.O_RDONLY | getattr(os, "O_DIRECTORY", 0))
    try:
        os.fsync(fd)
    finally:
        os.close(fd)


def exclusive_write(dest: Path, data: bytes):
    if lstat_optional(dest) is not None:
        raise UpdateError(f"Existing reserved file preserved: {dest.name}")
    with dest.open("xb") as f:
        f.write(data)
        f.flush()
        os.fsync(f.fileno())


def move_vacant(source: Path, dest: Path):
    st = source.lstat()
    if not ordinary(st, MAX_IMAGE) or lstat_optional(dest) is not None:
        raise UpdateError("Rename refused; destination must be vacant and source ordinary.")
    # Same removable SD, explicit offline single writer. FAT cannot guarantee
    # a two-rename replacement survives power loss, hence retained prior bytes.
    os.rename(source, dest)
    sync_dir(source.parent)
    if source.parent != dest.parent:
        sync_dir(dest.parent)


def match(path: Path, sha: str, size: int) -> str:
    try:
        img = read_image(path)
    except FileNotFoundError:
        return "absent"
    except (OSError, UpdateError):
        return "wrong"
    return "exact" if (img.sha, img.size) == (sha, size) else "wrong"


def copy_known(source: Path, dest: Path, sha: str, size: int):
    data = read_regular(source, MAX_IMAGE)
    img = image_bytes(data)
    if (img.sha, img.size) != (sha, size):
        raise UpdateError("Source no longer matches approved bytes.")
    exclusive_write(dest, data)
    if match(dest, sha, size) != "exact":
        raise UpdateError("Staging verification failed; original preserved.")


def staged_copy(source: Path, dest: Path, sha: str, size: int):
    state = match(dest, sha, size)
    if state == "exact":
        return
    if state != "absent":
        raise UpdateError("Unknown staging file preserved.")
    copy_known(source, dest, sha, size)


def transaction(base: Path, request: str) -> Path:
    if not HEX64.fullmatch(request):
        raise UpdateError("Expected exact lower-case request SHA-256.")
    return base / request


def write_record(tx: Path, r: Record):
    data = (
        f"PLZUPD1\ncommit {r.commit}\nold {r.old} {r.old_size}\n"
        f"new {r.new} {r.new_size}\n{RELATIVE}\n"
    ).encode("ascii")
    temp = tx / "request.tmp"
    exclusive_write(temp, data)
    move_vacant(temp, tx / "request")


def read_record(tx: Path, request: str) -> Record:
    try:
        b = read_regular(tx / "request", 511)
    except FileNotFoundError as e:
        raise UpdateError("Incomplete staged request; preserved.") from e
    m = re.fullmatch(
        rb"PLZUPD1\ncommit ([0-9a-f]{40})\nold ([0-9a-f]{64}) ([0-9]+)\n"
        rb"new ([0-9a-f]{64}) ([0-9]+)\n" + re.escape(RELATIVE.encode()) + rb"\n", b
    )
    if not m:
        raise UpdateError("Invalid staged request record; preserved.")
    commit, old, old_size, new, new_size = (x.decode("ascii") for x in m.groups())
    r = Record(old, int(old_size), new, int(new_size), commit)
    if r.new != request or r.old == r.new or not MIN_IMAGE <= r.old_size <= MAX_IMAGE or not MIN_IMAGE <= r.new_size <= MAX_IMAGE:
        raise UpdateError("Staged request identity mismatch.")
    return r


def status(sd: Path, request: str):
    app, live, base = app_paths(sd)
    directory(base)
    tx = directory(transaction(base, request))
    r = read_record(tx, request)
    if match(tx / "candidate.bin", r.new, r.new_size) != "exact":
        raise UpdateError("Staged candidate changed.")
    previous = match(tx / "previous.bin", r.old, r.old_size)
    displaced = match(tx / "displaced.bin", r.new, r.new_size)
    install = match(tx / "install.tmp", r.new, r.new_size)
    rollback = match(tx / "rollback.tmp", r.old, r.old_size)
    recovery = match(tx / "recovery.tmp", r.old, r.old_size)
    if "wrong" in (previous, displaced, install, rollback, recovery):
        raise UpdateError("Unknown staged/backup bytes; no overwrite.")
    old = match(live, r.old, r.old_size)
    new = "absent" if old == "absent" else match(live, r.new, r.new_size)
    if old == "exact" and previous == "absent" and displaced == rollback == recovery == "absent":
        phase = "pending"
    elif old == "exact" and previous == "exact":
        phase = "rolled-back"
    elif new == "exact" and previous == "exact" and displaced == install == "absent":
        phase = "applied"
    elif old == "absent" and previous == "exact":
        phase = "recovery-required"
    else:
        raise UpdateError("Unresolved live executable state; no overwrite.")
    return phase, r, app, live, tx


def stage(sd: Path, package: Path, old: str, new: str, commit: str):
    p = probe(sd, package)
    if (old, new, commit) != (p.current.sha, p.candidate.sha, p.commit):
        raise UpdateError("Approved hash/current/commit changed.")
    if old == new:
        raise UpdateError("Candidate already matches installed executable.")
    app, live, base = app_paths(sd)
    directory(base, create=True)
    sync_dir(app)
    tx = transaction(base, new)
    r = Record(old, p.current.size, new, p.candidate.size, commit)
    if lstat_optional(tx) is not None:
        phase, existing, *_ = status(sd, new)
        if phase == "pending" and existing == r:
            return
        raise UpdateError("Existing transaction retained; no overwrite.")
    directory(tx, create=True)
    sync_dir(base)
    source, expected, source_commit = package_paths(package)
    if (expected, source_commit) != (new, commit):
        raise UpdateError("Package metadata changed; no live changes.")
    temp = tx / "candidate.tmp"
    copy_known(source, temp, r.new, r.new_size)
    move_vacant(temp, tx / "candidate.bin")
    if match(live, r.old, r.old_size) != "exact":
        raise UpdateError("Installed executable changed; stage preserved.")
    write_record(tx, r)


def apply_offline(sd: Path, request: str):
    phase, r, _, live, tx = status(sd, request)
    if phase != "pending":
        raise UpdateError("Only a pending update may be applied. Inspect status.")
    temp = tx / "install.tmp"
    previous = tx / "previous.bin"
    staged_copy(tx / "candidate.bin", temp, r.new, r.new_size)
    if match(live, r.old, r.old_size) != "exact" or lstat_optional(previous) is not None:
        raise UpdateError("Live executable changed; no overwrite.")
    move_vacant(live, previous)
    if match(previous, r.old, r.old_size) != "exact" or match(temp, r.new, r.new_size) != "exact":
        raise UpdateError("Interrupted after retaining prior; use recover after status.")
    move_vacant(temp, live)
    if status(sd, request)[0] != "applied":
        raise UpdateError("Apply state not verified; inspect status.")


def rollback_offline(sd: Path, request: str, exact_previous: str):
    phase, r, _, live, tx = status(sd, request)
    if phase != "applied" or exact_previous != r.old:
        raise UpdateError("Rollback requires applied state and exact previous SHA.")
    temp = tx / "rollback.tmp"
    displaced = tx / "displaced.bin"
    staged_copy(tx / "previous.bin", temp, r.old, r.old_size)
    if match(live, r.new, r.new_size) != "exact" or lstat_optional(displaced) is not None:
        raise UpdateError("Current executable changed; no overwrite.")
    move_vacant(live, displaced)
    if match(displaced, r.new, r.new_size) != "exact" or match(temp, r.old, r.old_size) != "exact":
        raise UpdateError("Interrupted after retaining new bytes; use recover after status.")
    move_vacant(temp, live)
    if status(sd, request)[0] != "rolled-back":
        raise UpdateError("Rollback state not verified; inspect status.")


def recover_offline(sd: Path, request: str, exact_previous: str):
    phase, r, _, live, tx = status(sd, request)
    if phase != "recovery-required" or exact_previous != r.old or lstat_optional(live) is not None:
        raise UpdateError("Recovery requires missing live file and exact known prior SHA.")
    temp = tx / "recovery.tmp"
    staged_copy(tx / "previous.bin", temp, r.old, r.old_size)
    if match(tx / "previous.bin", r.old, r.old_size) != "exact" or lstat_optional(live) is not None:
        raise UpdateError("Prior/live changed; no overwrite.")
    move_vacant(temp, live)
    if status(sd, request)[0] != "rolled-back":
        raise UpdateError("Recovery state not verified; inspect status.")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="action", required=True)
    for action in ("probe", "stage", "status", "apply", "rollback", "recover"):
        sp = sub.add_parser(action)
        sp.add_argument("--sd", type=Path, required=True, help="Absolute removable SD root")
        if action in ("probe", "stage"):
            sp.add_argument("--package", type=Path, required=True, help="Already extracted official device package")
        else:
            sp.add_argument("--request", required=True, help="Exact staged candidate SHA-256")
        if action == "stage":
            sp.add_argument("--confirm-current", required=True)
            sp.add_argument("--confirm-candidate", required=True)
            sp.add_argument("--confirm-commit", required=True)
        if action in ("apply", "rollback", "recover"):
            sp.add_argument("--offline-confirm", required=True, action="store_true", help="Confirm SD is not being used by the console")
        if action in ("rollback", "recover"):
            sp.add_argument("--confirm-previous", required=True)
    a = parser.parse_args()
    try:
        if a.action == "probe":
            p = probe(a.sd, a.package)
            print(f"Target: {RELATIVE}\nCurrent: {p.current.sha} ({p.current.size} bytes; {p.current.version})")
            print(f"Candidate: {p.candidate.sha} ({p.candidate.size} bytes; {p.candidate.version})\nCommit: {p.commit}")
            if p.current.sha == p.candidate.sha:
                print("Identical executable.")
        elif a.action == "stage":
            stage(a.sd, a.package, a.confirm_current, a.confirm_candidate, a.confirm_commit)
            print("Staged only. The live executable is unchanged.")
        elif a.action == "status":
            phase, r, *_ = status(a.sd, a.request)
            print(f"State: {phase}\nPrevious: {r.old} ({r.old_size} bytes)\nCandidate: {r.new} ({r.new_size} bytes)\nCommit: {r.commit}")
        elif a.action == "apply":
            apply_offline(a.sd, a.request)
            print("Applied to offline SD; console execution has not been tested.")
        elif a.action == "rollback":
            rollback_offline(a.sd, a.request, a.confirm_previous)
            print("Known previous executable restored; user data unchanged.")
        else:
            recover_offline(a.sd, a.request, a.confirm_previous)
            print("Missing executable restored from verified retained prior.")
    except (UpdateError, OSError, ValueError) as e:
        print("Update stopped:", e, file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
