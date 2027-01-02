# Controller Manager — read-only input observation

This view extends the existing HID status screen using the existing app-owned input
initialization and supported SDK shared-memory reads. The roster displays up to
nine exposed slots, not the console's complete paired-device database. Battery
level is the SDK's coarse 0–4 reading rather than an invented percentage; missing
or ambiguous values remain N/A. No pairing, disconnecting, forgetting, remapping,
Bluetooth scanning, calibration or device configuration is performed. Such
operations remain with the official system controller menu.

Select a slot with up/down, L/R paging or touch, then A or Test selected slot.
The full-screen test shows the current observed button bitfield, SDK sampling
number, and raw stick coordinates beside position plots where available. Generic
SDK style reports synthetic zero sticks and therefore displays N/A. A single
Joy style reports only its own stick; split/handheld sides require reported
connection flags. The sample read does not cause a battery-query burst: only
the selected slot is sampled while the test screen is open. The roster retains
one-second status polling. The launcher input chord Plus+Minus or the on-screen
Exit test returns to roster; other individual button presses do not navigate.
These are raw readings, not calibration, controller identification, latency or
drift diagnosis.

SDK reference: https://github.com/switchbrew/libnx/blob/master/nx/include/switch/services/hid.h
(the existing Switch 2 build uses a compatible SDK fork; physical coverage still
requires native CI and hardware). The existing app exposes the slots it already
configured; absence is not evidence that a controller cannot connect elsewhere.

The host fixture exercises button B and L while in the test screen, confirms
raw signed stick values and verifies the exit chord, no launch/system action,
and existing bounded battery reads. The focused six-layout host paint tests
also exercise missing samples, disconnected devices, split-side and generic
axis availability. A static CPU-raster preview uses explicitly synthetic
readings; it is not a hardware screenshot.

Controller Manager is a separate typed virtual application (stable ID 0x504c0008).
It is visible in All Applications and searchable; it supports the same explicit
Home pin, favorite, folder, and manual placement rules as other virtual apps.
It can be assigned to any style toolbar (action 16). Back restores the caller
view for a virtual route; the existing Diagnostics route still returns to its
category. Pin-only masks 0–63 remain legacy compatible; Controller pin bit 64
uses the ID-keyed v4 format. Toolbar action 16 uses v5; old v1–v4 remain readable.
Actual host recording covers All -> pin -> open -> test -> Back, restart from
Home, toolbar assignment/open, and search -> open -> Back. No system launches.
