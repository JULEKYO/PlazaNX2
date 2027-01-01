# Optional Plaza Transfer diagnostic
The default launcher does not start or expose an FTP server. The separate
experimental native build adds Advanced > Plaza Transfer FTP. It requires a
user confirmation and an existing fixed SD directory
`/switch/Plaza-NX2/transfer`. It serves read-only files from that directory
on a trusted private IPv4 LAN, with a randomized session password (explicit
reveal). No uploads, anonymous access, active FTP, arbitrary paths or system
directories. FTP is **plaintext**, not a secure Internet transport. Never
expose or forward the port. Stop when finished; leaving the view stops the
worker before exit. Network ownership excludes concurrent update requests.

Host tests use loopback and native service recording, including a 5 GiB
sparse file/resume test. Run `make test-transfer`. Native SDK compilation
and console permission/connection/teardown require separate verification.
No MTP, TLS, or background system service is claimed.
