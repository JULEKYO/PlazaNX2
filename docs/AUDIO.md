# Portable audio core (clean rewrite)

This is the original Plaza-NX2 portable PCM mixer, not a physical audio-device driver. It reads a user's existing local WAV in binary read-only mode; no music, game sounds, or Nintendo assets are bundled, fetched, synthesized or reconstructed. No code converts or decodes Opus. A separately licensed, audited Opus decoder with its notices and target build test would be needed. Unless/until that dependency is integrated and hardware-verified, an OPUS file is explicitly reported unsupported; users may supply their own compatible WAV.

## Supported audio

- RIFF/WAVE PCM format 1, signed little-endian 16-bit, mono/stereo; sample rate 48,000 Hz or 44,100 Hz.
- Interleaved stereo PCM16 output at 48,000 Hz; mono duplicates channels. 44.1 kHz uses integer-phase linear interpolation, including between final and first frame of loops.
- Normal WAV chunks may be reordered; unknown chunks skipped with padding. RIFF size, chunk lengths, format consistency and sample alignment checked. Duplicate fmt/data, empty/truncated data, invalid lengths rejected. Maximum 512 chunks; no arbitrary decompression. Stable regular input files only (no directory/FIFO/device).
- Music loops at its data boundary. Crossfading replacement and fade-out use 0–10,000 ms durations. An invalid replacement leaves the old playback position and gains unchanged.
- Up to four simultaneous one-shot SFX, independently controlled music/SFX gains 0–100%, saturating output and measured clipping counter.
- Up to two music file handles (current plus retiring) and four SFX; each voice holds 256 PCM input frames plus interpolation state. No whole-song or whole-SFX buffering. A second replacement during an existing crossfade may discard the earlier retiring stream to preserve bounded state.

## Native integration contract

Include `src/audio/mixer.c` and its header in the native target. Create one `PlazaAudioMixer`, play a selected user file with `plazaAudioPlayMusic(m,path,fade_ms)` and queue `plazaAudioRender(m,buffer,frames)` as interleaved stereo PCM16 to the documented audio API. The caller should keep device-ready buffers queued and account for filesystem latency; the portable renderer may do synchronous file reads and seeks during render, so do not call it from an interrupt callback or a latency-critical UI thread. Serialize commands and rendering in one audio owner/worker (not thread-safe). Frames per call at most 4096. Stop/close before application handoff and destroy at shutdown; native device ownership and return cleanup are separate tests.

The caller chooses music/SFX paths from user themes and global configuration and can reload the same path live by calling PlayMusic again. Automatic file-watch notifications, theme catalogs, path fallback resolution, audio-device queue and end-to-end NRO playback are not implemented here.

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
