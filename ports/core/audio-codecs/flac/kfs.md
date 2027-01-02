## About

[FLAC]{.idx} is the lossless audio codec: `libFLAC`, `libFLAC++`, `flac` and `metaflac`.
[libsndfile](#port-libsndfile), [gst-plugins-good](#port-gst-plugins-good),
[audacity](#port-audacity) and [chromium](#port-chromium) read and write `.flac` files through it.

## Flags

- `-flto=auto` — Link-time optimisation, for
  [a hot library](../../../../docs/kdos/05-developer/writing-ports.md#every-port).
- `-frandom-seed=flac` — Gives the LTO sections the same names on every build, so the objects are
  reproducible.
- `AR=gcc-ar` — With `NM` and `RANLIB`, indexes the LTO objects in flac's internal archives.

## Notes

- With binutils' own `ar` and `nm` the internal archives have an empty index, and the link of `flac`
  fails on every symbol in them.
- configure only warns, and builds without Ogg FLAC, when [libogg](#port-libogg) is missing.
