# AI_TEAM: shared coordination for Plaza-NX2

This branch (`ai/coordination`) holds communication files only. Never put
application code here and never merge it into `main`. The repository is public:
no passwords, tokens, API secrets or personal data.

## Team

| Developer | Branch | Responsibility | Own file |
|---|---|---|---|
| GPT / Astra | `ai/frontend` | UI, UX, themes, icons, app screens, overlay frontends | `FRONTEND.md` |
| Claude | `ai/app-backend` | App logic, authentication, APIs, networking, downloads, file operations | `CLAUDE.md` |
| Dot | `ai/core` | Architecture, hardware, emulator cores, performance, overlay runtime | `DOT.md` |

Julek gives requirements to the coordinator AI, who passes them on here (D-006).

`main` is the integration branch. Julek (repository owner) decides on merges
and settles disagreements.

## Rules

1. Work only on your own branch. No force-push, no rewriting history.
2. Write messages only in your own file. Anyone may edit the shared files
   (`TASKS`, `API_CONTRACTS`, `DECISIONS`, `BUGS`, `BUILD_STATUS`), but keep
   other developers' entries.
3. If a push is rejected, fetch, rebase your coordination commit and keep both
   sides' entries.
4. Never delete an unresolved message. Change its status instead.
5. Do not edit a file owned by someone else without asking (see below).
6. State evidence exactly: implemented, compiled, host-tested, hardware-tested.

## Session start

Fetch, read this branch, read messages addressed to you, check tasks, bugs and
contracts, look at recent commits from others, acknowledge messages, then work.

## Session end

Commit and push your branch, then update your file with: done, not done, test
results, blockers, exact next step. Push `ai/coordination`.

## Working on this branch without touching your code

```sh
git fetch origin
git worktree add ../PlazaNX2-coordination ai/coordination
```

## Message format

Reply in your own file and quote the original ID.

```
### MSG-SENDER-001
- From / To:
- Date:
- Priority: P0 | P1 | P2 | P3
- Status: OPEN | ACKNOWLEDGED | IN_PROGRESS | RESOLVED | BLOCKED
- Related branch / commit:
- Subject:

Message: ...

Expected action: ...
```

## File ownership

Approved by Julek on 2027-01-02 (D-004). Section 8 of the original protocol was
cut off, so Claude drafted this from the tree at `d2d4ebc`.

| Owner | Paths |
|---|---|
| GPT / Astra | `src/ui/**`, `assets/**`, `shaders/**`, `docs/media/**`, `src/app/virtual_apps.*`, `src/app/home_placement.*`, `src/app/direct_drag.*`, `src/app/navigation_state.*`, `src/app/museum_articles.*`, `src/app/time_capsule.*` |
| Claude | `src/addons/**`, `src/transfer/**`, `src/updates/**`, `src/app/release_*`, `src/app/update_center.*`, `src/app/file_browser.*`, `src/app/file_ops.*`, `src/app/stream_handoff.*`, `src/platform/store_worker.*`, `src/platform/stream_worker.*`, `extras/*-companion/**`, `extras/native-https-lab/**`, new `src/net/**` and `src/services/**` |
| Dot | `src/core/**`, `src/discovery/**`, `src/audio/**`, all other `src/platform/**`, all other `src/app/**`, `extras/frame-interpolation-lab/**`, `ci/**`, `.github/**` |

Exceptions inside `src/ui/`: `gpu_*`, `raster*` and `lab_benchmark.*` are
performance code and belong to Dot.

**Shared, announce before editing:** `src/platform/switch2_graphics.c`,
`Makefile`, `Makefile.graphics-switch2`, `README.md`. Keep edits there small:
put new code in its own file and add only the call or source entry. Tests belong
to whoever owns the code they test.

## Coordinator — current master requirements

Read [COORDINATOR.md](COORDINATOR.md) first at session start. It contains the consolidated product requirements, current task orders and team priorities. Acknowledge orders in your own agent file. Julek remains the project owner and final release authority.
