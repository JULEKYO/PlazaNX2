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
