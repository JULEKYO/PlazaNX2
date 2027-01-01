# PLAZA-NX2 — Ultimate Custom Nintendo Switch 2 Launcher

## MAIN OBJECTIVE

Develop a complete, functional, highly customizable alternative homebrew launcher for Nintendo Switch 2 called **Plaza-NX2**.

Plaza-NX2 must replace HBMenu and evolve beyond a traditional homebrew browser into a complete alternative console menu.

It must combine homebrew applications, compatible NUP games, virtual folders, favourites, custom layouts, music, sound effects, system information and an in-game overlay into one unified experience.

This is a real software development project. Do not create only mockups, screenshots, concept art or placeholder functionality.

## 1. Core launcher

- Replace the existing HBMenu.
- Do not replace the underlying Homebrew Loader.
- Maintain compatibility with the existing Switch 2 homebrew environment.
- Support standard NRO applications.
- Support compatible NUP games through nx2brerun.
- Preserve existing HBMenu favourites and compatible settings.
- Support handheld and docked modes.
- Support controllers and touchscreen navigation.
- Target stable 60 FPS menu rendering.
- Provide fast startup times.
- Allow users to restore the original HBMenu.
- Prevent crashes, freezes and black screens when launching or exiting applications.
- Properly manage application lifecycle and resource cleanup.

Inspect the previous Plaza-NX2 implementation and resolve existing stability problems before expanding functionality.

## 2. Six completely distinct console menu styles

Implement six independently designed menu styles inspired by Nintendo console generations.

**Every style must have a distinct layout, navigation system, animations, folder presentation, application selection behaviour and visual identity.**

Do not implement six recolored versions of the same interface.

### Wii Style

- Classic animated channel grid.
- Multiple channel pages.
- Channel preview animations.
- Wii-inspired pointer and cursor.
- Large channel launch preview.
- Smooth zoom transitions.
- Wii-inspired settings interface.
- Custom channel backgrounds.
- Optional channel-style application banners.

### Nintendo DS Style

- Dual-screen-inspired interface adapted to the Switch 2 display.
- Separate application selection and information areas.
- Retro pixel-style interface.
- DS-inspired navigation and transitions.
- Crisp pixel rendering.
- Optional classic startup animation.
- Distinct retro settings interface.

### Nintendo 3DS Style

- Adjustable application icon grid.
- Multiple icon sizes.
- Smooth horizontal scrolling.
- Animated application selection.
- 3DS-inspired virtual folders.
- Animated folder opening and closing.
- Application rearrangement.
- Separate application information area.
- Custom backgrounds.
- Optional animated application previews.
- Adjustable grid density.

### Wii U Style

- Large rounded application tiles.
- Multiple menu pages.
- Wii U-inspired virtual folders.
- Smooth zoom-in and zoom-out transitions.
- Clean and bright visual identity.
- Optional plaza-style application overview.
- Large application preview panels.
- Touchscreen-friendly navigation.

### Nintendo Switch Style

- Horizontal application carousel.
- Large application icons.
- Minimalist interface.
- Bottom quick-access menu.
- Smooth selection animations.
- Light and dark themes.
- All Applications view.
- Switch-inspired system information bar.

### Nintendo Switch 2 Style

- Modern high-resolution interface.
- Fluid animations.
- Modern rounded UI elements.
- Improved application organization.
- Customizable quick-access panel.
- High-quality application icons.
- Native-looking system information display.
- Modern folder presentation.
- Smooth transitions.
- High-resolution assets without unnecessary pixelation.

All six styles must be selectable directly from settings.

Switching styles must not require restarting Plaza-NX2.

Use original or appropriately licensed assets. Allow users to supply their own visual and audio assets.

## 3. Custom layout and theme engine

Create a modular theme and layout engine that allows users to create completely custom interfaces without recompiling Plaza-NX2.

Support customization of:

- Background images.
- Background colors.
- Application icon size.
- Grid dimensions.
- Icon spacing.
- Horizontal and vertical layouts.
- Application carousels.
- Fonts.
- Text size.
- Colors.
- Selection borders.
- Folder icons.
- Folder colors.
- Status bar position.
- UI element positions.
- Animations.
- Animation speed.
- Transparency.
- Rounded corners.
- Application previews.
- Custom buttons.
- Background music.
- Sound effects.

