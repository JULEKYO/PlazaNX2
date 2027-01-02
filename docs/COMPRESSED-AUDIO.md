# Streaming local MP3 and FLAC decoding

Real optional decoders are compiled into the native graphics target using
`PLZ_HAVE_COMPRESSED`. No downloaded songs, proprietary recordings,
network streaming or external services are included. User-provided music
only, plus any independently configured original Plaza fallback already
present in the launcher. WAV and the existing libopusfile path are unchanged.
Ogg Vorbis is supported by the separate pinned stb_vorbis adapter; see
[VORBIS-AUDIO.md](VORBIS-AUDIO.md). Ogg Opus remains supported with libopusfile.

## Source and notices

Vendored unmodified upstream [dr_libs](https://github.com/mackron/dr_libs)
commit [48837c8902700d847f791c08c3c865006380dba9](https://github.com/mackron/dr_libs/commit/48837c8902700d847f791c08c3c865006380dba9),
resolved from upstream HEAD using git ls-remote and fetched by exact
commit over HTTPS. Header version labels: dr_mp3 0.7.5 unreleased, dr_flac
0.13.5 TBD. This source snapshot contains the corrected widening in
the MP3 Xing frame-count multiplication. Choose the upstream MIT-0
alternative; original full license retained in `third_party/dr_libs/LICENSE`
and each header. Source SHA-256:
- dr_mp3.h: ad4d9274f7a49438950924b9592140028f76d3bcddd72ec1625349d78549f963
- dr_flac.h: 63ad404f8ef7b46effd0ad467d3838252a5de5e777a823ecc6b779da11794183
- LICENSE: dd1c647e6f767f8ff4b2dfae0fed314726600a01e0cf1ef556afddd5fa96ff15

Include the license as `DR-LIBS-LICENSE.txt` alongside the existing
diagnostic notices before SD packaging. This is a source license notice,
not an audio asset. No codec services or accounts required.

## Scope and bounds

- Native FLAC stream with valid STREAMINFO, 8–24-bit source, mono/stereo,
  8–48 kHz, finite known sample count.
- MPEG layer III (MP3), MPEG 1/2/2.5, mono/stereo, constant rate/channel
  geometry, 8–48 kHz, CBR or VBR. Reject malformed or truncated frames,
  free-format, mixed sample-rate/channel streams, unsupported trailing
  structures; accept leading bounded ID3 and optional ID3v1 tail.
- Both formats: maximum 64 MiB input, two hours, bounded metadata (4 MiB),
  codec allocation budget 4 MiB per voice. Decoder owns the initially
  validated file descriptor; no whole-track PCM or compressed file buffer.
  The mixer reads blocks of 1024 PCM frames and uses its existing rational
  48 kHz output interpolation. End/loop/seek remain file-bound. Invalid
  replacement does not discard the current playing track. Corruption found
  after initial preview stops at the actual decoder failure.
- Metadata: real bounded ID3v2 (MP3) and Vorbis comments (FLAC) now
  supply title, artist and album; filename fallback if absent/invalid.
  Selected MP3/FLAC front-cover artwork is supported; see [ALBUM-ART.md](ALBUM-ART.md). WAV/Opus existing tags remain supported.
  See [TRACK-TAGS.md](TRACK-TAGS.md). Indexed duration is derived
  from real codec and validated geometry. A damaged FLAC that has a valid
  initial frame but a corrupt later frame may still appear in the catalog.
- MP3 frame-boundary validation scans encoded headers before playback;
  long CBR/VBR tracks may be slower to open or seek. Work happens on
  existing audio/catalog worker rather than the rendering thread. Physical
  Switch 2 CPU use and audio latency not yet measured. MP3 brute-force seek
  cost is not claimed to be constant time; common short files were tested.

Add local files to /Music or /switch/Plaza-NX2/music. Use music.mp3,
menu.mp3, music.flac or menu.flac at the existing theme/global/legacy music
locations. HBC selection can use user-supplied homebrew-channel.mp3 or
homebrew-channel.flac (no protected music provided). Existing WAV/Opus
priority and Quiet Orbit last-resort logic are retained.

## Verification

Run `make test-compressed-audio` and `make test-compressed-audio-sanitize`.
These tests require ffmpeg with FLAC and libmp3lame only to generate
synthetic test signals from scratch. No downloaded music or recorded
material is used. Linux strict C11/pedantic/Wall/Wextra/Werror and
ASan/UBSan validated FLAC exact bit-for-bit 48 kHz stereo PCM against
independent ffmpeg, real 44.1 kHz MP3 stereo and 32 kHz MP3 mono conversion,
duration, loop, seek, pause, crossfade, corrupt replacement refusal, real
catalog and local player selection, and theme/global file selection.
LeakSanitizer disabled in restricted tracing sandbox; no leak claim.
Existing WAV mixer regression and full host native recording regression
also passed in isolated R46 with compressed support enabled. No native
hardware runtime, Nintendo Switch 2 audio timing or real USB testing.
