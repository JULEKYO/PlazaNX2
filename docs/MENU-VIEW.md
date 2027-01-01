# Six original rewrite menu surfaces — R7

One new C draw-command interface (src/ui/menu_view.c/.h), six separate geometry/navigation/render branches:
- Wii: 4x3 channel badges, central clock area and wide curved dock.
- DS: dual-screen adapted side by side, clock/info display and four lower-display selection panels with wide top/bottom and paired center cards, distinct irregular navigation.
- 3DS: 6x3 recessed multi-row grid, selected-app upper information area and settings panel.
- Wii U: 5x3 rounded tile plaza and distinct wide lower controls.
- Switch: one-row five-item carousel and separate round lower action strip.
- Switch 2: six rounded square applications in one row, light default palette and separate eight-item quick strip.

The code uses only original abstract sample icon graphics. Actual NRO icon extraction and native textures are future integration tasks. Custom colors override independent background, surface (cards), text, accent and muted/secondary slots through validated #RRGGBB input with per-slot reset. These RGB choices affect draw commands now. R7 adds a controller-driven RGB editor state and paint view, five independent slots per style, channel stepping/clamp and per-slot reset. Actual versioned settings store a separate palette for each menu style, with tested primary/backup recovery and exact Switch config directory. Native event/graphics binding remains a separate task. Hit testing transforms screen coordinates through aspect-fit scaling; layout tests cover all six styles, count/page bounds, 720p, 1080p and scaled/letterboxed touch mapping, and draw command clipping. The preview adapter checks exact glyph bounds and rejects any actual text bounding-box overlap, including long selected-name stress cases in each style and custom palette.

To reproduce the host visuals:

    python3 tools/render_menu_preview.py preview

Requires a C compiler and Pillow. It runs the actual C drawing functions and emits a contact sheet, six individually rendered menus and one actual overridden palette. User feedback R6: closer to original console menus and no overlaps. Reference layout study: [Wii operations manual](https://www.nintendo.com/eu/media/downloads/support_1/wii_21/Wii_Channels_Settings_RVK_MAN_UK_NFRP.pdf), [Nintendo DS diagram](https://en-americas-support.nintendo.com/app/answers/detail/a_id/7255/p/50/c/898), [3DS home layouts](https://en-americas-support.nintendo.com/app/answers/detail/a_id/14454/p/50/c/183), [Switch](https://en-americas-support.nintendo.com/app/answers/detail/a_id/22308/), [Switch 2](https://en-americas-support.nintendo.com/app/answers/detail/a_id/68181/). No official artwork is included. These are source-rendered host previews with sample text/icons, not a native Switch 2 screenshot, completed theme editor or FPS claim. Native rendering will consume the same draw commands rather than using image files as menus.
