## About
LZ4 is a compression format built for speed. [zstd](#port-zstd), [erofs-utils](#port-erofs-utils),
[f2fs-tools](#port-f2fs-tools) and [libarchive](#port-libarchive) use the library.
[`kdos march`](../../../../docs/kdos/04-programs/kdos-command.md#kdos-march) measures the port with its
`bench` line.

## Flags
- `-flto=auto` — one of the hot libraries built with link-time optimisation; see
  [Every port](../../../../docs/kdos/05-developer/writing-ports.md#every-port).
- `-ffat-lto-objects` — keeps machine code in `liblz4.a`, which would otherwise link only through GCC's
  plugin.
- `-frandom-seed=lz4` — fixes the names of the LTO sections, so that the package is reproducible.
