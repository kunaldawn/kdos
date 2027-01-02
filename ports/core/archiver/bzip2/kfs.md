## About
bzip2 compresses `.bz2` files. The port installs the library `libbz2`, which
[file](#port-file), [libarchive](#port-libarchive), [elfutils](#port-elfutils) and
[ffmpeg](#port-ffmpeg) link, and the commands.

## Flags
- `CC="gcc $LDFLAGS"` — the shared library's makefile reads no `LDFLAGS`, so they go in the compiler's
  name.
- `PREFIX=$PKG/usr` — the makefile has no `DESTDIR`.

## Notes
Keep the `make clean` between the two builds. Both makefiles write the same object names, and without
it `libbz2.a` would hold the shared library's objects.

The second `make` runs a self-test that needs `cmp`, from [diffutils](#port-diffutils).

The makefile's install is incomplete, so `build.sh` does the rest by hand:

- the shared library and its links;
- a `bzip2` linked to that library, in place of the static one;
- `bzip2.pc`, which the release does not have;
- the manual pages, which go to `/usr/man` otherwise;
- `bzless` and the like as relative links, because the makefile's point into the staging directory.
