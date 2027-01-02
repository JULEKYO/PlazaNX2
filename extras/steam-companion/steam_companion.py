# SPDX-License-Identifier: ISC
"""Read explicitly selected Steam libraries and hand off to installed desktop Steam.
No network, credential access, process injection, or game executable invocation.
"""
from __future__ import annotations

import argparse
from datetime import datetime, timezone
import hashlib
from dataclasses import dataclass
import os
from pathlib import Path
import re
import stat
import subprocess
import sys
import unicodedata

MAX_BYTES = 1024 * 1024
MAX_ENTRIES = 50_000
MAX_MANIFESTS = 4096
MAX_LIBRARIES = 16
MAX_DEPTH = 24
APP_FILENAME = re.compile(r'appmanifest_([1-9][0-9]{0,9})\.acf\Z')
APP_ID = re.compile(r'[1-9][0-9]{0,9}\Z')

class ManifestError(ValueError):
    pass

def valid_id(s: str) -> int:
    if not isinstance(s, str) or not APP_ID.fullmatch(s) or int(s) > 0xffffffff:
        raise ManifestError('invalid numeric AppID')
    return int(s)


def parse_vdf(text: str) -> dict:
    """Strict bounded subset of Valve text KeyValues, rejecting ambiguous duplicates."""
    pos=0; count=0
    def token():
        nonlocal pos, count
        while pos < len(text):
            if text[pos].isspace(): pos += 1
            elif text.startswith('//',pos):
                end=text.find('\n',pos); pos=len(text) if end<0 else end+1
            else: break
        if pos==len(text): return None
        count += 1
        if count>MAX_ENTRIES: raise ManifestError('too many tokens')
        ch=text[pos]; pos+=1
        if ch in '{}': return (ch, '')
        if ch!='"': raise ManifestError('expected quoted KeyValues token')
        result=[]
        while pos<len(text):
            ch=text[pos]; pos+=1
            if ch=='"': return ('s',''.join(result))
            if ch=='\\':
                if pos==len(text): break
                next_ch=text[pos]; pos+=1
                if next_ch not in ('\\','"'): raise ManifestError('unsupported escape')
                ch=next_ch
            if ord(ch)<32: raise ManifestError('control character in token')
            result.append(ch)
            if len(result)>65536: raise ManifestError('oversized token')
        raise ManifestError('unterminated quoted token')
    def obj(depth: int, nested: bool):
        if depth>MAX_DEPTH: raise ManifestError('too deeply nested')
        data={}
        while True:
            t=token()
            if t is None:
                if nested: raise ManifestError('unterminated object')
                return data
            if t[0]=='}':
                if not nested: raise ManifestError('unexpected closing object')
                return data
            if t[0]!='s': raise ManifestError('expected key')
            key=t[1].casefold()
            if key in data: raise ManifestError('duplicate key')
            value=token()
            if value is None: raise ManifestError('missing value')
            if value[0]=='{': data[key]=obj(depth+1, True)
            elif value[0]=='s': data[key]=value[1]
            else: raise ManifestError('unexpected value')
    return obj(0,False)


def not_link(info: os.stat_result) -> bool:
    return not stat.S_ISLNK(info.st_mode) and not (getattr(info,'st_file_attributes',0) & 0x400)


def real_dir(path: Path) -> bool:
    try:
        info=path.lstat()
        return not_link(info) and stat.S_ISDIR(info.st_mode)
    except OSError: return False


def read_manifest(path: Path) -> tuple[bytes, tuple[int,int,int,int]]:
    before=path.lstat()
    if not not_link(before) or not stat.S_ISREG(before.st_mode) or before.st_size>MAX_BYTES:
        raise ManifestError('not a bounded regular manifest')
    flags=os.O_RDONLY | getattr(os,'O_NOFOLLOW',0) | getattr(os,'O_NONBLOCK',0) | getattr(os,'O_BINARY',0)
    fd=os.open(path,flags)
    try:
        opened=os.fstat(fd)
        def stamp(s): return (s.st_dev,s.st_ino,s.st_size,s.st_mtime_ns)
        if not stat.S_ISREG(opened.st_mode) or stamp(opened)!=stamp(before):
            raise ManifestError('manifest changed during read')
        with os.fdopen(fd,'rb',closefd=False) as f: data=f.read(MAX_BYTES+1)
        if len(data)>MAX_BYTES or len(data)!=opened.st_size or stamp(os.fstat(fd))!=stamp(opened):
            raise ManifestError('manifest changed during read')
        return data,stamp(opened)
    finally: os.close(fd)


