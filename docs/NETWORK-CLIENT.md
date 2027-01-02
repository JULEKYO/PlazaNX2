# HTTPS client (`src/net`)

One asynchronous HTTPS client for Store downloads, updates and online services.
It implements contract API-001 on the `ai/coordination` branch.

**Status:** host-tested against a scripted server and a recorded SDK. It is not
connected to any Plaza screen, and it has not run on a real Switch 2.

## Use

Include `src/net/https_client.h`. Create one client, call `plz_https_start`, and
check `plz_https_poll` once per frame. When the stage is `PLZ_HTTPS_DONE`, call
`plz_https_take`, then `plz_https_response_clear`. None of these waits for the
network. `plz_https_client_free` joins the worker and can pause briefly, so
cancel first and poll until done if the screen stays visible.

An HTTP error such as 404 or 429 is a completed request with that `status`.
Downloads are the exception: anything other than 200 fails.

## Guarantees

- HTTPS on the default port only, TLS 1.2 or 1.3. Certificate authority, host
  name and date checks are always on and are read back before the handshake.
- Nothing is sent before the handshake succeeds.
- Local and private addresses are refused. Only IPv4 is supported.
- A redirect to another host carries no caller header except `Accept`.
- A cut-off, compressed or ambiguous response is an error, never a partial success.
- Downloads go to a new file, and a failed download removes it. Existing files
  are never overwritten. Pass an expected SHA-256 for anything executable.
- URLs, headers and bodies are not logged. Copies of request data are wiped.

## Limits

One request per client, one network owner in the whole app (the FTP build cannot
run at the same time), 4 MiB in memory, 64 KiB sent, 5 redirects. No cookies,
resume, compression or connection reuse.

## Tests

`make test-net` uses no network.

For a real console, build `make -f Makefile.net-diagnostic` and copy
`PlazaNX2-network-test.nro` to its own folder under `switch/`. It does not
replace Plaza or `hbmenu.nro`. After you press A it makes one GitHub request and
one verified download, then checks that three sites with bad certificates are
refused. All five lines must say PASS.
