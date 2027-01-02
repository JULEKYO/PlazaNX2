# Bugs and blockers

Found by reading code and docs at `d2d4ebc`, not by running on a console.

| ID | Priority | Problem | Owner | Status |
|---|---|---|---|---|
| B-001 | P1 | The default console build has no HTTPS. Blocks online Store, Spotify, Steam and Discord. A client exists on `ai/app-backend` but is unproven on a console. | Claude | IN_PROGRESS |
| B-002 | P1 | `d2d4ebc` was not compiled for Switch 2: both CI workflows were skipped because the commit message has no `[device-test]` or `[gpu-test]` tag. | GPT | OPEN |
| B-003 | P2 | The older full CPU/GPU recording suites have not been re-run to completion after Frontend V2 (`docs/FRONTEND-V2-STATUS.md`). | GPT | OPEN |
| B-004 | P2 | `switch2_graphics.c` (about 2,450 lines) connects most features, so parallel edits are likely to conflict. | All | OPEN |
