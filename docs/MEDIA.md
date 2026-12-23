# Custom PlazaNX2 media

Copy your own media to the SD card's `/config/plazanx2/` folder. These folders are created on startup (assuming the SD card is writable):

| Folder | File format | Limits |
|---|---|---|
| `wallpapers/` | `.png`, `.jpg` or `.jpeg` | up to 3840×2160 pixels (4096 maximum side), 16 MiB per file |
| `music/` | `.opus` (Ogg Opus) | 64 MiB per file |
| `sfx/` | `.wav` uncompressed PCM, signed 16-bit, 48000 Hz, mono or stereo | 1 second |

Use the media controls to cycle through Default, None and named media. Default uses the legacy files `/config/plazanx2/wallpaper.jpg`, `/config/plazanx2/menu.opus` or `/config/plazanx2/click.wav`. Missing default wallpaper/music are optional. If Default is selected and click.wav is absent, PlazaNX2 synthesizes its own short click at runtime; no prerecorded media is bundled. None disables the category. Music and wallpapers can change without restarting PlazaNX2; click sounds are independent from music volume. Refresh re-reads the folders after adding new files. Selections persist in `/config/plazanx2/media.conf`.

For example, FFmpeg conversion (optional, if available):

```sh
ffmpeg -i my-music.wav -c:a libopus -b:a 96k menu.opus
ffmpeg -i my-click.wav -t 1 -ar 48000 -ac 2 -c:a pcm_s16le click.wav
ffmpeg -i my-background.png -vf 'scale=1920:1080:force_original_aspect_ratio=increase,crop=1920:1080' wallpaper.jpg
```

Up to 64 assets/category are listed, case-sensitive alphabetical order; at most 4096 directory entries per category are inspected. Paths are not arbitrary; selections only reference simple filenames in designated directories. A corrupt file is ignored or rejected by the corresponding decoder. Changing the selection writes preferences; the existing selection is retained if write fails.

Host discovery, preference persistence, malformed settings and PCM parser were tested with AddressSanitizer/UndefinedBehaviorSanitizer (leak detection unavailable in sandbox). Native source was compiled against the Switch 2 libounce SDK. Actual console audio latency/quality and playback remain unverified until hardware testing.
