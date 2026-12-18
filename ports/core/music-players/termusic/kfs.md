## About

[termusic]{.idx} is a music player for the terminal, drawn with ratatui. It is two programs:

- `termusic-server`, the daemon (a program that runs in the background), owns the audio device and
  the playback queue.
- `termusic`, the interface, talks to the daemon over gRPC, a protocol for one program to call
  functions in another.

The port ships both, because shipping only the interface would give a player that starts and
cannot play. termusic keeps its own library database and knows nothing about mpd, so the two
stacks do not meet.

The recipe writes a terminal desktop entry for it, the file that puts a program in the application
menu and here opens it in a terminal. The entry is named Termusic, the project's name, so that
Start and Discover tell it apart from the other music players by name.

## Flags

- `--features` — Add four features to the symphonia backend. A feature is an optional part of a
  Rust crate (library) that is chosen at build time. `termusic-server/rusty-libopus` is an Opus
  decoder, which symphonia lacks, linked against the [opus](#port-opus) port.
  `termusic-server/rusty-soundtouch` changes playback speed without a pitch shift, through the
  SoundTouch library the `soundtouch` crate compiles from its bundled sources.
  `termusic-server/rusty-simd` turns on symphonia's SIMD decode paths, which use the processor's
  vector instructions. `termusic/cover-viuer-sixel` shows album art on a sixel terminal, beside
  the kitty and iTerm protocols that are the interface's defaults. symphonia, a pure-Rust decoder,
  is always compiled in. The GStreamer and libmpv backends are the server's `gst` and `mpv`
  features, and the server's default feature set is empty, so neither is built. A workspace root
  takes features as `crate/feature`, which is why each name carries a prefix.
- `LIBCLANG_PATH=/usr/lib` — Tell bindgen where libclang is. bindgen generates the SoundTouch
  bindings, the Rust declarations for that C++ library, at build time, and it loads libclang to do
  it. `clang` is a dependency for this.

## Notes

The crates come from the vendor bundle, `termusic-vendor-<version>.tar.xz`, an archive that holds
their source so the build needs no network. It is pinned with its own `sha256 =` line and unpacked
at the top of the tree. cargo, Rust's build tool, builds `--frozen --offline` from it (see
[Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring)).

The workspace asks for rusqlite's `bundled` SQLite, a copy of SQLite compiled into the program.
The chroot exports `LIBSQLITE3_SYS_USE_PKG_CONFIG=1`, which makes libsqlite3-sys link the system
library anyway (see
[rust](../../../../docs/kdos/05-developer/writing-ports.md#rust)).
`build.sh` then checks with `readelf` that both binaries NEED `libsqlite3.so.0`, which is how a
binary records a shared library it loads. A build that fell back to the bundled copy stops
instead of shipping it.

Its network code uses rustls, a TLS library written in Rust, with the default AWS-LC provider,
compiled in by `aws-lc-sys`. That copy is listed in `/usr/share/kdos/bundled.txt` for `kdos cve`,
see
[Bundled copies](../../../../docs/kdos/03-architecture/packaging.md#bundled-copies).
