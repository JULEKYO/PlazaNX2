"""Copy compatible local library portraits and banners for an existing Plaza export."""
import argparse
from pathlib import Path
import re
import struct

CAP = 256 * 1024


def dimensions(data):
    """Read the dimensions in a standard baseline or progressive JPEG header."""
    if data[:2] != b'\xff\xd8':
        return None
    i = 2
    while i + 4 <= len(data) and data[i] == 255:
        if data[i + 1] == 255:
            i += 1
            continue
        marker = data[i + 1]
        size = int.from_bytes(data[i + 2:i + 4], 'big')
        if size < 2 or i + 2 + size > len(data):
            return None
        if marker in (192, 193, 194) and size >= 8:
            h, w = struct.unpack_from('>HH', data, i + 5)
            return w, h
        if marker in (217, 218):
            break
        i += 2 + size
    return None


def collect(tsv, cache):
    if tsv.stat().st_size > 600 * 1024 or not cache.is_dir():
        raise ValueError('Select a Plaza export and an existing librarycache directory.')
    lines = tsv.read_text(encoding='utf-8').splitlines()
    if (len(lines) < 3 or lines[0] != 'PLZSTEAM1' or
            lines[2] != str(len(lines) - 3) or len(lines) > 515):
        raise ValueError('Invalid Plaza export.')
    ids = [row.partition('\t')[0] for row in lines[3:]]
    if any(not re.fullmatch('[1-9][0-9]{0,9}', app) for app in ids):
        raise ValueError('Invalid AppID.')
    out = tsv.parent / 'steam-covers'
    if out.is_symlink():
        raise ValueError('Select a regular destination directory.')
    out.mkdir(exist_ok=True)
    total = 0
    for app in ids:
        candidates = [cache / (app + '_library_600x900.jpg'), cache / (app + '_header.jpg')]
        folder = cache / app
        if not folder.is_symlink() and folder.is_dir():
            candidates.extend(sorted(folder.glob('*.jpg')))
        for path in candidates:
            if path.is_symlink() or not path.is_file() or path.stat().st_size > CAP:
                continue
            with path.open('rb') as f:
                data = f.read(CAP + 1)
            w, h = dimensions(data) or (0, 0)
            if len(data) > CAP or not (0 < w <= 1024 and 0 < h <= 1024):
                continue
            if w * 3 == h * 2:
                dest = out / (app + '.jpg')
            elif 2 * h <= w <= 2.25 * h and w >= 128 and h >= 60:
                dest = out / (app + '-wide.jpg')
            else:
                continue
            if dest.exists() or dest.is_symlink():
                continue
            with dest.open('xb') as f:
                f.write(data)
            total += 1
    return total


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('export', type=Path, help='path to steam-library.tsv')
    parser.add_argument('cache', type=Path, help='path to Steam/appcache/librarycache')
    args = parser.parse_args()
    try:
        print('New covers copied:', collect(args.export, args.cache))
    except (ValueError, OSError) as exc:
        parser.error(str(exc))
