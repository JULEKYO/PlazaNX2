# R58 — independent virtual applications

This is a development candidate, not a fully hardware-validated release.

## Actual implementation

- Plaza Music and Time Capsule are distinct built-in apps. Find them in All
  Applications or search, use the contextual Y action to pin/remove them on
  Home, or assign their features to a customizable toolbar.
- Built-in app identities are typed and persistent, not counterfeit filesystem
  paths or synthetic NRO executables. Ordinary applications and their data
  remain unchanged. Versioned records retain backward reading of earlier
  navigation and toolbar layouts. Opening a built-in does not submit an NRO
  or system launch request.
- Each module opens its own existing native interface and returns to the
  previous launcher context. Module activity is initiated on explicit open.
  Music uses actual local playback; Time Capsule presents its offline sourced
  exhibits. Neither module depends on an external account.
- Built-in icons have original graphical symbols, not missing-art badges;
  the History toolbar icon is a museum symbol. The Home footer shows the
  applicable pin/remove action.
- Default Wii U-inspired virtual folder artwork uses a 3×3 grid of rounded
  colored blocks with a centered name. The alternative classic folder style
  retains its existing contained-artwork preview.

## Evidence

Independent strict host regression: 166 actual recorded launcher scenarios.
Independent real desktop Mesa EGL/GLES: 70 flows, including all six virtual
app routes with real nonflat GPU frames and actual module callbacks. These
are tests of source and renderer behavior, not physical-console performance.

- [Virtual apps and views — actual host rendering](media/r58-virtual-apps-host.jpg)
- [Nine-block folders — Wii U style](media/r58-nineblock-wiiu.png)
- [Nine-block folders across six styles](media/r58-nineblock-six-styles.jpg)

Further modules, user-account integrations, direct new emulator execution,
custom artwork for built-in apps, full virtual-folder and favorites support
for every module, and a multimedia historical archive remain work in progress.
No buttons representing an unavailable backend are introduced as functional.

## Physical test

Preserve the original launcher and saves. Use a separate diagnostic
application. In the All library, test search, both built-ins, Y pin, manual
positioning, toolbar shortcuts, back navigation and persistence after a
restart. Test ordinary NRO visibility, missing cartridge dialog and startup
latency again. Record actual stock-clock timing and any error instead of
inferring device behavior from host screenshots.
