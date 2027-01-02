## About

squashfs-tools makes and unpacks [squashfs]{.idx} images. `110_iso.sh` and `kdos rebuild` make the
live medium's root with `mksquashfs`.

## Flags

- `LZMA_XZ_SUPPORT=1` — Adds the old LZMA1 compressor.
- `USE_PREBUILT_MANPAGES=y` — Otherwise the pages need `help2man`.
- `SED=/usr/bin/sed` — The install stops when the first `sed` on `PATH` is not GNU's.

## Notes

The Makefile knows no `DESTDIR`, so the two install paths contain `$PKG`. LZO is on by default, and
[lzo](#port-lzo) is in `depends` for it.