def display_name(s):
    if not isinstance(s,str) or not s.strip() or len(s)>256: raise ManifestError('invalid name')
    # Escape format/control/bidi and non-printing text before terminal output.
    return ''.join(ch if ch.isprintable() and not unicodedata.category(ch).startswith('C') else '?' for ch in s)

@dataclass(frozen=True)
class Entry:
    appid: int
    name: str
    manifest: Path
    install_dir: Path
    stamp: tuple[int,int,int,int]
    content_sha256: str


def load_entry(path: Path) -> Entry:
    match=APP_FILENAME.fullmatch(path.name)
    if not match: raise ManifestError('invalid manifest filename')
    appid=valid_id(match.group(1))
    if not real_dir(path.parent) or path.parent.name.casefold()!='steamapps':
        raise ManifestError('invalid Steam library directory')
    raw,stamp=read_manifest(path)
    try: root=parse_vdf(raw.decode('utf-8-sig'))
    except UnicodeError as e: raise ManifestError('invalid UTF-8') from e
    state=root.get('appstate')
    if not isinstance(state,dict): raise ManifestError('missing AppState')
    if valid_id(state.get('appid'))!=appid: raise ManifestError('filename and manifest IDs disagree')
    # Conservative desktop-client on-disk convention, not a public Steam API.
    # Reject updating/incomplete/unknown states rather than assuming readiness.
    if state.get('stateflags')!='4': raise ManifestError('not unambiguously fully installed')
    name=display_name(state.get('name'))
    leaf=state.get('installdir')
    if not isinstance(leaf,str) or not leaf or len(leaf)>255 or leaf in ('.','..') or any(c in leaf for c in '/\\:\x00<>|?*"') or leaf[-1] in ' .':
        raise ManifestError('unsafe install directory')
    if any(ord(c)<32 for c in leaf): raise ManifestError('unsafe install directory')
    common=path.parent/'common'; installed=common/leaf
    if not real_dir(common) or not real_dir(installed): raise ManifestError('install directory missing or linked')
    return Entry(appid,name,path,installed,stamp,hashlib.sha256(raw).hexdigest())


def scan(libraries: list[Path]):
    """No recursive scan; only direct appmanifest files from nominated libraries."""
    if not 1<=len(libraries)<=MAX_LIBRARIES: raise ManifestError('select 1–16 libraries')
    entries={}; ambiguous=set(); diagnostics=[]; visited=0; seen=set()
    for given in libraries:
        root=given.absolute()
        folder=root if root.name.casefold()=='steamapps' else root/'steamapps'
        if not real_dir(root) or not real_dir(folder): raise ManifestError('library folder absent or linked')
        folder=folder.resolve(strict=True)
        if folder in seen: continue
        seen.add(folder)
        with os.scandir(folder) as listing:
            for item in listing:
                visited+=1
                if visited>MAX_MANIFESTS: raise ManifestError('directory entry limit exceeded')
                if not APP_FILENAME.fullmatch(item.name): continue
                try: entry=load_entry(folder/item.name)
                except (ManifestError,OSError) as exc:
                    diagnostics.append((item.name,type(exc).__name__)); continue
                if entry.appid in entries or entry.appid in ambiguous:
                    entries.pop(entry.appid,None); ambiguous.add(entry.appid); continue
                entries[entry.appid]=entry
    return entries,ambiguous,diagnostics


MAX_EXPORT_ENTRIES = 512
MAX_EXPORT_BYTES = 600 * 1024

