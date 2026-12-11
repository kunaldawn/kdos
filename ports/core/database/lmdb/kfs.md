## About
LMDB, the Lightning Memory-Mapped Database, is an embedded key-value store from the OpenLDAP
project. A program links it as a library and stores each value under a key. The data is a
copy-on-write B+tree in one memory-mapped file. Memory-mapped means the file's contents appear
directly in the program's memory. LMDB has ACID transactions, allows many readers alongside one
writer, and its reads copy nothing.

[baloo](#port-baloo), KDE's file indexer, keeps its index in it.

The port installs `liblmdb.so`, `lmdb.h`, the `mdb_stat`, `mdb_copy`, `mdb_dump` and `mdb_load`
tools with their manual pages, and a pkg-config file. A pkg-config file tells another build which
compiler and linker options it needs to use the library.

## Flags
- `CC="$CC"` — Use the tree's compiler. The Makefile names `gcc`.
- `OPT="-O2"` — Replace the Makefile's `OPT`, `-O2 -g`, so the library is built without debug
  information.
- `XCFLAGS="$CFLAGS"` — Add the tree's `CFLAGS`, its compiler options. The Makefile builds its
  own `CFLAGS` from `THREADS`, `OPT`, its warning flags and `XCFLAGS`, so a plain `CFLAGS` given
  to make would replace the `-pthread` and warnings too. `XCFLAGS` adds to them instead.
- `LDFLAGS="$LDFLAGS"` — Pass the tree's link flags on every link. The Makefile sets no `LDFLAGS`
  of its own, so this names on the command line what make would otherwise take from the
  environment.
- `prefix=/usr` — Set the Makefile's install prefix, which is `/usr/local` by default.

## Patches
- `lmdb-make.patch` — Makes the Makefile build a versioned shared library: `liblmdb.so.0.0.0` with the soname `liblmdb.so.0`, and the symlinks `liblmdb.so.0` and `liblmdb.so` to it. Upstream builds `liblmdb.so` with no soname and a static `liblmdb.a`, and links its tools against the static one; with the patch no static library is installed, the tools link the shared library, and `make install` copies with `cp -a` so the symlinks stay symlinks.

## Notes
The library is in `libraries/liblmdb` of an OpenLDAP source archive cut at the `LMDB_<version>`
tag, so `build.sh` works from that directory.

Upstream ships no pkg-config file. `build.sh` writes `lmdb.pc` with the recipe's version, for
consumers that find LMDB through `pkg-config lmdb`.

The port follows the 0.9 line, which upstream still releases beside 1.0 (`series = 0.9`). LMDB 1.0
changed the file format, and neither version opens the other's files. A move to 1.0 would
therefore make every existing baloo index unreadable.
