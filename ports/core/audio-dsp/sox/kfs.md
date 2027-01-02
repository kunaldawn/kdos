## About

[SoX]{.idx} converts audio between formats and runs it through effects, from the command line:
`sox`, `play`, `rec` and `soxi`. [k3b](#port-k3b) and [mlt](#port-mlt) link its library, and
[kajongg](#port-kajongg) runs `sox`.

## Flags

- `-Wno-implicit-function-declaration` — with the four beside it, lets sources older than GCC 14
  compile; see
  [Newer-compiler diagnostics as errors](../../../../docs/kdos/05-developer/build-troubleshooting.md#newer-compiler-diagnostics-as-errors).
- `--with-ladspa` — build the effect that runs LADSPA plug-ins, which it finds at run time.
- `--with-gsm=yes` — use the `gsm` port, not the copy in the source.
- `--with-mp3=yes`, and the others with `=yes` — link the format's library, and stop if it is
  missing.
- `--without-amrwb`, `--without-amrnb` — opencore-amr is not a port.
- `--without-ao`, `--without-pulseaudio` — ALSA already reaches PipeWire.

## Patches

- `musl-rewind-pipe.patch` — Uses the `NO_REWIND_PIPE` fallback in `src/formats.c` instead of an `#error`: sox rewinds a pipe through the C library's `FILE`, which musl keeps opaque.

## Notes

- `--with-libltdl` does not fail when `ltdl.h` is missing. It turns itself off, and the LADSPA
  effect goes with it.
- sox cannot detect the format of audio on a pipe here. Name it: `cat x.wav | sox -t wav - …`.
