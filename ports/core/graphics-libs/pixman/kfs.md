## About

pixman composites and fills pixels for [cairo](#port-cairo), [Xwayland](#port-xwayland),
[QEMU](#port-qemu) and [Firefox](#port-firefox-esr).

## Flags

- `-frandom-seed=pixman`, `-D b_lto=true` — link-time optimisation; see
  [Every port](../../../../docs/kdos/05-developer/writing-ports.md#every-port).
- `-D mmx=enabled`, `-D sse2=enabled`, `-D ssse3=enabled` — stop when the compiler cannot build one
  of these, instead of leaving it out; pixman picks one at run time.
- `-D openmp=disabled`, `-D libpng=disabled`, `-D gtk=disabled` — used by the tests and demos only.