Use a documented JSON-based layout format or another suitable declarative format.

Provide a built-in layout editor for basic customization, including icon size, spacing, grid dimensions and element positioning.

Advanced users must be able to create entirely new layouts through configuration files.

Support live theme reloading without restarting Plaza-NX2.

Missing, invalid or corrupted theme assets must fall back to default assets instead of crashing the launcher.

## 4. Directory structure

Use a clean and organized directory structure similar to:

```text
sdmc:/switch/Plaza-NX2/
├── config/
│   ├── settings.json
│   ├── folders.json
│   └── library.json
├── music.wav
├── sfx/
│   ├── select.wav
│   ├── confirm.wav
│   ├── back.wav
│   ├── folder_open.wav
│   └── folder_close.wav
├── themes/
│   ├── Wii/
│   ├── DS/
│   ├── 3DS/
│   ├── WiiU/
│   ├── Switch/
│   ├── Switch2/
│   └── Custom/
│       ├── layout.json
│       ├── background.png
│       ├── music.wav
│       ├── icons/
│       ├── fonts/
│       └── sfx/
├── cache/
│   ├── icons/
│   └── metadata/
├── backups/
└── logs/
```

This structure is a suggestion. Adapt it to the actual HBMenu and Switch 2 homebrew environment where necessary.

Game files must NOT be restricted to a dedicated Plaza-NX2 directory.

## 5. Custom background music

Users must be able to place a WAV file named `music.wav` inside the main Plaza-NX2 directory and have it automatically play as background music.

Individual themes may override the global background music with their own WAV files.

Implement:

- WAV playback.
- Seamless looping.
- Music streaming.
- Music volume control.
- Music enable/disable option.
- Per-theme music.
- Global music fallback.
- Smooth fade-in and fade-out.
- Automatic audio cleanup before launching applications or games.
- Automatic music restoration when returning to Plaza-NX2.
- Live music replacement without restarting the launcher.
- Graceful handling of unsupported or corrupted audio files.

Do not unnecessarily load large music files entirely into RAM.

## 6. Custom sound effects

Support user-provided WAV sound effects.

Include:

- Application selection sound.
- Confirmation sound.
- Back sound.
- Folder opening sound.
- Folder closing sound.
- Page switching sound.
- Application launching sound.
- Error sound.
- Optional startup sound.

Allow independent music and SFX volume adjustment.

Support global and per-theme sound effects.

Changes must apply without restarting Plaza-NX2.

## 7. Virtual folders and application organization

Implement a complete virtual folder system inspired by Nintendo 3DS and Wii U.

Users must be able to:

- Create folders.
- Rename folders.
- Delete folders.
- Move applications into folders.
- Move games into folders.
- Move entries between folders.
- Remove entries from folders.
- Rearrange applications.
- Rearrange games.
- Rearrange folders.
- Change folder icons.
- Change folder colors.
- Hide individual applications and games.
- Hide automatically generated folders.
- Disable automatic folder generation entirely.
- Show hidden entries through settings.
- Sort entries alphabetically.
- Sort entries manually.
- Sort entries by category.
- Sort entries by recently used.
- Sort favourites first.

Provide two folder presentation modes:

- Nintendo 3DS-style folders.
- Wii U-style folders.

Allow users to choose their preferred folder style independently of the active menu theme.

Folders must be virtual by default.

Moving an application or game into a folder must not physically move its files on the microSD card.

Deleting a virtual folder must not delete its contents from the microSD card.

Folder configuration must persist across restarts and theme changes.

## 8. Favourites

Preserve the existing HBMenu favourites system wherever compatible.

Implement:

- Add and remove favourites.
- Favourite indicators on application icons.
- Favourite indicators on game icons.
- Dedicated favourites view.
- Optional favourites-first sorting.
- Persistent favourites.
- Favourites inside virtual folders.
- Import existing HBMenu favourite markers.
- Compatibility with existing favourite metadata.

Changing themes, moving entries into folders or refreshing the library must not remove favourites.

Do not unnecessarily create an incompatible replacement for the existing HBMenu favourites system.

## 9. Full microSD game discovery

Implement a recursive game scanner that searches the entire microSD card, starting from:

`sdmc:/`

The primary target format is **`.nup`**.

Do not require users to place NUP games inside a specific directory.

