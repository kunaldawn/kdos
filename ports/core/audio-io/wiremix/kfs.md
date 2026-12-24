## About

wiremix is a mixer for PipeWire that runs in a terminal. It shows every playback and recording
stream, every device, their volumes, and which device each stream is routed to. PipeWire is the
sound server on KDOS, and its graph is its map of streams, devices and the links between them.
ALSA's `alsamixer` sees the card and not PipeWire's graph, so wiremix is the mixer that shows what
is actually playing where. The package adds a desktop entry (the file that lists a program in the
application menu), *Volume Mixer*, which opens wiremix in a terminal.

## Flags

- `LIBCLANG_PATH=/usr/lib` — Tells bindgen where to find `libclang`. bindgen is the tool that
  writes Rust bindings from C headers. The `pipewire-sys` and `libspa-sys` crates (Rust packages)
  generate their bindings from PipeWire's headers at build time, and bindgen loads
  [clang](#port-clang)'s library to parse them.
- `-C target-feature=-crt-static` — Links dynamically against musl, the C library. The musl target
  links statically unless told otherwise, copying libraries into the program instead of loading
  them when it starts, and `pipewire-sys` binds the shared `libpipewire`. bindgen also runs inside
  the crates' build scripts, and a statically linked build script cannot load `libclang`. See
  [rust](../../../../docs/kdos/05-developer/writing-ports.md#rust).

## Notes

The crates come from the vendor bundle, `wiremix-vendor-<version>.tar.xz`. `ports/fetch` makes it
with `cargo vendor`, and `build.sh` unpacks it into the top of the source tree. The build runs
`--frozen --offline`; see
[Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring).

The recipe writes the desktop entry, as the tree does for terminal programs; see
[Desktop entries belong to the port](../../../../docs/kdos/05-developer/writing-ports.md#desktop-entries-belong-to-the-port).
