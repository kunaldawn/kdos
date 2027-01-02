## About
The VP8 and VP9 encoder and decoder that [ffmpeg](#port-ffmpeg), GStreamer and the browsers use.

## Flags
- `-flto=auto` — Link-time optimisation, for which configure has no switch of its own.
- `-frandom-seed=libvpx` — Makes an LTO build give the same bytes each time.
- `--as=nasm` — The default prefers yasm whenever it is installed.
- `--enable-shared` — Only the static library is built by default.
- `--enable-vp9-highbitdepth` — VP9 at 10 and 12 bits, which HDR video uses.
- `--disable-examples` — Leaves out `vpxenc` and `vpxdec`.