Users should be able to copy a supported NUP game anywhere onto their microSD card and have Plaza-NX2 automatically discover it.

Implement:

- Recursive scanning of all accessible directories.
- Automatic NUP file discovery.
- Case-insensitive file extension matching.
- Game format validation.
- Game title extraction where supported.
- Game icon extraction where supported.
- Game metadata extraction.
- Title ID and version information where available.
- Duplicate detection.
- Metadata caching.
- Incremental scanning.
- Automatic scanning at startup.
- Automatic library refresh when supported.
- Manual full library rescan.
- Background scanning.
- Scan progress indicators.
- Number of discovered games.
- Configurable excluded directories.
- Safe handling of inaccessible or corrupted files.
- Clear compatibility indicators.

Other game formats may be supported only if the actual nx2brerun implementation supports them.

Do not assume compatibility with NSP, XCI, NSZ or XCZ without verification.

Do not automatically install, move, modify or delete discovered game files.

Scanning must not freeze the menu or significantly increase startup times.

## 10. Unified application and game library

Display homebrew applications and supported NUP games within the same launcher.

Include library views:

- All Applications.
- Homebrew.
- Games.
- Favourites.
- Recently Played.
- Folders.
- Hidden Applications.

NUP games must behave like normal application entries.

Users must be able to:

- Select them.
- Launch them.
- Move them into virtual folders.
- Add them to favourites.
- Hide them.
- Rearrange them.
- View game information.
- Assign custom icons.
- Assign custom display names.

The launcher should visually distinguish homebrew applications from games without making the interface cluttered.

## 11. Native nx2brerun integration

Use **nx2brerun** as the game-launching backend wherever its actual implementation permits.

Plaza-NX2 should act as the frontend.

The user should not need to manually open nx2brerun before launching every game.

Before implementation:

- Inspect the actual nx2brerun repository.
- Verify the correct project name and supported versions.
- Inspect its launch interface.
- Verify the NUP format specification.
- Determine supported game formats.
- Determine supported execution modes.
- Investigate argument passing.
- Investigate application lifecycle management.
- Investigate game exit and return mechanisms.
- Verify hardware and firmware compatibility.

Implement where supported:

- Direct NUP launching from Plaza-NX2.
- Automatic backend invocation.
- Game metadata integration.
- Game launch progress.
- Proper error messages.
- Return to Plaza-NX2 after closing a game.
- Recently Played tracking.
- Compatibility checking.

Support legitimately owned and authorized game content.

Do not implement fake launch functionality, DRM bypasses, signature bypasses or unsupported system calls.

If a feature is not technically possible in the current environment, clearly document the limitation and implement the closest genuinely supported alternative.

## 12. In-game overlay

Implement an in-game overlay activated by pressing:

**PLUS (+) and MINUS (-) simultaneously.**

The overlay must work during compatible games wherever the runtime environment permits it.

Include:

- Resume Game.
- Exit Game.
- Return to Plaza-NX2.
- FPS Counter toggle.
- Current FPS.
- Battery percentage.
- Charging status.
- Current time.
- CPU usage, where accessible.
- GPU usage, where accessible.
- RAM usage, where accessible.
- Temperature information, where accessible.
- Overlay settings.

The overlay should have a modern, minimal appearance.

Allow customization of:

- Overlay transparency.
- Overlay position.
- Overlay scale.
- Overlay colors.
- FPS counter position.
- FPS counter size.
- FPS counter color.
- Performance information visibility.

The FPS counter must optionally remain visible after closing the overlay.

Implement proper button combination detection so pressing PLUS or MINUS individually does not accidentally open the overlay.

Investigate whether a separate sysmodule, nx2brerun integration or another supported runtime mechanism is required.

Do not assume the Plaza-NX2 NRO can continue running in the background while a game is active.

Do not fabricate performance measurements.

## 13. Game exit and return

When selecting Exit Game in the overlay:

- Use a supported game termination mechanism.
- Avoid corrupting game save data.
- Display a confirmation dialog.
- Properly release game resources.
- Return to Plaza-NX2 where supported.
- Restore the previous menu style.
- Restore the previous folder.
- Restore the previous selected application.
- Restore background music.
- Preserve favourites and settings.

Avoid unnecessary console restarts.

If returning directly to Plaza-NX2 is not supported, provide a documented alternative.

