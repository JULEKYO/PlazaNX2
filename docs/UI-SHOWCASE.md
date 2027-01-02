# Plaza NX2 on Switch 2

Steam Library, Plaza Store and Time Capsule use the same C paint interface as the launcher. Each app has its own layout. The Home icons are assigned to the three built-in entries wherever the launcher already displays them. Existing pinning and folder preferences are preserved.

## Steam Library

Open Steam Library and press X to read the existing desktop companion export. The file on the SD card is `switch/Plaza-NX2/steam-library.tsv`. The library is a local snapshot. Opening a title displays details. It does not launch a game, pair an account, stream or check ownership.

Optional covers live next to the TSV in `steam-covers/<AppID>.jpg`. For Portal 2, the relative path is `switch/Plaza-NX2/steam-covers/620.jpg`. Use a portrait JPEG in 2:3 format, up to 256 KiB and at most 1024 pixels per side. 600 by 900 works within the byte limit. You can also use the optional [desktop copy helper](../extras/steam-companion/collect_covers.py) with your own existing cache.

- Use up and down to jump five positions. Press left or right to move between titles and L or R to page through nine at a time.
- Press Y to search, minus to change title group and A for details. Press B to go back.
- Press X after replacing files. A separate worker loads only the current page. With no valid cover, the tile shows a monogram. No game covers ship with Plaza.

## Plaza Store

Open the Store from Home or All. L and R alternate between the curated catalog and the local HPAK index. Use minus for categories, plus for compatibility, Y for search, ZL and ZR for pages and A for details. Listings describe upstream metadata. Hardware verification is separate. This browser has no live download action.

## Time Capsule

Select a chapter with the D-pad and enter with A. X opens the full archive, plus opens the chronological gallery and B returns. The hardware photograph is decorative. Record sources are available in the gallery with Y.

## Regression checklist

Run `make build-host/test_steam_library_view build-host/test_store_view build-host/test_time_capsule` and execute each resulting binary. For device testing, build the existing graphics target using the project's Switch 2 toolchain. Check short and long titles, missing artwork, rapid page changes, keyboard input, touch and returning to Home. Test both a fresh library and retained pinning. Desktop OpenGL ES and software rendering do not establish device performance.

[Third-party notices](../licenses/PLAZA-SHOWCASE.txt)

## Interface captures

Desktop OpenGL ES output at 1280 × 720 using the Switch 2 paint callbacks and sample Steam metadata. These are development previews. The three Home tile textures below are shown in Steam, Plaza Store and Time Capsule order.

![Home tiles](media/Showcase-HOME.png)

### Steam without local cover files

![Steam Library](media/Showcase-Steam.png)

To copy available artwork from the desktop cache without overwriting existing files, run the following command using your local paths, then copy the generated `steam-covers` folder next to the TSV on the SD card.

```sh
python3 extras/steam-companion/collect_covers.py /path/to/steam-library.tsv /path/to/Steam/appcache/librarycache
```

The helper looks for existing 2:3 JPEGs in an AppID directory or named `<AppID>_library_600x900.jpg`. Wide JPEG headers are copied from the same directory or from `<AppID>_header.jpg` to `steam-covers/<AppID>-wide.jpg`. Use 460 × 215 or 920 × 430 up to 256 KiB. It performs no network requests.

### Plaza Store

![Plaza Store](media/Showcase-Plaza-Store.png)

### Time Capsule

![Time Capsule](media/Showcase-Time-Capsule.png)

## Emulator libraries

Open a system from Emulators. ZL switches between the list and the grid. The 15 reference families have system-specific art, and Master System and Game Gear have additional styles. The shared All, Favorites, Pinned and unidentified lists retain their cross-system layout. These are interfaces for local games. Runtime support still depends on the configured backend.

The screenshot sheet uses synthetic names and the software renderer. Run `make test-console-rooms` to exercise list and grid touch positions in all 17 systems. To capture separate 1280 x 720 RGBA frames, pass an existing output directory to `build-host/test_console_rooms`.

![15 system libraries](media/Showcase-Emulators.jpg)
