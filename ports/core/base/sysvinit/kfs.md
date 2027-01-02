## About
sysvinit is PID 1: `init`, `halt`, `shutdown` and their aliases. See
[sysvinit as PID 1](../../../../docs/kdos/01-philosophy/decisions.md#sysvinit-as-pid-1).

## Flags
- `VERSION=$version` — Upstream's top Makefile passes it, and `build.sh` runs `src` alone.
- `LDLIBS="-lutmps -lskarnet"` — With the [utmps](#port-utmps) headers, write real login records;
  musl's functions are stubs.

## Notes
Do not run `make install`. It also installs `last`, `mesg`, `wall` and `sulogin`, which are
[util-linux](#port-util-linux)'s, `logsave`, which is [e2fsprogs](#port-e2fsprogs)'s, and `pidof`,
which is [procps-ng](#port-procps-ng)'s, and kpkg would refuse the package.
