# Native SSL service feasibility prototype

**Not integrated, no native networking performed, no actual SDK compilation possible on this computer.** This is original HTTP framing logic over the existing public libounce TLS client service, not a homemade TLS stack. No cryptography implementation, custom trust store, disabled certificate checks, fallback plaintext, arbitrary URL, redirects, cookies, credentials, or downloads.

## Real SDK package evidence

Official Ounce repository https://pkg.ouncebrew.org/ounce.db on this check lists exactly libounce 20261127-1, ouncevk 20261123.1-1, libkaihen 20261201.1-1. No curl/resolver/TLS portlib there. The exact libounce package was downloaded only for verification:
- `https://pkg.ouncebrew.org/libounce-20261127-1-any.pkg.tar.zst`: 38,277,771 bytes, SHA256 `5801b39badad7aa0444af3249dc43f84679c4ac61e9da9dcc9abffaad5b35d81`.
- Detached signature validated with isolated public-key ring; GPG VALIDSIG `DFEAE7FA965D1E6C0D41D4D75DB9FDBFA4A4DE29` equals official pinned install.sh key. This is fingerprint pinning, not reliance on an unestablished GPG web-of-trust. Package contains actual AArch64 `libounce.a`, and `libnx.a` is a linker script INPUT(libounce.a), not a Switch1 archive.
- Actual archive symbols exported: sslInitialize, sslCreateContext, sslContextCreateConnection, sslConnectionDoHandshake, sslConnectionSetHostName, sslConnectionSetVerifyOption, sslConnectionSetIoMode, sslConnectionPoll, sslConnectionRead/Write, socketSslConnectionSetSocketDescriptor, getaddrinfo, resolverGetCancelHandle, resolverCancel.
- Primary headers: [ssl.h](https://github.com/ouncebrew/libounce/blob/00c83479fa023404d71736eaa9afe95fbfc303e8/nx/include/switch/services/ssl.h), [socket.h](https://github.com/ouncebrew/libounce/blob/00c83479fa023404d71736eaa9afe95fbfc303e8/nx/include/switch/runtime/devices/socket.h), [resolver.h](https://github.com/ouncebrew/libounce/blob/00c83479fa023404d71736eaa9afe95fbfc303e8/nx/include/switch/runtime/resolver.h). SSL docs say CertStore used automatically; default peer CA + hostname required. Set explicit peer CA + hostname + date and read back verify bits; TLS v1.2/1.3 only. No SkipDefaultVerify. Official devkitPro curl shim documents retry code MAKERESULT(123,204); all other SSL errors fail closed. Native service access, built-in trust roots, firmware support and actual behavior remain physically unverified.
- devkitPro package server HEAD queries gave 403 here for curl archive/signature/database; not evidence of package absence. Official switch-curl PKGBUILD 7.69.1-5 depends on Switch1 libnx and disables threaded resolver; direct SSL experiment avoids this dependency. No signed patched Ounce-native curl package proved.

## Architecture / safety

Explicit user-approved start + exclusive network ownership; worker owns socketInitializeDefault/sslInitialize and paired exit after all operations. Renderer sees immutable result only after atomic publish, with no socket/DNS/TLS/HTTP or filesystem calls. One DNS resolution of fixed api.github.com, disables service discovery, verifies ordinary IPv4, fixed port443. Watcher uses documented resolverGetCancelHandle/resolverCancel to request cancellation at 8s or user Stop. DNS IPC/cancel effectiveness and hard shutdown deadline are not proven on device; no false timing claim. Three sequential fixed release requests, each 15s monotonic deadline for nonblocking connect/TLS handshake/write/read. Service IPC itself may still block if OS misbehaves. Worker must remain retained until terminal; never tear down shared network underneath it; no launch/reload until terminal. Final app stop may need to wait if an actual SDK IPC fails to honor cancel.

Uses documented socketSslConnectionSetSocketDescriptor with DoNotCloseSocket set before assignment, handles documented errno ENOENT case. Checks TLS handshake success + verify bits before any HTTP request. TLS read/write nonblocking, poll 100ms plus bounded sleep to avoid spinning. Strict HTTP/1.1 200 parser, content type JSON, explicit Content-Length OR chunked, rejects duplicate lengths/encodings, compressed response, ambiguous framing, extensions/trailers, redirects, truncation and size overflow. Body max256KiB, raw max320KiB, header max16KiB. Uses Connection: close and requires service EOF plus exact complete framing; if server never closes, wait bounded operation deadline and fail. Actual GitHub compatibility not tested by this worker: its live response may use different framing and then must fail closed; no loosening verification. Existing release parser verifies expected stable release link and tag.

## Verified host evidence

`make test-native-https-lab` (strict host tests; standalone lab also tested with ASan/UBSan): real strict parser, all truncations, exact 256KiB bound, hostile framing; actual native worker compiled with recording SDK declarations and pthread, synthetic sockets/DNS/SSL (no connections). Asserts explicit approval, exact host/version/verify options, verified handshake before writes, three fixed requests, failure on simulated cert/verify bits, documented resolver cancellation, no teardown of denied network owner, matched socket/context/connection/service cleanup. Existing curl worker tests `make test` and `make sanitize` use genuine host TLS with ephemeral local test trust, valid cert/mismatched host/invalid CA/redirect/body limits/cancel. These do not prove native runtime trust or networking.

## Actual optional SDK link recipe

On isolated official ounce-devkit installation pinned 707bcc9f2ce4042bd34eff03b6d3f7eb2670aa2b:
```sh
dkp-pacman -Q libounce | grep -Fx 'libounce 20261127-1'
make -f Makefile.native-ssl
```
Builds ELF symbol/link probe only, never runs or generates an NRO. Links explicit Ounce -lounce. All source for probe lives in this lab. Do not copy stub headers into actual SDK build. Local compiler tools unavailable (/opt/devkitpro absent, no devkitA64/docker), so actual compile/link remains unperformed. Follow up only with verified SDK CI and explicit user approval for a separate native test; don't silently enable release-check.
