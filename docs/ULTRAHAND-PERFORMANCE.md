# Ultrahand performance coverage proof (Switch 2 / Ounce)

The existing `Plaza-NX2-Status` requests the genuine upstream sensor widget. There is deliberately no duplicate Performance addon or invented native telemetry.

## Genuine existing readings

With Ultrahand **v2.7.2**, open Ultrahand Settings, locate the UI Settings section and choose Widget. If desired, manually enable SoC Temperature, PCB Temperature and Battery (Clock is optional). These global settings belong to Ultrahand, not Plaza. Return to Packages, then open the already installed Plaza-NX2 Status. The package header `;show_widget=true` requests the built-in widget, respecting existing visibility choices. No package command is required. If a widget is hidden or the underlying sensor is unavailable, no independent numeric reading will be shown.

Source inspection of pinned Ultrahand v2.7.2 commit `7e210b341fa88113b72f13c02e510a27ac3dbf43`, and its libultrahand submodule `be1bd1f242dea60c3f37d4f54660f17b583782f8`, confirms:

- `source/main.cpp`: `packageHeader.show_widget == TRUE_STR` sets `rootFrame->m_showWidget`; per-widget hide flags are respected, default hidden for thermal and battery.
- `libtesla/include/tesla.hpp`: the widget checks thermal sensors and battery approximately once per second; its battery backend caches successful readings for 3 seconds. It omits nonpositive temperatures and battery charge in rendering; missing values are not new independent metrics.
- `libultra/source/tsl_utils.cpp`: on Switch 2, upstream SoC-labelled temperature uses `TsDeviceCode_LocationExternal`, PCB-labelled temperature uses `TsDeviceCode_LocationInternal`, and battery uses `psmGetBatteryChargePercentage` with charger state. These are upstream labels; do not rename either to CPU/GPU die temperature. Widget output depends on actual sensor availability.
- `source/utils.hpp`: `kGeneralKeys` contains 24 implemented simple placeholders, **none for CPU/GPU load or active frequencies, FPS, uptime, temperature, or battery charge**. The glyph/status widget is not accessible to UltraScript as numeric placeholders. The local timestamp is explicitly wall-clock time, not uptime.
- `ram_size_gb` returns `8` or `4` even on Switch 2 in this pinned source; omit. RAM vendor/model are inferred from the highest offered EMC clock, not a sensor or actual active clock. The diagnostic package labels vendor as inferred, and unresolved vendor stays N/A/Not available. No RAM capacity or current frequency is guessed.

## Limitations

CPU/GPU load, CPU/GPU/RAM active clock, uptime, RAM usage and game FPS aren't exposed to this package's supported placeholders. A separate verified Switch 2 native overlay with documented read-only hardware counter, clock, memory and frame-timing APIs would be needed. No invented IPC calls or external game reading/calculation. Plaza's in-app diagnostics are separate and do not run inside other titles.

## Source references

- [Official release v2.7.2](https://github.com/ppkantorski/Ultrahand-Overlay/releases/tag/v2.7.2)
- [Package reference](https://github.com/ppkantorski/Ultrahand-Overlay/wiki/Package-Reference): header, `table`, `polling`, translations.
- [Command reference](https://github.com/ppkantorski/Ultrahand-Overlay/wiki/Command-Reference): simple placeholders, timestamp and null fallback.
- [Pinned app source](https://github.com/ppkantorski/Ultrahand-Overlay/blob/7e210b341fa88113b72f13c02e510a27ac3dbf43/source/main.cpp), [pinned resolver](https://github.com/ppkantorski/Ultrahand-Overlay/blob/7e210b341fa88113b72f13c02e510a27ac3dbf43/source/utils.hpp).
- [Pinned widget drawing](https://github.com/ppkantorski/libultrahand/blob/be1bd1f242dea60c3f37d4f54660f17b583782f8/libtesla/include/tesla.hpp), [pinned sensor implementation](https://github.com/ppkantorski/libultrahand/blob/be1bd1f242dea60c3f37d4f54660f17b583782f8/libultra/source/tsl_utils.cpp).

Source review verified the exact pinned resolver keys, widget flags and sensor code. No hardware/device execution or actual UltraScript evaluator execution was performed. Upstream code is inspected, not bundled.
