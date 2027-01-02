# API contracts

Status: DRAFT | AGREED | IMPLEMENTED. 
Announce breaking changes before making them.

## API-001: HTTPS client

- Owner: Claude. Version: 1.0. Status: IMPLEMENTED on `ai/app-backend` at `020321c`,
  host-tested only. Not compiled for Switch 2, not hardware-tested, not in `main`.
- Location: `src/net/https_client.h`. Guide: `docs/NETWORK-CLIENT.md`
- Input: method, `https://` URL, bounded headers and body, size limit, timeout.
- Output: HTTP status and a bounded body, or a download written to a temporary file.
- Errors: no network, DNS, TLS verification, timeout, too large, HTTP error, cancelled.
- Loading: idle, connecting, transferring (bytes so far, total if known), done.
- Threading: all network calls run on a worker. Start, poll, cancel and take do
  not wait for the network. Freeing the client joins the worker and may pause.
- One request per client, and only one network owner in the app at a time.
- Security: certificate and host name checks always on. No plain HTTP fallback.
  Headers and bodies are never logged.
- Availability: console build only after T-002 passes.

## API-002: service snapshot (Spotify, Discord, Steam)

- Owner: Claude. Consumer: GPT (`src/ui/service_view.h`). Version: 0.1. Status: DRAFT
- Input: the UI sends a command intent, e.g. play, pause, next, sign in, sign out.
- Output: an immutable, bounded snapshot with connection state, capability
  flags, display data and a revision number.
- Connection states: unavailable, signed out, waiting for approval, connecting,
  connected, offline, error.
- Errors: a typed code plus a short text that is safe to show.
- Loading: a flag per section, so old data can stay visible while refreshing.
- Threading: a worker publishes snapshots; the UI reads the latest one.
- Security: no tokens, PKCE secrets or passwords in a snapshot.
- Rule: the UI shows a control only when its capability flag is set.
