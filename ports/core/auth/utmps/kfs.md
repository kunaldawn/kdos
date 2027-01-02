## About

utmps keeps the login records that `who` and `last` read. musl's `utmp` functions do nothing.
`/etc/init.d/06_utmps.sh` starts its two daemons; see
[Login records](../../../../docs/kdos/03-architecture/boot-and-init.md#login-records).

## Flags

- `--enable-shared`, `--disable-allstatic` — skarnet's default is static libraries.
- `--enable-pkgconfig`, `--with-pkgconfig` — Install `libutmps.pc`, and find
  [skalibs](#port-skalibs) the same way.
- `--enable-utmp` — Install `utmp.h` too, for programs that include the older header.

## Notes

- **A program that uses the records needs `-I/usr/include/utmps` and `-lutmps -lskarnet`.** Without
  them it builds cleanly against musl's stubs, and reports nobody. [sysvinit](#port-sysvinit),
  [util-linux](#port-util-linux), [shadow](#port-shadow), [coreutils](#port-coreutils),
  [procps-ng](#port-procps-ng) and [sddm](#port-sddm) pass them.
- **The socket paths** under `/run/utmps` are compiled in, and `06_utmps.sh` names the same ones.