def export_snapshot(entries: dict[int, Entry], output: Path, now: datetime | None = None):
    """Explicit local metadata only; never export install paths, credentials,
    manifests, ownership claims or game data. Exclusive creation."""
    if len(entries) > MAX_EXPORT_ENTRIES:
        raise ManifestError('export exceeds 512 entries; select fewer libraries')
    stamp=(now or datetime.now(timezone.utc)).astimezone(timezone.utc).strftime('%Y-%m-%dT%H:%M:%SZ')
    rows=[f'PLZSTEAM1\n{stamp}\n{len(entries)}\n']
    for e in sorted(entries.values(), key=lambda e:(e.name.casefold(),e.appid)):
        name=display_name(e.name)
        if len(name.encode('utf-8'))>1024: raise ManifestError('export title too long')
        rows.append(f'{e.appid}\t{name}\n')
    data=''.join(rows).encode('utf-8')
    if len(data)>MAX_EXPORT_BYTES: raise ManifestError('export exceeds byte limit')
    with output.open('xb') as f:
        f.write(data)
        f.flush()
        os.fsync(f.fileno())

def steam_uri(appid: int) -> str:
    if type(appid) is not int or not 1<=appid<=0xffffffff: raise ManifestError('invalid numeric AppID')
    return f'steam://run/{appid}'


def desktop_handoff(uri: str):
    # Validate entire generated URI even at the platform boundary.
    if not uri.startswith('steam://run/') or steam_uri(valid_id(uri[12:]))!=uri:
        raise ManifestError('invalid Steam URI')
    if sys.platform=='win32': os.startfile(uri)  # type: ignore[attr-defined]
    elif sys.platform=='darwin': subprocess.run(['/usr/bin/open',uri],check=True,timeout=30)
    elif sys.platform.startswith('linux'):
        subprocess.run(['/usr/bin/xdg-open',uri],check=True,timeout=30)
    else: raise ManifestError('unsupported desktop OS')


def launch(entry: Entry, confirmation: str, dispatcher=desktop_handoff):
    if confirmation!=f'RUN {entry.appid}': raise ManifestError('launch cancelled')
    if load_entry(entry.manifest)!=entry: raise ManifestError('manifest changed; refresh and review')
    dispatcher(steam_uri(entry.appid))


def main(argv=None):
    parser=argparse.ArgumentParser(description='Read-only local Steam library browser / explicit desktop handoff')
    parser.add_argument('--library',type=Path,action='append',required=True,help='Steam library root or steamapps folder (repeatable)')
    subs=parser.add_subparsers(dest='action',required=True)
    subs.add_parser('list')
    exp=subs.add_parser('export'); exp.add_argument('--output', type=Path, required=True, help='new local metadata file (never overwritten)')
    run=subs.add_parser('launch'); run.add_argument('appid')
    args=parser.parse_args(argv)
    try:
        entries,ambiguous,skipped=scan(args.library)
        if args.action=='list':
            for item in sorted(entries.values(), key=lambda e:(e.name.casefold(),e.appid)):
                print(f'{item.appid}\t{item.name}')
            print(f'{len(entries)} candidates; {len(ambiguous)} ambiguous; {len(skipped)} excluded manifests.')
            return 0
        if args.action=='export':
            export_snapshot(entries,args.output)
            print(f'Exported {len(entries)} desktop install candidates; no ownership or live status verified.')
            return 0
        appid=valid_id(args.appid)
        if appid not in entries: raise ManifestError('AppID not found in reviewed local installation candidates')
        item=entries[appid]
        if not sys.stdin.isatty(): raise ManifestError('interactive approval is required')
        print(f'Request desktop Steam launch: {item.name} ({appid})\nThis may start Steam or a local game. Steam controls login, ownership and installation.')
        approval=input(f'Type RUN {appid} to confirm: ')
        launch(item,approval)
        print('Desktop handoff requested. Game start, ownership and streaming are not verified.')
        return 0
    except (OSError,ManifestError,subprocess.SubprocessError,EOFError) as e:
        print('Request stopped:', type(e).__name__, str(e) if isinstance(e,ManifestError) else 'desktop or filesystem operation failed',file=sys.stderr)
        return 1

if __name__=='__main__': raise SystemExit(main())
