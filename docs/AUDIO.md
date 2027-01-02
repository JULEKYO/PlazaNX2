# Portable audio core (clean rewrite)

This is the original Plaza-NX2 portable PCM mixer, not a physical audio-device driver. It reads a user's existing local WAV or, when linked to the official libopusfile port, Ogg Opus in read-only mode. No music, game sounds, or Nintendo assets are bundled, fetched, synthesized or reconstructed. A build without the codec explicitly reports Opus unsupported; users may supply compatible WAV.

## Supported audio

- RIFF/WAVE PCM format 1, signed little-endian 16-bit, mono/stereo; sample rate 48,000 Hz or 44,100 Hz.
- Optional genuine Ogg Opus via libopusfile, seekable single-link mono/stereo, at most 256 MiB local file; decoded in bounded blocks at 48 kHz, with pre-skip/end trim and loop handled through library APIs.
- Interleaved stereo PCM16 output at 48,000 Hz; mono duplicates channels. 44.1 kHz uses integer-phase linear interpolation, including between final and first frame of loops.
- Normal WAV chunks may be reordered; unknown chunks skipped with padding. RIFF size, chunk lengths, format consistency and sample alignment checked. Duplicate fmt/data, empty/truncated data, invalid lengths rejected. Maximum 512 chunks; no arbitrary decompression. Stable regular input files only (no directory/FIFO/device).
- Music loops at its data boundary. Crossfading replacement and fade-out use 0–10,000 ms durations. An invalid replacement leaves the old playback position and gains unchanged.
- Up to four simultaneous one-shot SFX, independently controlled music/SFX gains 0–100%, saturating output and measured clipping counter.
- Up to two music file handles (current plus retiring) and four SFX; each voice holds 256 PCM input frames plus interpolation state. No whole-song or whole-SFX buffering. A second replacement during an existing crossfade may discard the earlier retiring stream to preserve bounded state.

## Native integration contract

Include `src/audio/mixer.c` and its header in the native target. Create one `PlazaAudioMixer`, play a selected user file with `plazaAudioPlayMusic(m,path,fade_ms)` and queue `plazaAudioRender(m,buffer,frames)` as interleaved stereo PCM16 to the documented audio API. The caller should keep device-ready buffers queued and account for filesystem latency; the portable renderer may do synchronous file reads and seeks during render, so do not call it from an interrupt callback or a latency-critical UI thread. Serialize commands and rendering in one audio owner/worker (not thread-safe). Frames per call at most 4096. Stop/close before application handoff and destroy at shutdown; native device ownership and return cleanup are separate tests.

The caller chooses music/SFX paths from user themes and global configuration and can reload the same path live by calling PlayMusic again. Automatic file-watch notifications and end-to-end physical audio verification are still separate work. The native worker owns local path resolution and the device queue.

Use only audio supplied by users or otherwise authorized assets. Do not copy console files into the repository or automatic downloads.

## Host regression

```sh
cc -std=c11 -O2 -Wall -Wextra -Werror -pedantic src/audio/mixer.c tests/test_mixer.c -o /tmp/plaza-audio-test
/tmp/plaza-audio-test
```

All test fixtures are synthetic short PCM numeric signals in a private temporary directory, removed after test. Host ASan/UBSan also passed; leak sanitizer is unavailable in the sandbox. These tests are not Switch 2 hardware audio verification.


## R21 native audio output
A dedicated libounce thread owns the streaming mixer and audio service.
It initializes the documented PCM16 stereo 48 kHz output and submits three
page-aligned 4096-byte buffers; returned buffers are checked against the
owned queue before reuse. Stop/flush/service close precede buffer release.
UI commands pass through a bounded synchronized queue, rather than doing
file reads on the render thread. The adapter closes before ordinary NRO or
system title handoff, and restores the local setup if the request is rejected.

Place a user-owned PCM16 WAV at `switch/Plaza-NX2/music.wav`. A style-specific
`themes/<style>/music.wav` overrides it, with global fallback. Style changes
request a fade and X in Settings → Audio reloads the audio files. Music enable
and separate music/SFX gains persist in the Plaza-only validated
`config/audio.v1` on explicit Save. Global/theme `sfx/select.wav`,
`confirm.wav`, `back.wav`, `folder_open.wav`, `folder_close.wav`,
`page.wav`, `launch.wav`, `error.wav`, `startup.wav` are optional local
sources (missing/invalid files fail gracefully; only implemented controller
events are dispatched). No audio tracks are bundled.

