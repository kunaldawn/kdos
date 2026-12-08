## About
dvd+rw-tools is a set of command-line programs that write, format and inspect DVD and Blu-ray
discs.

- `growisofs` burns a disc. It writes either from an image or by running `mkisofs` and writing
  its output as it is produced.
- `dvd+rw-format`, `dvd+rw-booktype`, `dvd+rw-mediainfo` and `dvd-ram-control` format media, set
  its book type, report what is in the drive and control DVD-RAM drives.

In KDOS, [k3b](#port-k3b) and [brasero](#port-brasero) run `growisofs` to write DVDs. The
`mkisofs` it runs is the link to `xorriso` that [libisoburn](#port-libisoburn) installs.

## Patches
- `fix-sysmacros-header.patch` — Include `<sys/sysmacros.h>` in `growisofs.c`, which uses `major()` and `minor()` on device numbers. musl, the C library KDOS is built on, declares them only there, not through `<sys/types.h>`.
- `transport.hxx.patch` — Size the buffer `plusminus_locale()` gives to `wctomb()` as `MB_LEN_MAX`, the longest multibyte character the C library can produce, instead of a fixed four bytes, and include `<limits.h>` to define it.

## Notes
There is no configure step. The top-level `Makefile` pipes `Makefile.m4` through
[m4](#port-m4), a macro processor, with the operating system's name from `uname -s`. The result
goes into a second `make` that builds the programs. That is why `m4` is in `depends`.

[perl](#port-perl) is the interpreter of `genasctable.pl`, the rule that regenerates
`asctable.h` from `keys.txt`. The tarball's `asctable.h` is a second newer than `keys.txt`, so
the rule runs only when `keys.txt` changes.

The Linux section of `Makefile.m4` sets `CC = gcc` and `CXX = g++` outright and appends its flags
to `CFLAGS` and `CXXFLAGS`. The build therefore takes the tree's compiler flags but not a
different compiler named in `$CC`.

The upstream `install` target has no `DESTDIR`, the variable that redirects an install into
another directory, and copies straight into `$(prefix)`. So `build.sh` installs the five programs
and `growisofs.1` into `$PKG` itself.
