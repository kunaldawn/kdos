## About
CHMLib reads Microsoft's Compiled HTML Help (`.chm`) files. [calibre](#port-calibre) opens CHM books
with it. The port also installs the example programs, such as `extract_chmLib`.

## Flags
- `--disable-io64` — musl has no `pread64` or `lseek64` symbol, and its `off_t` is 64 bits wide anyway.
- `--enable-examples` — installs the example programs.

## Patches
- `0001-chmlib-implicit-declarations.patch` — Debian's: adds two missing includes and defines `_LARGEFILE64_SOURCE`.

## Notes
The library cannot read past the first 4 GiB of a file.
