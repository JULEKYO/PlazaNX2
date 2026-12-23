# Community Theme Pack 1

![Artwork preview (illustrative, not a hardware screenshot)](PlazaNX2-Theme-Pack-preview.jpg)

[**Download the complete ZIP**](PlazaNX2-Community-Themes-v1.zip) — 428 KiB, 6 profiles, 24 images. Works with PlazaNX2 0.4.0 (V4) and later; physical hardware test pending.

Extract this ZIP to the root of your Switch 2 SD card. It contains only
config/plazanx2/themes/ profiles and documentation. No NRO file, loader,
firmware, system or account files are included or changed.
If you already have profiles of the same name, do not overwrite yours
unless you intend to replace them. You can rename the incoming folder.
Launch PlazaNX2 normally. Press L (Appearance), choose Refresh themes,
then use Left/Right on Custom theme to select a profile.
Use Styled grid. Suggested Color mode: Light for Catppuccin Latte;
Dark for the other five. You can use any of Plaza's five menu styles.
Switch back to Built-in at any time.


## Profiles

Catppuccin Mocha — lavender and teal orbital lines.
Catppuccin Latte — soft, bright waves, lavender and teal.
Dracula — violet eclipse and magenta horizon.
Nord — arctic blue mountain silhouette.
Tokyo Night — midnight city silhouette and blue highlights.
Rose Pine — muted rose and cool pine landscape.

Each profile supplies a Full HD wallpaper, rounded tile art,
selection art and transparent folder icon. Remaining slots keep
PlazaNX2's built-in defaults.


## Credits

These are unofficial PlazaNX2 adaptations using the public palettes,
with original procedural geometric artwork (no copied system assets).
Catppuccin: https://github.com/catppuccin/palette (MIT).
Dracula: https://github.com/dracula/dracula-theme (MIT).
Nord: https://github.com/nordtheme/nord (MIT).
Tokyo Night: https://github.com/folke/tokyonight.nvim (Apache 2.0;
theme color export carries an MIT notice). 
Rose Pine: https://rosepinetheme.com/palette and
https://github.com/rose-pine/rose-pine-theme (MIT).
Original notices in licenses/. No rights to upstream logos implied.


## Rebuild and verify

`python theme-packs/build_theme_pack.py out` (Python with Pillow and numpy). Package `out/config`, the license notices and installation guide as a ZIP. The supplied pack was verified with the V4 theme loader in a temporary directory on Linux; the UI preview is a mock composition, not a hardware screenshot.
