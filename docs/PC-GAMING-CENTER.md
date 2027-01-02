# PC Gaming Center — compatibility evidence, not a PC runtime

An original, offline six-card/two-page browsing interface separates nine local
native-port evidence profiles from two informational cards for external PC
streaming and the standalone desktop Steam manifest companion. The source
and evidence are inherited from the reviewed local runtime descriptors in
[PC-RUNTIME-RESEARCH.md](PC-RUNTIME-RESEARCH.md); the desktop companion's precise
capability is documented in [its README](../extras/steam-companion/README.md).
No proprietary artwork, external screenshots, account data, QR-flow images,
or game files are bundled. The generic marks are not title artwork.

For an explicit local review of Butterscotch or Chocolate Doom, the existing
bounded asynchronous worker checks the same documented local metadata, digest
and file-presence rules. The standalone catalog mode is separate: its command
handler cannot request confirmation for launch, its poll never returns a
handoff, and repeated Accept on a completed review does not advance to launch.
Unsupported native profiles, streaming information and the desktop-only card
cannot submit local runtime review at all. No network connection, login,
renderer interception, PC executable translation or download is implemented.
A local observation is not a valid signature, proof of game ownership,
physical console playback, compatibility, or FPS.

The independent typed app can be found through All Applications, search, Home
pin, ordinary virtual folders, favourites, or a customizable toolbar shortcut.
The alternate entry point remains X (or the explicit touch button) within
Advanced > Local PC runtimes. Existing local runtime menu stays separate. The standalone center uses directional selection, L/R paging,
touch cards, explicit Inspect local files for eligible descriptors, and Back.

Tests: existing runtime worker tests include catalog-only repeated Accept,
non-eligible cards, paging and touch Back. Actual CPU/Mesa host launcher
recorders open the catalog through the real menu, review synthetic metadata
once, prove repeated Accept produces no additional read or loader call, visit
both streaming and desktop informational cards, then return. These are host
tests only; no physical Switch 2, Steam account/client, streaming host,
commercial game files or actual native port playback were tested.
