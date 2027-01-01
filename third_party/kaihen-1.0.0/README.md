# Official kaiHEN 1.0.0 headers

Unmodified headers from the upstream 1.0.0 release. The official SDK package
available to CI has older headers without the reload declarations. The Plaza
adapter uses only the official homebrew session/status/reload/cancel calls,
and checks the running service protocol at runtime.

- [kaihen.h](https://github.com/ouncebrew/kaihen/blob/1.0.0/libkaihen/include/kaihen.h)
  Git blob `df253750d74eef7d52fa7257167feeccdac17cbb`
- [protocol.h](https://github.com/ouncebrew/kaihen/blob/1.0.0/libkaihen/include/kaihen/protocol.h)
  Git blob `2f1a3b023e70d6c2b98ea0205f061de6875c9ebe`
- [ISC LICENSE](https://github.com/ouncebrew/kaihen/blob/1.0.0/libkaihen/LICENSE)
  Git blob `e0f70ea3876522c7dab56723395e5c6434bc8235`

No HEN binary, firmware, or private content is bundled here.
