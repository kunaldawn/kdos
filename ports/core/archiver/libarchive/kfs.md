## About
libarchive reads and writes tar, zip, 7-Zip, ISO 9660 and many other archive formats. It installs
`bsdtar`, `bsdcpio`, `bsdcat` and `bsdunzip` beside GNU tar. [cmake](#port-cmake) links it, so it and
its dependencies are built early in `30_foundation`. [ark](#port-ark), [gvfs](#port-gvfs) and
[mpv](#port-mpv) use it too.

## Flags
- `--enable-posix-regex-lib=libc` — uses musl's `regcomp` and never looks for PCRE.
- `--with-lzo2` — builds the `lzop` filter, which is off unless asked for.
- `--with-expat` — reads xar archives with [expat](#port-expat).
- `--without-xml2` — keeps libxml2 out; xar archives can then be read and not written.
- `--without-libb2` — uses the bundled BLAKE2, because libb2 is not a port.

## Notes
A `--with-` switch does not make a missing library fatal. configure builds without it, and libarchive
then runs the external program (`zstd`, `xz`) instead. Only `depends` guarantees zlib, bzip2, xz, zstd,
lz4 and OpenSSL. After a bump, check with `readelf -d /usr/lib/libarchive.so`.
