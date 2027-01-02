#!/usr/bin/env python3
# SPDX-License-Identifier: ISC
import hashlib
import pathlib
import subprocess
import tempfile

ROOT = pathlib.Path(__file__).resolve().parents[1]
SCRIPT = ROOT / "ci/package_sd_ready.py"
APP = pathlib.Path("switch/Plaza-NX2")
with tempfile.TemporaryDirectory() as temp:
    root = pathlib.Path(temp)
    source = root / "input"
    (source / APP / "sfx").mkdir(parents=True)
    (source / "optional/builtin").mkdir(parents=True)
    (source / "optional/builtin/quiet-orbit.opus").write_bytes(b"synthetic-original-fixture")
    (source / "optional/QUIET-ORBIT.txt").write_text("fixture original source")
    nro = bytearray(256); nro[16:20] = b"NRO0"
    (source / APP / "Plaza-NX2.nro").write_bytes(nro)
    (source / APP / "sfx/click.wav").write_bytes(b"fixture")
    (source / "BUILD-COMMIT.txt").write_text("a" * 40 + "\n")
    (source / "SHA256SUMS.txt").write_text(hashlib.sha256(nro).hexdigest() + "  switch/Plaza-NX2/Plaza-NX2.nro\n")
    for f in ("LICENSE.md", "DEJAVU-FONT.txt", "PLAZA-JP-OFL.txt", "STB-LICENSE.txt", "DR-LIBS-LICENSE.txt", "KAIHEN-LICENSE.txt", "LUCIDE-LICENSE.txt", "TEST-PL.md", "HARDWARE-ACCEPTANCE.md"):
        (source / f).write_text("fixture")
    out = root / "output"
    def run(out):
        return subprocess.run(["python3", str(SCRIPT), "--in", str(source), "--out", str(out)], capture_output=True)
    assert run(out).returncode == 0
    assert {p.name for p in out.iterdir()} == {"switch"}
    assert (out / APP / "Plaza-NX2.nro").read_bytes() == nro
    assert all(p.is_relative_to(out / APP) for p in out.rglob("*") if p.is_file())
    assert not (out / APP / "sfx/click.wav").exists()
    assert (out / APP / "builtin/quiet-orbit.opus").read_bytes() == b"synthetic-original-fixture"
    assert (out / APP / "builtin/click.wav").read_bytes() == b"fixture"
    assert (out / APP / "notices/LICENSE.md").read_text() == "fixture"
    assert run(out).returncode != 0
    # New diagnostic adds exactly one reserved original asset; old fixtures still stage.
    (source / "optional/builtin/cloud-lantern.mp3").write_bytes(b"synthetic-cloud")
    assert run(root / "both").returncode == 0
    assert (root / "both" / APP / "builtin/cloud-lantern.mp3").read_bytes() == b"synthetic-cloud"
    assert not (out / APP / "builtin/cloud-lantern.mp3").exists()
    (source / "hbmenu.nro").write_bytes(b"bad")
    assert run(root / "bad").returncode != 0 and not (root / "bad").exists()
    (source / "hbmenu.nro").unlink()
    (source / "link").symlink_to(source / "LICENSE.md")
    assert run(root / "link").returncode != 0
    (source / "link").unlink()
    (source / APP / "Plaza-NX2.nro").write_bytes(b"changed")
    assert run(root / "mismatch").returncode != 0
print("PASS SD-ready: only switch/Plaza-NX2, exact NRO/hash, bundled required notices in app folder, builtin fallback click, rejects root/symlink/overwrites")
