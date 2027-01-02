## About

cdparanoia rips audio CDs and corrects read errors. [audiocd-kio](#port-audiocd-kio) and
[gst-plugins-base](#port-gst-plugins-base) link its libraries.

## Flags

- `env -u CC` — with `CC` set, `configure` skips its compiler check and stops with
  `No 16 bit type found on this platform!`.
- `-j1` — the static and the shared library use the same object names, and a parallel build deletes
  them under each other.
- `CC="${CC:-cc} $LDFLAGS"` — the shared libraries' link rule reads `CC` and never `LDFLAGS`.

## Notes

The makefiles have no `DESTDIR`, so the install sets `prefix` and `MANDIR` to `$PKG`.

`gcc.patch` renames a member called `private`, which is a C++ keyword. Without it audiocd-kio cannot
include the header.
