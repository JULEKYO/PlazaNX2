# Theme Studio: local wallpaper inbox

Open Theme Studio, choose Palettes (R), then choose **Y Wallpapers** on the
controller or tap/click its toolbar button. Each of the six menu styles can
independently select a local image, or use the existing default theme wallpaper.

Put your own images in the application-owned folder
`sdmc:/switch/Plaza-NX2/themes/inbox/` (create it if needed):

- `wallpaper-1.png`, `wallpaper-2.png`, `wallpaper-3.png`
- `wallpaper-1.jpg`, `wallpaper-2.jpg`, `wallpaper-3.jpg`

The six fixed inbox names make the picker bounded without enumerating the SD
card. Select a row to request a real local preview in the existing asynchronous
PNG/JPEG decoder. The preview retains image aspect ratio, and refuses a missing,
non-image, oversized, mismatched-extension or corrupt file rather than showing a
different fallback as the chosen image. Use **X Refresh preview** after updating
your files, **A Apply wallpaper** to save the selected row for the active style,
or **B Back** to cancel without applying the preview. The selected row marked
Applied is the saved choice.

Only the small, versioned checksummed selection record in the application's
config directory is written; no image files are moved, copied, replaced or
deleted. Application appearance, music, layouts and saves remain unchanged.
The existing wallpaper worker reloads the applied choice, uses the existing
safe style/global fallback if the chosen file is no longer valid, and
reapplies the saved choice at startup. The explicit Default row removes the
override for this style. There is no remote import or arbitrary path chooser.

The input limit is 8 MiB and 2048 pixels in either dimension. The secure host
inbox reader opens its known directories and final file with no-follow flags;
on Switch the application-owned fixed FAT location has no symlink support.
The background preview worker is created only when requested, not on startup.

## Verification

Real decoder and worker tests cover PNG/JPEG, invalid/mismatched image data,
symlinked directories and files on a host, and no fallback substitutions in
strict preview. Versioned selection tests cover all six style slots, bounds and
backup recovery. The host native-recording and real Mesa GLES tests exercise all
six styles with controller apply, invalid-slot rejection, cancel, touch and mouse
apply, and restart restoring the selection. They check saved bytes and unchanged
user-supplied image bytes. These are host tests, not physical Switch 2 verification.
