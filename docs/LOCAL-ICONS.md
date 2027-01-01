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