## 14. System information

Display accurate system information directly in the launcher.

### Status bar

- Current battery percentage.
- Battery icon.
- Charging status.
- Current local time.
- Optional date.
- Optional microSD free-space indicator.

### Storage information

Display internal console storage and microSD storage separately.

For both storage devices, show:

- Total capacity.
- Used capacity.
- Free capacity.
- Percentage used.
- Visual storage usage bar.

Use correct storage units.

Internal storage information must be obtained through supported read-only system interfaces.

### Additional system information

Where accessible, display:

- System firmware version.
- Plaza-NX2 version.
- Available memory.
- CPU information.
- GPU information.
- Temperature information.
- Current display mode.
- Handheld or docked status.

If information is unavailable, display N/A instead of invented values.

## 15. Settings menu

Create a polished and fully functional settings interface.

Include the following categories:

- Appearance.
- Menu Style.
- Themes.
- Custom Layout.
- Animations.
- Audio.
- Sound Effects.
- Applications.
- Games.
- Game Discovery.
- Folders.
- Favourites.
- Controls.
- Overlay.
- FPS Counter.
- Performance.
- Storage.
- System Information.
- Recovery.
- About.

Settings must persist across restarts.

Allow resetting individual categories and restoring all default settings.

## 16. Controls

Suggested default controls:

- A: Open or confirm.
- B: Back.
- X: Add or remove favourite.
- Y: Application context menu.
- L/R: Change page.
- ZL/ZR: Change library category.
- PLUS: Settings.
- MINUS: Folder management.
- PLUS + MINUS: In-game overlay.
- D-pad: Navigation.
- Analog stick: Navigation.
- Touchscreen: Selection, scrolling and rearrangement.

Support controller navigation throughout the entire interface.

No essential feature should require touchscreen input.

Allow control customization where possible.

## 17. Application context menu

Pressing Y or using the touchscreen context menu should provide options such as:

- Launch.
- Add to Favourites.
- Remove from Favourites.
- Move to Folder.
- Remove from Folder.
- Change Icon.
- Rename Display Entry.
- Hide.
- View Information.
- Refresh Metadata.
- Open Containing Directory, where appropriate.

Do not physically rename or move application files when changing their display name or virtual folder.

## 18. Visual quality

The launcher must feel like a professionally designed console interface.

Prioritize:

- High-resolution icons.
- Sharp text.
- Proper font rendering.
- Smooth animations.
- Consistent spacing.
- Correct grid alignment.
- Proper aspect ratios.
- No unintended pixelation.
- No stretched icons.
- No overlapping UI elements.
- Responsive layouts.
- Smooth scrolling.
- High-quality selection animations.
- Consistent controller navigation.
- Distinct visual identities for all six menu styles.

Use appropriate texture filtering.

Pixel-art assets should remain crisp, while high-resolution assets should remain smooth.

Do not make the entire interface look like a developer tool or debug menu.

## 19. Performance and stability

Prioritize actual Switch 2 hardware compatibility.

Implement:

- Asynchronous icon loading.
- Texture caching.
- Efficient GPU resource management.
- Audio streaming.
- Background library scanning.
- Efficient metadata caching.
- Lazy loading.
- Safe filesystem operations.
- Atomic configuration saving.
- Configuration backups.
- Graceful error handling.
- Proper application lifecycle management.
- Proper cleanup before launching applications.
- Proper cleanup after returning from applications.
- Recovery mode.
- Diagnostic logging.

Avoid:

- Memory leaks.
- Excessive RAM usage.
- Long startup times.
- Blocking filesystem scans.
- Audio resource leaks.
- GPU resource leaks.
- Crashes when switching themes.
- Crashes when exiting applications.
- Black screens when returning from games.
- Corrupted configuration files.

Target stable 60 FPS menu rendering during normal operation.

## 20. Installation and recovery

Provide an installation-ready ZIP archive.

The installation process must:

- Preserve existing homebrew applications.
- Preserve existing favourites.
- Preserve existing compatible settings.
- Back up the original HBMenu.
- Install Plaza-NX2 as the HBMenu replacement.
- Include all six default themes.
- Include required configuration files.
- Include documentation.
- Provide clear recovery instructions.

Do not overwrite unrelated user files.

Implement a safe recovery mode allowing users to:

