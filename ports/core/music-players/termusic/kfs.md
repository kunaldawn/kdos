## About

[termusic]{.idx} is a music player for the terminal. `termusic-server` plays and `termusic` is the
screen; neither works without the other. It has its own library and does not use mpd.

## Flags

- `--features` — Adds Opus through the [opus](#port-opus) port, a playback speed that keeps the
  pitch, faster decoding, and album art on a sixel terminal.
- `LIBCLANG_PATH=/usr/lib` — bindgen loads libclang for the SoundTouch bindings.

## Notes

The source asks for a bundled SQLite. `LIBSQLITE3_SYS_USE_PKG_CONFIG=1`, which the chroot exports,
links the system's instead, and `build.sh` stops when either program does not.

The AWS-LC TLS library is compiled in. It has a line in `/usr/share/kdos/bundled.txt`, so that
`kdos cve` [counts it](../../../../docs/kdos/03-architecture/packaging.md#bundled-copies).
