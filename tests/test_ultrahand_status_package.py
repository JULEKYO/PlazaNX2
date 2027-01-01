#!/usr/bin/env python3
"""Static safety/language check, not an Ultrahand interpreter or hardware test."""
from pathlib import Path
import re, json
root = Path(__file__).resolve().parents[1]
folder = root / "extras/ultrahand/Plaza-NX2-Status"
assert set(p.relative_to(folder).as_posix() for p in folder.rglob("*") if p.is_file()) == {"package.ini", "lang/pl.json"}
lines = (folder/"package.ini").read_text().splitlines()
allowed_header={"title","version","creator","about","system","show_widget","show_version","color","mode","polling","wrapping_mode"}
allowed_fields={"hos_version","hen_version","ultrahand_version","ovlloader_version","volume","backlight","airplane_state"}
section = None; rows = []; headers = {}
for line in lines:
    if not line: continue
    if line.startswith(";"):
        key, value = line[1:].split("=",1)
        assert key in allowed_header
        headers[key] = value
        continue
    if line in ("[Runtime status]", "[Package Info]"):
        section=line
        continue
    assert section == "[Runtime status]"
    match=re.fullmatch(r"'([^']+)' = '\{([a-z_]+)\}'", line)
    assert match, f"Unexpected command or row: {line}"
    label, field=match.groups()
    assert field in allowed_fields
    rows.append((label,field))
assert headers["system"]=="ounce" and headers["mode"]=="table" and headers["polling"]=="true" and headers["show_widget"]=="true"
assert set(field for _,field in rows)==allowed_fields and len(rows)==len(allowed_fields)
translations=json.loads((folder/"lang/pl.json").read_text())
assert isinstance(translations,dict) and all(isinstance(k,str) and isinstance(v,str) for k,v in translations.items())
print("PASS optional Ultrahand package static documented table fields, no executable commands or hooks")
