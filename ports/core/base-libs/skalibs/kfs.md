## About
skalibs is the C library under skarnet.org's programs. KDOS has it for [utmps](#port-utmps), which
keeps the
[login records](../../../../docs/kdos/03-architecture/boot-and-init.md#login-records), and for
[execline](#port-execline) and [s6](#port-s6), which run its daemons.

## Flags
- `--prefix=/usr` — This configure is skarnet's own, and its default is `/`.
- `--enable-pkgconfig` — The three ports find skalibs through `libskarnet.pc`.

## Notes
Keep `/usr/lib/skalibs/sysdeps`. The configure scripts of those ports read there what skalibs found.
