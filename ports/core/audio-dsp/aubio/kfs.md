## About

aubio is a library for [audio labelling]{.idx}: it finds onsets, pitch, beats and tempo in a sound
file or a live stream. [ardour](#port-ardour) and [minuet](#port-minuet) link it. The package also
has its command-line tools, such as `aubiopitch`.

## Flags

- `WAFDIR`, `WAF` — run the separate waf release that the recipe fetches, because the bundled one
  imports Python's `imp`, which Python 3.12 removed.
- `-g0` — the `wscript` adds `-g` to `CFLAGS` even in a release build; this cancels it.
- `--disable-jack` — the tools read and write files only.
- `--disable-avcodec` — the FFmpeg reader is written for an older FFmpeg API than the port's.
- `--enable-fftw3f` — use FFTW instead of the bundled Ooura FFT.
- `--enable-sndfile`, `--enable-samplerate` — named, so that a missing library stops the build.
- `--enable-examples` — build the command-line tools, which aubio calls examples.

## Patches

- `waf-2.1.0-compat.patch` — Gives the `wscript`'s `--with-target-platform` option `type=str` instead of `type='string'`, which waf 2.1.0 and later refuse.

## Notes

waf reads the switches again at build and at install time, and a switch given only to `configure`
goes back to its default. Keep `$OPTS` on all three lines.
