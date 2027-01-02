# Local track information and bounded Unicode tags

The existing worker-based local music catalog and player now extract real
title, artist and album metadata from validated local MP3, native FLAC
and Ogg Vorbis, in addition to the prior WAV RIFF INFO and linked Opus
tags. No audio or metadata is downloaded. The player panel displays
selected track details before playing, then actual playing track details;
missing artist/album values are explicitly Unknown, and title falls back
to the local filename. No filesystem reads occur in the UI paint path.

## Original parser and limits

`src/audio/track_tags.[ch]` is an original read-only parser following
[ID3v2.4 structure](https://id3.org/id3v2.4.0-structure),
[ID3 frames](https://id3.org/id3v2.4.0-frames) and
[Xiph Vorbis comment specification](https://www.xiph.org/vorbis/doc/v-comment.html).
The FLAC metadata block uses the format's Vorbis comment representation
described by [Xiph](https://wiki.xiph.org/Metadata).
The parser works only on the already opened, validated codec descriptor,
then restores the original file position; no reopening by path and no writes.

- MP3: ID3v2.2/2.3/2.4 ordinary title, primary artist and album text
  frames; bounded ISO-8859-1, UTF-8, UTF-16 BOM, UTF-16BE. ID3v2.3/v2.4
  actual encoded fixtures were tested. Unsupported tag flags, extended
  headers, unsynchronization, compression, encrypted/grouped frames
  are refused/skipped rather than interpreted as ordinary text. ID3v1
  is not implemented.
- FLAC: one bounded native metadata block type 4, little-endian lengths.
  Ogg Vorbis: reconstruct only the initial identification and comment
  packets, validating bound, serial, page sequence and continuation.
  The parent Vorbis decoder already validates the entire stream's CRCs.
  Both interpret TITLE/ARTIST/ALBUM case-insensitively and use first
  valid nonempty value. Duplicate metadata structures, malformed lengths,
  invalid UTF-8, embedded NUL or oversize header fail closed for metadata;
  valid audio can still play with filename fallback. Unknown fields ignored.
- Existing Opus tags still come from the genuine libopusfile decoder, but
  copied values are now bounded to 4 KiB input before UTF-8 truncation.
- Maximum 64 MiB input, 64 KiB inspected header/comment block, 4 KiB
  selected text field, 128 comment entries, 512 ID3 frames, 128 Ogg
  metadata pages and 128 FLAC metadata blocks. The only variable parser
  allocation is a single at-most-64-KiB comment block/packet; no track-sized
  allocation. The fixed output field is 128 bytes including NUL. Unicode
  escapes/encoding are validated, surrogate pairs converted to UTF-8,
  output never cuts through a codepoint. Control and bidi override
  characters are sanitized in newly parsed metadata. Existing WAV/Opus
  rendering behavior is preserved.
- Embedded artwork is deliberately not loaded or decoded. A later
  selected-art worker cache can use the existing bounded JPEG/PNG image
  decoder, but embedding large per-track pixel buffers would multiply
  memory across catalog, active queue, playlist and UI snapshots. No
  dummy artwork or art availability claim is made here.

## Actual verification

`make test-track-tags` and `make test-track-tags-sanitize` generate their
own non-musical sine fixtures with ffmpeg codecs. Strict C11 / pedantic /
Wall / Wextra / Werror and ASan/UBSan passed, including testing with actual
libopusfile linked. Exact Polish/Japanese Unicode and supplementary-plane
character are verified for real FFmpeg ID3v2.3 UTF-16, ID3v2.4 UTF-8,
FLAC, Ogg Vorbis and Opus tags; 128-byte character boundary and line
control sanitization tested. Truncated/corrupt length, 70,000-character
oversize tags, valid no-tag files, catalog fallback, actual local player
decode and input SHA unchanged assertions passed. Actual player modal
paint test verifies selected/playing title/artist/album, Unknown and
bounded screen geometry. Previous MP3/FLAC/Vorbis decoding tests passed.
LeakSanitizer disabled in restricted tracing sandbox, no leak claim.
No physical Switch 2 or runtime album artwork testing is claimed.
