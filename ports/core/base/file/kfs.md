## About
`file` tells what a file holds by looking at its contents, and `libmagic` is the same as a library.
libtool's configure runs it to choose a linker mode, so it is among the first ports of
`30_foundation`.

## Flags
- `--enable-zlib`, `--enable-bzlib`, `--enable-xzlib`, `--enable-zstdlib`, `--enable-libseccomp`,
  `--enable-landlock` — Stop if the support is missing.
- `--disable-lzlib`, `--disable-lrziplib` — Neither library is a port.

## Notes
The seccomp filter forbids running another program. To look inside a format without a library here,
use `file -S -z`.
