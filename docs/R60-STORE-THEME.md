# Homebrew Store and Theme Studio virtual apps

Both modules are bundled Plaza-owned virtual apps, not external NRO files.
They appear in All Applications and name search and may be pinned to Home
using the normal Options action. Existing saved Home layouts are unchanged.

- **Homebrew Store:** opens the actual independent offline index (24 curated
  projects) and optional local HPAK metadata snapshots. Name/category
  filtering, descriptions, source/version/licence metadata and paging work
  without an executable, account or network. Install/download and executable
  handoff are unavailable in this read-only route, and the UI says so.
  The existing Advanced add-on route remains unchanged.
- **Theme Studio:** opens a separate actual preview/selection screen with
  eight current style/layout choices, geometry preview, and existing color
  and layout editors. Explicit Apply uses the existing local config save and
  appearance refresh. The old Themes toolbar action now opens Theme Studio
  directly; no additional duplicate toolbar action is required. Settings
  retains its existing theme-assets controls.

App IDs and pin bits append without changing previous Music, Time Capsule,
File Manager or System Monitor identities. New pin bits use PLZVAPP3;
old masks retain PLZVAPP1/2. Store toolbar action uses PLZTBR04; older toolbar
configurations retain their existing formats. No new installation, network,
system service, save access, privileged launch or payment capability is
introduced.

Host tests exercised actual controller routes from All, pinned Home restart,
search and toolbar, real independent and synthetic local catalog metadata,
read-only guard actions, and a persisted original-grid Theme Studio apply.
The host screenshot is a synthetic test fixture, not Switch 2 hardware.
