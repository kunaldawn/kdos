## About

LMDB is an embedded key-value store in one memory-mapped file. [baloo](#port-baloo), KDE's file
indexer, keeps its index in it.

## Flags

- `XCFLAGS="$CFLAGS"` — adds the tree's flags; a plain `CFLAGS` would replace the Makefile's own, `-pthread` with them.
- `OPT="-O2"` — drops the Makefile's `-g`.

## Patches

- `lmdb-make.patch` — builds a versioned `liblmdb.so.0` and no static library, and links the tools to it; upstream's library has no soname.

## Notes

- Stay on 0.9, as `series` says. LMDB 1.0 changed the file format, so every baloo index would become
  unreadable.
- Upstream has no pkg-config file; `build.sh` writes `lmdb.pc`.
