# R57 hardware-feedback response (development candidate)

R57 is an incremental candidate, not a stable release. The prior physical test
identified startup latency, internal emulator resources populating Home, an
uncertain card-source navigation problem, and an unfinished museum presentation.

## Changes under test

- Local app discovery classifies known internal emulator resource/core files
  rather than listing them as launchable apps. Cached entries use the same
  presentation rules; no files or existing data are removed. A standalone
  ordinary application remains discoverable. Synthetic fixtures exercise 2,000
  internal candidates, 500 noncandidate assets, and genuine unrelated apps.
- Startup phases defer nonessential services until after successful frame
  presentation. Diagnostic timestamps distinguish main-entry to first
  completed present from first input dispatch and first visible indexed Home
  entry. The recorded host adapter measures CPU-side callback completion, not
  physical display scanout. Compare with the original launcher on the same
  console, SD card, display mode and stock clocks. The targets are 500 ms first
  visible frame, one second interactive Home and approximately 16.67 ms frame
  intervals, **not yet measured on hardware**.
- A title whose source/availability cannot be established remains in a
  local Retry/Cancel dialog without submitting a system launch request.
  Matching media and normal installed-title eligibility remain requirements;
  no authorization or save behavior is changed. Three original card badges
  and revised folder silhouette are tested in light and dark across six styles.
- The Emulators library uses original virtual category artwork and dedicated
  local catalog views. No additional emulator execution has been established.
  Existing user files and saves remain unchanged. The per-console standalone
  app lifecycle and further custom backend work are not complete.
- Time Capsule now starts with an offline chronological exhibition, four
  individually selectable eras, documented dates/precision, and a clearly
  identified archival gap. Historical content excludes operational exploitation
  instructions. Original drawn graphics are not archival screenshots.

## Real hardware checklist

Install only the independent development app after backing up matching files.
Keep the original launcher and game saves intact.

1. Cold start, then reopen with cached library. Record the time from the
   user's start action to visible UI and first working navigation, using a
   screen recording or stopwatch; separately record the launcher diagnostic
   values. Repeat for the original launcher under the same conditions.
2. While background discovery is active, navigate Home, change styles and
   search for a known ordinary app. Inspect the discovery audit if missing.
   Report the real elapsed time and application counts; no full SD log or
   personal file listing is needed.
3. Test missing-card local dialog and Cancel without changing system state.
   If available, test the indicator with the matching card inserted. No
   valuable game-save session is required for this UI check.
4. Open Emulators and browse the corresponding local catalog categories,
   return to Home, test a virtual favorite or pin with nonvaluable data.
   Report unavailable runtime state honestly. Do not treat metadata discovery
   as a successful game launch.
5. Inspect Time Capsule, visit each exhibition room and return to the
   entrance. Compare folder/card artwork across six styles.
6. Record 60 FPS target metrics and temperature at stock clocks with the
   real performance overlay. If unavailable, record N/A. No physical
   compatibility, first-frame timing or 60 FPS claim is made here.
