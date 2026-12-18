## About
Valkey is an in-memory key-value store: the community fork of Redis 7.2 under the BSD licence,
speaking the same protocol, so `redis-cli`-compatible clients and libraries work against it. The
port installs `valkey-server`, `valkey-cli`, `valkey-benchmark`, `valkey-sentinel` and the
`redis-*` names upstream links to them, with the sample `valkey.conf` and `sentinel.conf` under
`/etc/valkey`.

## Flags
- `MALLOC=libc` — Allocate with musl's malloc instead of the bundled jemalloc.
- `BUILD_TLS=yes` — Build TLS into the server and the tools, against OpenSSL.
- `USE_SYSTEMD=no` — No systemd notification support.
- `-DUSE_MALLOC_USABLE_SIZE` — Account memory with `malloc_usable_size`, which musl provides.
- `-Wno-error=deprecated-declarations` — Undoes the `-Werror=deprecated-declarations` in upstream's
  `WARN`, which comes before `CFLAGS` on the command line: OpenSSL 4.1 deprecates
  `ASN1_STRING_length`, which `tls.c` calls, and the warning would stop the build.