Reviewed [libounce audio service](https://github.com/ouncebrew/libounce/blob/00c83479fa023404d71736eaa9afe95fbfc303e8/nx/include/switch/services/audout.h)
and [thread API](https://github.com/ouncebrew/libounce/blob/00c83479fa023404d71736eaa9afe95fbfc303e8/nx/include/switch/kernel/thread.h).
The native adapter recording test runs a real host worker, loads synthetic
WAV data, checks page alignment and nonzero PCM submission, saved preference
bytes and orderly teardown. Physical audio service behavior, latency, route
changes, alternate local track picker and final device playback remain pending.


## R34 local music compatibility and diagnostics

Search order: style theme directory under `sdmc:/switch/Plaza-NX2/themes/<style>/`,
then `sdmc:/switch/Plaza-NX2/`, then original `sdmc:/config/plazanx2/`.
Each accepts `music.wav`, `menu.wav`, `music.opus`, `menu.opus` in that order.
The original local file remains untouched; X in Settings → Audio explicitly
reloads it. A bad override may fall back to a valid lower-priority source.
If all files fail, the prior valid stream is kept. The settings view reports
missing file, read error, unsupported/corrupt file, disabled Opus decoder,
selected local source and audio IPC failure separately. Until at least one
submitted buffer is returned, output is starting; an approximately two-second
absence of returned buffers is reported and polling continues for recovery.
A returned buffer is not by itself proof of audible physical output.

The real optional Opus path compiles with `PLZ_HAVE_OPUSFILE` and the official
devkitPro `switch-opusfile`, `switch-libopus`, `switch-libogg` packages; use the
portlibs headers (including opus subdirectory) and link `-lopusfile -lopus
-logg -lm`. No protected sound asset is included. Respect codec and dependency
redistribution notices. Primary sources:
[devkitPro opusfile port](https://github.com/devkitPro/pacman-packages/blob/master/switch/opusfile/PKGBUILD),
[libopusfile](https://opus-codec.org/docs/opusfile_api-0.12/).

Host actual decoder verification against official signed Debian libopusfile
0.12: a privately synthetic 3,000-frame Ogg Opus noise fixture encoded with
ffmpeg decoded within two PCM LSB of direct libopusfile output; two loops of
3,000 frames and one-shot EOF passed strict C11 and ASan/UBSan. Source selection
tests passed linked and unlinked (including both older/new menu.opus paths).
No owner-provided music bytes were used in these host tests. The licensed
native build and physical Switch 2 audio playback remain separate verification.

Audio → Music source supports Default / theme and Homebrew Channel. The second
option only reads a user-supplied `homebrew-channel.wav` or
`homebrew-channel.opus` placed under `switch/Plaza-NX2/` (or legacy config).
No soundtrack is shipped; a missing selected file stops the previous track
and shows the missing-file instructions. The choice saves alongside both gains,
and pre-existing audio.v1 preferences default to Default / theme.

## R35 playback timing
Six 1024-frame PCM buffers reserve about 128 ms at 48 kHz. The worker refills before optional filesystem work, flushes PCM cache before submitting each buffer, caches short effects, and may retain up to 8 MiB of compressed local Opus data while decoding incrementally. A clocked host stress test artificially delayed release processing by 80 ms during 120 navigation events: zero underruns. This is not a measurement from a physical Switch 2.

### Optional original fallback

Quiet Orbit, an original procedural 40-second, stereo 48 kHz ambience loop,
can be installed in `switch/Plaza-NX2/builtin/quiet-orbit.opus` from the
separate diagnostic archive optional assets. Do not overwrite any existing
file. Default/theme uses it only if all user candidates are missing; a bad
user file or I/O error is not silently hidden. Homebrew Channel mode continues
to require the user's own authorized local file, not Quiet Orbit. The same
existing looping audio worker plays the fallback; no second decoder or
renderer path. See `assets/music/README.md` for creation/verification details.

## Local compressed formats

The native graphics target now supports bounded local MP3 and native FLAC
through pinned MIT-0 dr_libs codecs. See [COMPRESSED-AUDIO.md](COMPRESSED-AUDIO.md)
for exact supported geometry, source/license provenance and tests. Existing
WAV/Opus and the original fallback remain available. Native Ogg Vorbis is
also supported through the bounded [Vorbis adapter](VORBIS-AUDIO.md).

## Track information

Bounded original metadata extraction now displays title/artist/album
from MP3 ID3v2 and native FLAC/Ogg Vorbis comments on the catalog worker.
See [TRACK-TAGS.md](TRACK-TAGS.md). Bounded MP3/FLAC front-cover artwork is provided; see [ALBUM-ART.md](ALBUM-ART.md).

Clean SD-ready includes the original click at the reserved `builtin/click.wav` path. Per-event and user legacy/custom click files remain higher priority. The packaged fallback never replaces `sfx/click.wav`.
