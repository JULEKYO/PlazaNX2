# Six original rewrite menu surfaces — R5

One new C draw-command interface (src/ui/menu_view.c/.h), six separate geometry/navigation/render branches:
- Wii: 4x3 channel banners, wide bottom curved dock.
- DS: upper detail screen, lower 6x2 selection area, row-clamped directional navigation, square LCD-like cards.
- 3DS: 6x3 recessed multi-row grid and separate upper action strip.
- Wii U: 5x3 rounded tile plaza and distinct wide lower controls.
- Switch: one-row five-item carousel and separate round lower action strip.
- Switch 2: 4x2 modern cards plus large right-side preview and quick panel.

The code uses only original abstract sample icon graphics. Actual NRO icon extraction and native textures are future integration tasks. Custom colors override independent background, surface (cards), text, accent and muted/secondary slots through validated #RRGGBB input with per-slot reset. These RGB choices affect draw commands now. The in-game color editor and persistence are not yet implemented. Hit testing transforms screen coordinates through aspect-fit scaling; layout tests cover all six styles, count/page bounds, input position and draw command clipping.

To reproduce the host visuals:

    python3 tools/render_menu_preview.py preview

Requires a C compiler and Pillow. It runs the actual C drawing functions and emits a contact sheet, six individually rendered menus and one actual overridden palette. These are source-rendered host previews with sample text/icons, not a native Switch 2 screenshot, completed theme editor or FPS claim. Native rendering will consume the same draw commands rather than using image files as menus.
