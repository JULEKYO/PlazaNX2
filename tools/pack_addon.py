#!/usr/bin/env python3
"""Build a deterministic Plaza data add-on archive (not executable or HPAK ZIP)."""
import argparse
import hashlib
import pathlib
import re
import stat
import os

MAX = 64 * 1024 * 1024
ID = re.compile(r"[a-z0-9][a-z0-9_-]{0,46}\Z")
VERSION = re.compile(r"[a-z0-9][a-z0-9._-]{0,30}\Z")
MEMBER = re.compile(r"[a-z0-9][a-z0-9._-]*(?:/[a-z0-9][a-z0-9._-]*)*\Z")


def field(text, cap):
    if not text or len(text) >= cap or any(not 32 <= ord(c) <= 126 for c in text):
        raise ValueError("metadata must be bounded printable ASCII")
    return text


def make(args):
    if not ID.fullmatch(args.id) or not VERSION.fullmatch(args.version):
        raise ValueError("bad ID/version")
    deps = []
    for value in args.dep:
        ident, sep, version = value.partition("@")
        if not sep or not ID.fullmatch(ident) or not VERSION.fullmatch(version) or ident == args.id:
            raise ValueError("bad dependency")
        deps.append((ident, version))
    if len(deps) > 8 or len({d[0] for d in deps}) != len(deps):
        raise ValueError("dependency cap or duplicate")
    root = args.directory.absolute()
    if root.is_symlink() or not root.is_dir():
        raise ValueError("directory required")
    files = []
    total = 0
    for p in sorted(root.rglob("*")):
        st = p.lstat()
        if stat.S_ISDIR(st.st_mode):
            continue
        if not stat.S_ISREG(st.st_mode) or p.is_symlink():
            raise ValueError("symlink or nonregular file")
        name = p.relative_to(root).as_posix()
        if len(name) >= 160 or not MEMBER.fullmatch(name) or any(x.endswith(".") for x in name.split("/")):
            raise ValueError("invalid virtual member name: " + name)
        if st.st_size > MAX - total or len(files) >= 64:
            raise ValueError("package limit")
        with p.open("rb") as f:
            data = f.read(MAX - total + 1)
        if len(data) != st.st_size:
            raise ValueError("file changed while reading")
        total += len(data)
        files.append((name, data))
    if not files:
        raise ValueError("empty package")
    # Write only a new output outside the source directory. No overwrite.
    out = args.output.absolute()
    if root == out or root in out.parents:
        raise ValueError("output must be outside input directory")
    header = ["PLZADDON1", "id " + args.id, "version " + args.version,
              "name " + field(args.name, 96), "description " + field(args.description, 240), "target nx2"]
    for ident, version in sorted(deps):
        header.append(f"depends {ident}@{version}")
    for name, data in files:
        header.append(f"file {len(data)} {hashlib.sha256(data).hexdigest()} {name}")
    header.append("end")
    whole = hashlib.sha256()
    fd = os.open(out, os.O_CREAT | os.O_EXCL | os.O_WRONLY, 0o600)
    with os.fdopen(fd, "wb") as file:
        meta = ("\n".join(header) + "\n").encode("ascii")
        file.write(meta)
        whole.update(meta)
        for _, data in files:
            file.write(data)
            whole.update(data)
        file.flush()
        os.fsync(file.fileno())
    print(whole.hexdigest(), out.name)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=pathlib.Path)
    parser.add_argument("output", type=pathlib.Path)
    parser.add_argument("--id", required=True)
    parser.add_argument("--version", required=True)
    parser.add_argument("--name", required=True)
    parser.add_argument("--description", required=True)
    parser.add_argument("--dep", action="append", default=[])
    make(parser.parse_args())
