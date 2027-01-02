# Theme Studio: local palette presets

Open Theme Studio from the Home toolbar or universal library, then choose the
**Palettes** tab with R or the pointer. The six menu styles each have one
independent local snapshot slot.

- X / **Save current preset** snapshots the applied palette for the active style,
  never the highlighted-but-unapplied preview. It does not change the live appearance.
- Select **Saved palette preset** to see a palette preview. A / **Apply palette**
  persists that palette to the active style, without changing the layout, other
  styles, wallpaper, music or artwork. B leaves the preview without applying it.
- Repeating Save does not overwrite existing files. Missing or corrupt snapshots
  are not applied, repaired or silently recreated. This intentionally supports
  one immutable local snapshot per style rather than an unrestricted importer.

The fixed file names are
`sdmc:/switch/Plaza-NX2/config/plz-palette-preset-{0..5}.v1`
in the application-owned configuration directory. They're bounded, versioned and
checksummed palette records, with a matching stored style and 24-bit RGB values.
No paths, scripts, artwork or music are embedded. A locally copied record must
already satisfy this schema; there is no remote discovery or arbitrary path import.
An existing slot can be archived outside the app manually before making a new
snapshot. The app does not delete or overwrite that slot.

## Verification

The native-recording tests exercise actual launcher routing on all six styles,
including controller save, preview cancel (live appearance remains the dark
palette previously applied), controller apply, touch apply and mouse apply.
Preset bytes and appearance state are checked on disk. The CPU and Mesa tests
use synthetic SD data and host service stubs; Mesa exercises the real GLES
renderer in a host pbuffer. These tests are not physical Nintendo Switch 2
validation, FPS measurements, or filesystem guarantees for every SD card.
