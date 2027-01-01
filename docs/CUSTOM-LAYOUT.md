# Custom layout

Open Settings → Layout editor. Toggle the optional original custom geometry,
adjust columns, rows, icon spacing and scale, title size, rounded corners,
selection border and four UI region positions/sizes. Independently adjust the
3DS-inspired grid between supported densities while custom geometry is off.
The selection and page are mapped consistently through the active geometry.

A saves a validated layout to Plaza's own `config/layout.v1`; B cancels. X
loads a local `switch/Plaza-NX2/themes/Custom/layout.cfg` without restarting.
Y resets the draft to defaults. Copy the [example](../examples/Custom/layout.cfg)
to that custom theme folder, then edit the text. Lines starting with # are
comments; `version=1` is required. Omitted values default. Unknown, duplicate,
malformed or out-of-range keys, overlapping regions and unusably small cards
reject the entire candidate. An invalid reload leaves the last good layout
intact. The format is declarative; no scripts are executed.

Geometry coordinates use the 1280×720 logical surface and respect aspect-fit
mapping on other display sizes. Up to 24 visible tiles, bounded icon scale,
explicit reserved title fields and separate status/detail/action fields retain
the no-overlap invariant. A one-row grid provides a carousel; a one-column
grid provides a vertical list. Six stock layouts remain separate. Existing
color settings and virtual library organization are not changed by geometry.

## Local background
Place a JPEG or PNG of at most 8 MiB and 2048 × 2048 pixels in
`switch/Plaza-NX2/themes/Switch2/background.png` (or `background.jpg`,
`background.jpeg`). The theme folder names are Wii, DS, 3DS, WiiU, Switch,
Switch2 and Custom. Custom takes precedence when custom geometry is enabled;
a theme image takes precedence over the shared `switch/Plaza-NX2/background.png`.
Images are aspect-fit, not stretched, and transparencies blend into the palette.
Change style, save the layout, or use Settings → Refresh library to reload.
Missing or invalid images fall back to another valid local image or the palette.
Plaza never overwrites these assets. Use imagery you own or may use.
External font selection, transitions, user icons and more advanced action
configuration remain separate unfinished theme features.
The controller editor, persistence, invalid-layout rejection, density and scaled
touch hit mapping are host-tested; native/device performance still requires
verification.
