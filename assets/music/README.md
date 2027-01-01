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
theme/global/legacy music takes precedence. Homebrew Channel local mode is
separate and not bundled. No automatic SD writes or overwrites.

Host measurements: integrated -21.1 LUFS, decoded true peak -11.6 dBFS.
Off-device codec and mixer playback verified; Nintendo Switch 2 speaker output,
subjective sound quality, native performance and actual on-device looping
remain unverified.
