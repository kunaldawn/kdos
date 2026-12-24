## About

[kBuild]{.idx} is the makefile framework VirtualBox is built with: `kmk`, a GNU make 4.2.1 with
built-in commands and its own language extensions, its helpers (`kmk_sed`, `kmk_ash`,
`kDepPre`, `kObjCache` and the rest), and the units, templates and tool definitions under
`/usr/share/kBuild` that every `Makefile.kmk` includes. KDOS carries it for
[virtualbox-guest-additions](#port-virtualbox-guest-additions), and it is in `ports/buildonly`, so
the medium does not.

## Flags

- `AUTORECONF=true` — `bootstrap.gmk` runs `autoreconf` in `src/kmk` and `src/sed` unless told
  otherwise; the flag turns both runs into `true`. sed ships its `configure` and `Makefile.in`
  generated, and they are used as shipped: regenerating them would also run gettext's `autopoint`,
  because sed's `configure.ac` calls `AM_GNU_GETTEXT`. kmk ships none, so `build.sh` runs
  `autoreconf` there itself.
- `KASH_USE_PREGENERATED_CODE=1` — `kmk_ash`, kBuild's shell, takes its arithmetic parser and
  lexer from upstream's generated copies in `src/kash/generated`. Generating them takes a yacc, and
  the tree's is bison: bison 3.8 writes a parser that includes its header as `arith.tab.h`, kBuild's
  yacc tool renames that header to `arith.h`, and the compile stops. `build.sh` exports it, so the
  install, which evaluates the makefiles again, sees the same sources.
- `NIX_INSTALL_DIR=/usr` — with `PATH_INS`: `kmk install` puts the programs in `/usr/bin` and the
  units in `/usr/share/kBuild`, the directory `kmk` reads when `KBUILD_PATH` is not set.

## Notes

kBuild publishes no release tarballs: it is a Subversion repository,
`https://svn.netlabs.org/repos/kbuild/trunk`. The source is Alpine Linux's export of revision 3660,
which the last component of the version names. VirtualBox's own tarball carries kBuild's units and
prebuilt glibc binaries of `kmk`, but not its source, and its `Config.kmk` refuses a `kmk` older
than revision 3074.

`kmk` reports the revision it was built from, and VirtualBox reads it there. A tarball that
upstream makes carries it in `SvnInfo.kmk` at the top of the tree; an export has none, kBuild's
`Config.kmk` then builds revision 0, and VirtualBox stops with `You must update kBuild! Requires
kBuild binaries 3074 or later, kmk says 0`. `build.sh` writes the file from the recipe's
`_svnrev`.

The build is a bootstrap. `bootstrap.gmk`, run by GNU make through `kBuild/env.sh --full`, builds a
first `kmk` and `kmk_sed` with autotools, links `kmk_ash` to `/bin/sh`, then has that `kmk` build
all of kBuild again with itself; `kmk install` installs the second build. That build compiles
with kBuild's own templates, `-O3 -g`, and reads none of the tree's flags, so `build.sh` strips
the debug information from the installed programs, and they are linked without `-z now`, which
the package lint reports as a warning. The install also puts `bld_signames` in `/usr/bin`, the
program that writes `kmk_ash`'s signal table during the build; `build.sh` removes it.

kmk's `doc/Makefile.am` lists `info_TEXINFOS`, so `automake --add-missing` requires
`config/texinfo.tex`, and [automake](#port-automake) installs no copy to add. `build.sh` makes an
empty one before `autoreconf`. Only typesetting the manual as DVI or PDF reads it, and the build
does neither.

`kmk` is GNU make 4.2.1, which knows the jobserver only as a pair of file descriptors. Under
`make build`, `common.env` hands GNU make the level's jobserver in `GNUMAKEFLAGS` as a FIFO,
`--jobserver-auth=fifo:…`; `kmk` reads that variable too and stops with `internal error: invalid
--jobserver-auth string`. `build.sh` unsets it, and `kmk` runs the `-jN` of `MAKEFLAGS` on its own.
