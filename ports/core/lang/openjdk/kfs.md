## About
OpenJDK runs and compiles Java for JOSM and the other Java programs. Building it needs a JDK, so it starts
from Adoptium's musl release, a
[bootstrap seed](../../../../docs/kdos/01-philosophy/why-kdos.md#bootstrap-seeds) that is not installed.

## Flags
- `--with-boot-jdk="$_seedjdk"` — The seed, of this feature release or the one before.
- `--with-extra-cflags`, `--with-extra-cxxflags`, `--with-extra-ldflags` — configure ignores these flags in the
  environment, so `build.sh` passes them here.
- `-D_LARGEFILE64_SOURCE` — musl declares the `*64` file functions, which the class library calls, only with it.
- `--with-jobs="$KDOS_JOBS"` — The build stops under a make that shares its jobs, so `build.sh` unsets
  `MAKEFLAGS` too.
- `--with-native-debug-symbols=none` — Upstream makes separate debug files.
- `--disable-headless-only` — Includes windows, which run under Xwayland.
- `--with-freetype=system` — This and the six after it use the ports.
- `--with-version-opt=kdos` — The default names the build machine, so each build would differ.
- `--with-version-pre=` — The default is `internal`.

## Patches
- `posix-grep.patch` — Writes a test for GNU `date` in standard `grep` syntax.

## Notes
- **Bump `_seed` and `_seedbuild`** with a new feature release.
- **Keep [coreutils](#port-coreutils) in `depends`.** With another `date` the build's date is empty, and
  `jar --date` stops the build.
- **Without [pandoc](#port-pandoc) there are no manual pages**, and configure does not stop.
