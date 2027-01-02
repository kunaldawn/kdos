## About
Zstandard is a fast compression format. KDOS compresses the live image, packs and deltas with it (see
[Deltas](../../../../docs/kdos/03-architecture/packaging.md#deltas)). More than a hundred ports use the
library. It is built in `30_foundation`, after [xz](#port-xz) and [lz4](#port-lz4), so
[gcc](#port-gcc) and [binutils](#port-binutils) do without it.

## Flags
- `-flto=auto` — one of the hot libraries built with link-time optimisation; see
  [Every port](../../../../docs/kdos/05-developer/writing-ports.md#every-port).
- `-ffat-lto-objects` — keeps machine code in `libzstd.a`, which would otherwise link only through GCC's
  plugin.
- `-frandom-seed=zstd` — fixes the names of the LTO sections, so that the package is reproducible.
- `HAVE_ZLIB=1` — this, `HAVE_LZMA=1` and `HAVE_LZ4=1` make a missing library a link error; the
  makefile's probe would drop that format and say nothing.

## Notes
`ZSTD_LEGACY_FILES` must list the decoders of every version from `ZSTD_LEGACY_SUPPORT` on. Change the
two together, or the library does not link.

The port installs no CMake package. A program that looks for one needs pkg-config instead.
