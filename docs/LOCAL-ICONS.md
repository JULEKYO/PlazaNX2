# Local title metadata and icons

NRO discovery recognizes the optional ASET header and bounded, non-overlapping
asset sections using the [NRO format](https://switchbrew.org/wiki/NRO0) and
reviewed libounce `nro.h`. It reads only the NACP metadata and embedded icon,
never the RomFS or executable body beyond the required header. No file is
modified. Missing/malformed metadata leaves the filename and monogram fallback.

System title icons come from the already-supported read-only NS control-data
service, for a currently verified system record. There is no artwork scraping
or protected artwork in the repository. Archive artwork without a supported
metadata route remains unavailable.

The decoder vendors [stb_image](https://github.com/nothings/stb/tree/21866938dc8288aec83f31bb02e655a0d3847cd7)
at exact commit 21866938dc8288aec83f31bb02e655a0d3847cd7, MIT alternative
license in `third_party/stb/LICENSE`. The unmodified header SHA-256 is
dfc2aadda6295f67f677587773f25e5bf8c8ad427ed0db7c518525c91e72e020.
Only JPEG/PNG decoding is compiled; input size is capped at 256 KiB and source
dimensions at 1024. The visible-page cache holds at most 24 local 256-pixel
thumbnails and decodes at most one new tile per frame. Images are aspect-fit,
alpha-blended, clipped to their own rounded icon fields and never stretched
over other UI elements. Failed reads leave the original abstract icon.
A rescan clears cached artwork.

Host tests use synthetic flat-color JPEG/PNG files, real NRO ASET bytes,
malformed sections, cache behavior and exact rendered pixel checks, including
the actual native graphics adapter against recording stubs. Native hardware
performance and supported local art coverage still require physical testing.

## Local cover override and title-name match (R39)

A missing NUP metadata icon remains missing: a recognized title name does not
supply publisher artwork or prove the package's platform. The existing local
cover override is deliberately independent of the title catalog. On a PC,
use artwork you are entitled to use and open **Library tools → Information /
custom icon** for the selected entry. Copy a PNG/JPEG (at most 256 KiB and
1024 × 1024 pixels) to `switch/Plaza-NX2/icons/<displayed key>.png` (or `.jpg` /
`.jpeg`) on the SD card, then refresh the library. The displayed key is SHA-256
of the ASCII-case-folded source identity, not the display title; a renamed user
alias does not alter it. Missing or invalid artwork falls back to the original
local metadata icon or generic icon. No source package is modified.

For **The Legend of Zelda: Ocarina of Time**, Nintendo's [official product
page](https://www.nintendo.com/us/store/products/the-legend-of-zelda-ocarina-of-time-switch-2/)
has the publisher's presentation images. The project provides only the source
link, does not redistribute those images, and does not connect the console to
external services. A personal local cover is supplied by the user. Existing
user display aliases remain supported for arbitrary local titles; aliases do
not create verified or advisory platform evidence. The built-in catalog is
extensible through exact reviewed publisher-name records in `library.c`.

For the eligible Ocarina of Time Switch 2 catalog entry, a path-independent
local cover filename is also supported:

`switch/Plaza-NX2/icons/catalog-ocarina-of-time-switch2.jpg`

PNG/JPEG alternatives with the same stem are supported. The ordinary per-path
hashed override takes priority; the catalog cover is only considered for an
exact eligible name match or an agreeing verified title/platform. A verified
conflicting platform, content-only record, arbitrary display alias or unrelated
entry never receives this cover. The filename is stable across SD folder
locations, including `roms/` and valid split NUP paths. The optional file is
not included in the repository or release. Local covers are read before the
persistent embedded-artwork cache and are not written into it. If replacing
or adding a cover while Plaza is running, explicitly refresh the selected icon
or the library so the in-memory ready/failed result is rebuilt.
