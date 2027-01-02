# Original Plaza icon artwork

The 16-symbol transparent atlas was generated for Plaza-NX2 on 2 January 2027
as original graphical material, without existing console logos or reference
music. Source SHA-256:
c9a2ac38f3950ce4ed51371c2c1dc534cdf8001379627b9be08e0b7d0ea1f2ac.

Twelve reviewed icons are used as small 96x96 immutable RGBA assets. The
source atlas is not decoded at startup. The conversion script is
tools/generate_polished_art.py; generated arrays are under src/ui/polished_art.
The existing monochrome fallback is retained for disabled states and
accessibility accents. Original user artwork and status badges are unaffected.
No claim of historical footage or archival images is attached to these assets.

## Console-family category art (R61)

This second original generated atlas contains fifteen family-inspired device
illustrations and a generic library emblem. It contains no commercial logos,
game art, ROMs, firmware, or music. The images are visual identifiers only:
they do not prove any emulator runtime is present or functional.

Source: plaza-console-icons-original.png. The conversion script
tools/generate_console_art.py crops the reviewed transparent cells to
immutable 96x96 RGBA assets under src/ui/console_art; unknown categories and
accessibility states retain the original generic fallback. The category
resources are not decoded at launcher startup.
