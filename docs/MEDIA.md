# Custom PlazaNX2 media

Copy your own media to the SD card's `/config/plazanx2/` folder. These folders are created on startup (assuming the SD card is writable):

| Folder | File format | Limits |
|---|---|---|
| `wallpapers/` | `.png`, `.jpg` or `.jpeg` | up to 3840×2160 pixels (4096 maximum side), 16 MiB per file |
| `music/` | `.opus` (Ogg Opus) or uncompressed signed 16-bit PCM `.wav`, 48 kHz mono/stereo | 64 MiB per file |
| `sfx/` | `.wav` uncompressed PCM, signed 16-bit, 48000 Hz, mono or stereo | 1 second |

Use the media controls to cycle through Default, None and named media. Default wallpaper and click use the existing `/config/plazanx2/wallpaper.jpg` and `/config/plazanx2/click.wav`. Default music checks `/switch/Plaza-NX2/music.wav`, then `/config/plazanx2/music.wav`, then the legacy `/config/plazanx2/menu.opus`. WAV is streamed in bounded blocks; mono is duplicated to stereo and the data chunk loops without loading a whole track. A malformed default WAV can fall back to the existing valid Opus file. Missing default wallpaper/music are optional. If Default is selected and click.wav is absent, PlazaNX2 synthesizes its own short click at runtime; no prerecorded media is bundled. None disables the category. Music and wallpapers can change without restarting PlazaNX2; click sounds are independent from music volume. Refresh re-reads the folders after adding new files. Selections persist in `/config/plazanx2/media.conf`.

For user-owned or otherwise authorized music, you can name files `Wii U.wav` and `Homebrew Channel.wav` in the `music/` folder to select them by name. Plaza does not obtain or bundle those recordings. The global and named files use the existing live refresh controls; independent per-theme music overrides, per-event SFX volume and fade transitions are not yet implemented.

For example, FFmpeg conversion (optional, if available):

```sh
ffmpeg -i my-music.wav -ar 48000 -ac 2 -c:a pcm_s16le music.wav
ffmpeg -i my-music.wav -c:a libopus -b:a 96k menu.opus
ffmpeg -i my-click.wav -t 1 -ar 48000 -ac 2 -c:a pcm_s16le click.wav
ffmpeg -i my-background.png -vf 'scale=1920:1080:force_original_aspect_ratio=increase,crop=1920:1080' wallpaper.jpg
```

Up to 64 assets/category are listed, case-sensitive alphabetical order; at most 4096 directory entries per category are inspected. Paths are not arbitrary; selections only reference simple filenames in designated directories. A corrupt file is ignored or rejected by the corresponding decoder. Changing the selection writes preferences; the existing selection is retained if write fails.

Host discovery, preference persistence, malformed settings and PCM parser were tested with AddressSanitizer/UndefinedBehaviorSanitizer (leak detection unavailable in sandbox). Native source was compiled against the Switch 2 libounce SDK. Actual console audio latency/quality and playback remain unverified until hardware testing.

The new WAV stream and choice logic passed host compilation with strict warnings and sample-level looping/truncation tests. No new native Switch 2 compilation or actual audio playback is claimed for this change.
