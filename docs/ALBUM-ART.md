# Selected/playing local album cover

Real local embedded front-cover artwork is supported for ordinary
[ID3v2.3 APIC](https://id3.org/id3v2.3.0),
[ID3v2.4 APIC](https://id3.org/id3v2.4.0-frames) and
[native FLAC PICTURE](https://www.rfc-editor.org/rfc/rfc9639.html) metadata.
Only an embedded PNG or JPEG with picture type 3 (front cover) is decoded.
The user's media files are read-only; external image links and any other
format are never followed. No artwork is downloaded.

## Strict bounds and isolation

- The parser opens only approved local library descendants at Music/ or
  switch/Plaza-NX2/music/; no arbitrary path, parent, hidden component,
  config, save, system or root hbmenu access. Host opens directories and
  files descriptor-relatively without following symlinks, rejects hardlinks
  and special files. Native FAT branch checks path parts as directories.
  Validate regular file identity before/after decode and reopen the same
  approved path to verify identity; if changed, discard the result.
- 64 MiB input, at most 4 MiB examined metadata region, 512 ID3 frames and
  128 FLAC blocks. APIC only ordinary v2.3/v2.4 header/format flags, bounded
  description terminator. FLAC PICTURE uses checked big-endian field sizes.
  For both, require actual PNG/JPEG signature and media type, at most
  128 KiB encoded image, actual dimensions at most 512×512 via current
  stb_image info/decode. FLAC width/height must independently agree with
  the decoded image; unknown/mismatched dimensions are unsupported.
- Reuse the existing pinned and licensed stb image decoder, no new
  third-party dependency. Downsample to at most 96×96 RGBA, preserving
  source aspect. No full audio decode, no full-track buffering and no
  artwork bytes in any 256-track catalog/queue/persistent-playlist array.
  One active immutable thumbnail, one pending bounded request/result.
- Read/decode occurs on a dedicated event-driven worker only when a
  selected/playing track identity changes. The tiny existing audio snapshot
  adds a path for actual currently playing track, independent of visible page.
  Desired path and catalog generation determine request identity; each
  selection/rebuild/exit changes consumer generation. Older in-flight
  results are discarded, not displayed. Stopping/back/refresh/exit
  invalidates the artwork request and forgets old GPU identity before
  free. Successful image is immutable while its owner lives; GPU register
  uses the matching generation, and render never reads files. No idle
  artwork polling after a result is available.
- While loading, show existing generic audio icon and Reading cover.
  Missing or unsupported artwork has a truthful generic icon label.
  No Vorbis/Opus METADATA_BLOCK_PICTURE, APIC v2.2, arbitrary image URL,
  multiframe animations, high-resolution full artwork or disk cache.

## Actual verification

`make test-album-art` / `make test-album-art-sanitize` uses ffmpeg encoders
and original generated solid-color PNG/JPEG fixture images embedded into
synthetic diagnostic tones. Strict C11 / pedantic / Wall / Wextra / Werror
and ASan/UBSan passed. Verified actual decoded pixels and aspect for APIC
MP3 PNG and FLAC PICTURE JPEG, missing cover fallback, bad signature,
oversized dimensions, malformed/unsafe path and symlink rejection, and no
input SHA mutation. Real event-driven worker test blocks an old decoder,
queues a replacement, releases it and asserts only new generation pixels
publish; separate cancellation case proves no stale result after exit.
UI paint test checks real cover callback, truthful fallback and geometry.

`PLZ_ALBUM_TEST=1 python3 tests/test_native_graphics.py` runs the full actual
host recording launcher with synthetic covers. Verified 144 paired host
frames, exact magenta selected cover, subsequent green selected cover,
green actual next-playing track artwork, and no retained album pixels
after leaving the player. Zero real title launch; files unchanged.
Unmodified existing full native host regression also passed. Physical
Switch 2 GPU upload, actual device timings and native compilation have
not yet been verified by this isolated lab. LeakSanitizer disabled in
restricted tracing sandbox, no leak claim.
