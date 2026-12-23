# Plaza custom themes (V4)

Plaza supports independent custom artwork profiles on top of each built-in styled grid. The Classic layout still uses upstream's theme browser (Minus).

1. Copy your own PNG or JPEG artwork into `/config/plazanx2/themes/images/` on the SD card. This is a shared image library. Use Refresh themes after adding images.
2. Open **L – Appearance** and scroll to **New custom theme**. Enter a unique name with the on-screen keyboard.
3. Scroll to the art slots and press Left/Right or A to select a named image. Each choice is saved to the current profile, instantly visible on returning to the grid. The default option returns to packaged artwork, then built-in art.
4. Switch between your saved profiles under **Custom theme**. Built-in restores the original art immediately; no reboot or PC is required. Layout, audio and appearance preferences remain independent.

### Ready-made community themes

[Download Community Theme Pack 1](../theme-packs/PlazaNX2-Community-Themes-v1.zip) (six profiles). Extract to the SD root, then choose Refresh themes and Custom theme in Appearance. This installs only independent artwork directories; it does not replace the launcher or any existing preferences. See [the preview and suggested color settings](../theme-packs/README.md).

### Shareable theme package

Create a directory such as `/config/plazanx2/themes/My Theme/`. For a self-contained pack, put any of the listed files inside with PNG or JPG extension. Missing or invalid images fall back to built-in art, so you only need files you want to change.

| Slot | Filename stem | Recommended source |
|---|---|---|
| Background | background | 1920x1080 or 3840x2160 |
| Folder | folder | transparent square PNG, 512x512 |
| Empty space | empty | transparent square PNG, 512x512 |
| Tile | tile | 512x512 |
| Selected tile | selected | 512x512 |
| Settings | settings | transparent square PNG, 256x256+ |
| Library | library | transparent square PNG |
| Create folder | new-folder | transparent square PNG |
| Reveal hidden | reveal | transparent square PNG |
| Hide / show | hide | transparent square PNG |

Background and tile art is cropped to cover, preserving aspect ratio; icons fit inside their box. PNG transparency is supported. Image library references override files directly in the profile. To distribute a profile independently, use the self-contained files above instead of references to the shared library.

Size limits: 16 MiB per compressed PNG/JPEG, background at most 4096 per side and 3840x2160 total pixels; action icons at most 512x512, other images at most 1024x1024. Theme/profile names are restricted to ordinary path-safe names. Up to 128 profiles and 128 image entries are listed. Corrupt or oversized art is ignored. No system data, root hbmenu or exploit files are modified. Use only artwork you have permission to share.

## Default vector symbols

Action symbols from [Lucide v0.468.0](https://github.com/lucide-icons/lucide/tree/0.468.0/icons), distributed under [ISC/MIT](../switch2/third_party/lucide/LICENSE). Original SVGs are included unchanged; embedded versions use white stroke to allow accent-color tinting.
