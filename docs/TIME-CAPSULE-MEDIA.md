# Time Capsule: exhibit reader and local gallery

From the entrance use D-pad or either directional stick (L/R also works) to select a room; A enters, X browses all, B exits. On an exhibit list, D-pad/stick up/down moves between records and left/right or L/R changes page. Press A or tap Open exhibit to enter the full reader. Quick citation remains a touch shortcut; controller users have the same citation visible inside the article. The reader opens the
extended historical article when one is present, otherwise the original
summary with an explicit indication. The immutable data contract is
`plz_museum_article(exhibit_id)`: original ASCII prose, at most 8192 bytes
including paragraph breaks, NULL if absent. Input exceeding the pagination
bound uses the summary instead; source references stay visible, and the
reader never opens URLs.

L/R changes Article, Gallery and Video tabs. D-pad/stick moves between article pages or gallery slots at fit. A advances a reader page; X returns to the first page. The Gallery contains one original conceptual
illustration generated only on opening and three optional local image slots.
They are **not verified historical photographs**. No archive material is
downloaded, no external URL is opened, and no copyrighted images are bundled.
The Video tab explicitly reports unavailable playback: no decoder, media
downloads or archive video is included.

Optional local image placement is manual and read-only. Add only images
you own or have permission to display under the application's
`museum/` subdirectory, using exact exhibit IDs and slot suffixes, e.g.
`prelaunch-discussion-01.png`, `prelaunch-discussion-02.jpg`. The app checks
PNG then JPG then JPEG, case-sensitive, only when selecting that particular
slot. Each file is limited to 512 KiB and at most 1024 x 1024 decoded pixels.
Invalid/oversize files and symlinks are rejected rather than silently replaced.
The gallery identifies user-provided filenames and labels them as unverified
rights/authenticity. The conceptual illustration carries project ISC terms.

Use A or +/- for 1x, 2x, 3x zoom; A retries a missing/invalid slot. D-pad or stick pans in all four directions while zoomed; ZL/ZR changes gallery slot independently of zoom; X returns to fit. Touch equivalents remain visible.
B returns to exhibits, preserving the selected exhibit. Only the selected
image and (if zoomed) its bounded crop are retained; they are freed on tab
or exhibit exit. Decode is synchronous **only on explicit slot selection**,
not during startup, library scanning, browsing other screens or paint.
The native GLES path registers immutable image/crop textures and forgets
them before memory release; a cache allocation failure falls back to the
renderer’s existing upload policy.

Strict host tests cover actual JPEG/PNG bytes, zoom crops, controls/touch,
source precedence and failure states, bounds, observer publication/retirement,
pagination and actual CPU raster in all six styles. Native recorded controls
exercise article → gallery → zoom → video unavailable → back without a loader.
Physical device frame pacing and image decode latency are not established.


Controller input is prioritised even if the optional Joy-Con pointer is engaged;
it no longer suppresses museum direction or shoulder actions. The existing
bounded directional repeat is shared by D-pad and analog directions. Native
recording uses distinct synthetic stick bits, a held repeat, an active pointer
with no touch/click, and verifies entrance focus, article open, gallery zoom
and pan, slot change and video unavailable. These are host observations, not
physical Joy-Con validation.
