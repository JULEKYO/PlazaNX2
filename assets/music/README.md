Quiet Orbit — Plaza-NX2 original dashboard ambience
====================================================

Entirely original procedural composition and PCM synthesis, created for
Plaza-NX2 with no third-party musical material, recordings, samples, named
soundtrack reference, downloaded audio or music generator. 40 seconds at
48,000 stereo PCM frames/second, mixed with circular overlap tails and short
declick at the loop boundary. The original source is
tools/synthesize_quiet_orbit.py; it requires Python 3, NumPy and FFmpeg with
libopus to regenerate. The PCM synthesis is deterministic; encoder versions
may change resulting compressed bytes.

Original generated composition, recording, and synthesis source are supplied
for this project's use and redistribution under the project's existing ISC
terms (see LICENSE.md); no third-party music license is asserted.

Install optionally from diagnostic archive's optional/builtin/quiet-orbit.opus
to switch/Plaza-NX2/builtin/quiet-orbit.opus only if no existing file. Normal
theme/global/legacy music takes precedence. The Homebrew Channel local mode remains separate: no Homebrew Channel
soundtrack is bundled. No automatic SD writes or overwrites.

Host measurements: integrated -21.1 LUFS, decoded true peak -11.6 dBFS.
Off-device codec and mixer playback verified; Nintendo Switch 2 speaker output,
subjective sound quality, native performance and actual on-device looping
remain unverified.


Cloud Lantern — independent original airy electronic ambience
=============================================================

Cloud Lantern uses entirely new harmonies, sparse independently composed
particles, synthesized overtones and circular stereo tails. No external
soundtrack, song, samples, named melody, recording, or source audio was used.
This is not the Homebrew Channel soundtrack or a reconstruction of it.
The optional Homebrew-style mode first checks user-provided local audio
(homebrew-channel.wav, .opus, .mp3, .flac or .ogg, including legacy paths).
Only when none exists, the separate reserved builtin/cloud-lantern.mp3 is
used. Corrupt/inaccessible custom candidates report their error. Default mode
continues using Quiet Orbit and never selects Cloud Lantern.

32 seconds, 48 kHz stereo deterministic PCM, encoded to MP3 for compact
distribution and bounded native codec playback. Regenerate with
tools/synthesize_cloud_lantern.py (Python 3, NumPy, FFmpeg with libmp3lame).
The score, synthesis source and recording are supplied under the existing
project ISC terms (LICENSE.md). Native speaker output remains unverified.

Host measurements: integrated -21.7 LUFS, decoded true peak -12.6 dBFS.
The production host MP3 mixer rendered 3,276,081 nonzero frames through
two loop wraps, maximum adjacent sample delta 424, zero stream errors.
Strict and ASan/UBSan tests passed; the default and custom-file priority
were checked independently.