- Restore the original HBMenu.
- Disable custom themes.
- Disable custom audio.
- Disable game scanning.
- Disable nx2brerun integration.
- Reset corrupted settings.
- Rebuild the library cache.

Recovery must remain accessible even if a custom theme is corrupted.

## 21. Development milestones

### M1 — Environment and stability

Inspect existing source code, SDKs, HBMenu and nx2brerun. Establish a stable, compilable HBMenu replacement and fix previous crashes.

### M2 — Rendering architecture

Implement the modular rendering engine, responsive layouts, navigation and animation system.

### M3 — Six console styles

Implement Wii, DS, 3DS, Wii U, Switch and Switch 2 interfaces as genuinely distinct menu experiences.

### M4 — Organization

Implement virtual folders, favourites, application rearrangement, hidden entries and sorting.

### M5 — Audio

Implement custom WAV music, sound effects, audio streaming and live audio replacement.

### M6 — Custom layouts

Implement the theme engine, custom layout format, live reloading and basic layout editor.

### M7 — NUP game discovery

Implement recursive full-microSD scanning, NUP detection, metadata caching and unified game library.

### M8 — nx2brerun integration

Implement genuinely supported game launching and application lifecycle integration.

### M9 — Overlay

Implement the PLUS + MINUS overlay, game exit mechanism and accurate FPS counter where supported.

### M10 — System information

Implement battery, clock, internal storage, microSD storage and available performance information.

### M11 — Optimization and testing

Fix bugs, improve performance, polish animations and verify all supported features.

### M12 — Final release

Produce the final compiled NRO, installation ZIP, documentation, recovery tools and compatibility report.

## 22. Testing requirements

Test at minimum:

- HBMenu replacement startup.
- NRO application launching.
- Returning from homebrew applications.
- All six menu styles.
- Live theme switching.
- Custom layout loading.
- Invalid theme recovery.
- WAV playback and looping.
- Live music replacement.
- Custom sound effects.
- Folder creation and deletion.
- Application movement between folders.
- Favourite preservation.
- Settings persistence.
- Recursive NUP scanning.
- Nested directory scanning.
- Duplicate detection.
- Corrupted NUP handling.
- Supported game launching.
- Game exit and return.
- Overlay activation.
- Accurate FPS reporting.
- Battery information.
- Time display.
- Internal storage reporting.
- microSD storage reporting.
- Recovery mode.
- Large application libraries.
- Handheld and docked modes.

Clearly distinguish between automated tests, successful compilation, emulator testing and actual hardware verification.

Never claim hardware verification if no physical hardware testing has occurred.

## 23. Final deliverables

Provide:

- Complete source code.
- Compiled Plaza-NX2 NRO.
- Installation-ready ZIP archive.
- All six default menu styles.
- Example custom theme.
- Example custom layout.
- Example WAV configuration.
- Theme creation documentation.
- Custom layout documentation.
- Installation instructions.
- Recovery instructions.
- Build instructions.
- nx2brerun integration documentation.
- NUP compatibility documentation.
- Known limitations.
- Test results.
- Changelog.

## 24. Development rules

Do not stop after creating a design document.

Implement actual working code.

Compile regularly and resolve build errors.

Use existing proven implementations where appropriate.

Respect upstream software licences.

Do not introduce unnecessary dependencies.

Do not implement placeholder features that pretend to work.

Do not invent APIs, system services, game formats or compatibility claims.

If a feature is blocked by the current Switch 2 homebrew environment, document the exact blocker and continue implementing independent features.

Maintain a clean, modular and extensible codebase.

# FINAL PRODUCT VISION

Plaza-NX2 should feel like a complete alternative console menu that combines six generations of Nintendo-inspired interfaces with modern customization and a unified homebrew and game library.

The ideal user experience is:

1. Copy a supported NUP game anywhere onto the microSD card.
2. Launch Plaza-NX2.
3. The game is automatically discovered.
4. Its icon appears alongside homebrew applications.
5. Move it into a folder or add it to favourites.
6. Launch it through nx2brerun.
7. Press PLUS + MINUS to access the in-game overlay.
8. Enable the FPS counter or exit the game.
9. Return to the same Plaza-NX2 menu.

The entire experience should be seamless wherever the underlying environment supports it.

**Quality, stability, customization, real functionality and distinct menu identities are the highest priorities.**