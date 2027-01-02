# Plaza Music — optional standalone foreground NRO

An ordinary independent homebrew application, not a sysmodule, overlay,
loader replacement or emulation backend. Build with the **official Switch 2
libounce SDK** and its Opus portlibs:

```sh
make -f Makefile.music-player
```

The result is `build/switch2-music/Plaza-Music.nro`. Keep it at
`switch/Plaza-Music/Plaza-Music.nro` on the SD card. Do not rename or replace
the launcher or root hbmenu. Distribute the existing project ISC license,
third-party stb and dr_libs notices and relevant codec licenses alongside.

The separate entry point draws the genuine local-player raster screen and
reuses the established native audio output, catalog and playlist workers.
It supports WAV, Opus, MP3, native FLAC and Ogg Vorbis under the same bounded
codec restrictions. A/Pause/Resume, Next/Previous, +/-10 second seek,
Repeat, Shuffle, Stop, 5% volume changes, source selection, refresh,
playlist addition/removal and reorder are real existing transport actions.

D-pad or stick: select row, Right to controls, Up from first control to
switch source, left from leftmost controls returns to list. A opens or
activates; L/R page. B or Plus exits and stops playback; no playback is
promised while another title runs. This foreground build is controller-first;
touch/mouse gestures and GPU acceleration are not included. Session volume
is independent; it does not write launcher audio preferences or play
default theme music. Shared **My Playlist** uses the existing Plaza
app-owned configuration file; playlist changes are only explicit user
actions. Stop a track first to edit the playlist. No app deletion, save
migration, runtime modification, network or system writes.

Tracks are scanned only under the existing bounded `Music/` and
`switch/Plaza-NX2/music/` roots on an asynchronous worker. Playback and
decoding use the same bounded output queues. Selected or playing MP3/FLAC
embedded cover is read and downsampled on a dedicated worker with generation
cancellation; the screen shows a generic icon if no supported cover exists.
Exiting frees cover and joins workers before closing the display.

Host binding recording:
```sh
python3 tests/test_standalone_music.py
PLZ_HOST_SANITIZE=1 python3 tests/test_standalone_music.py
```
For linked Opus, use the existing test environment flags
`PLZ_TEST_OPUS_CFLAGS` and `PLZ_TEST_OPUS_LIBS`. FFmpeg generates only a
synthetic diagnostic sine and an independently generated solid cover.
The actual standalone entry point exercises real raster drawing and local
transport through recording doubles: cover pixels, PCM, pause, resume,
seek, volume, stop, explicit playlist write and teardown; media and
sentinel save/root files remain unchanged. Other codec functionality is
covered by the shared codec tests. This is a host recording, not native
ARM execution, physical console playback, frame-rate or thermal certification.
