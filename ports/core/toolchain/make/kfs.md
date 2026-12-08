## About
GNU make is a build tool. It reads a makefile, a file that lists targets and the commands that
build each one, and runs the commands that bring the targets up to date. Nearly every upstream
build ends in it. An autotools port's `build.sh` runs `make` and `make DESTDIR=$PKG install`, and
CMake and qmake projects generate makefiles for it.

KDOS builds it twice:

1. The bootstrap step `110_make.sh` cross-compiles it into `build/fs`, so the root has a make
   before the first [chroot](../../../../docs/kfs/17-appendices/glossary.md#chroot) phase.
2. This port rebuilds it with the chroot's own compiler and flags, and adopts the files the step
   installed. It does so in the opening run of build tools in `30_foundation`.

Make is one of the build tools that recipes use without naming them in `depends`. That is why
that run is installed before anything else in the phase.

## Flags
- `--without-guile` — Builds make without GNU Guile, the Scheme interpreter it can embed for
  `$(guile …)` in makefiles. Without the switch, configure looks for a `guile-3.0`, `2.2`, `2.0`
  or `1.8` pkg-config module and links whichever it finds. The tree has a [guile](#port-guile)
  port, built in `41_system`, so naming the switch keeps a later rebuild of make from linking it.
- `-std=gnu99` — Compiles make as GNU C99, the 1999 C standard with GNU's extensions. The flag
  comes after the chroot's `CFLAGS`, whose standard is `-std=gnu11` (see
  [The release flags](../../../../docs/kdos/05-developer/writing-ports.md#the-release-flags)),
  and the last `-std` on a GCC command line is the one that applies. The bootstrap build compiles
  make as `gnu99` too, the standard `script/env/host.env` sets.
