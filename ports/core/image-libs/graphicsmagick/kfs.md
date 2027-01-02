## About
[GraphicsMagick]{.idx} is an image library and the `gm` command. KDOS has it for Magick++: Octave's
`imread` and `imwrite` need the ImageMagick 6 API, which [imagemagick](#port-imagemagick) dropped.
Inkscape, timg and xastir link it too.

## Flags
- `LDFLAGS=` — configure writes `LDFLAGS` into `GraphicsMagick.pc`. The tree's linker flags go to
  `make` instead.
- `--enable-openmp` — Use several cores.
- `--with-quantum-depth=16` — Keep 16 bits per sample. The default is 8, which cuts Octave's
  `uint16` images.
- `--with-magick-plus-plus` — Build the C++ library that Octave links.
- `--without-perl` — Build no Perl binding.
- `--without-fpx`, `--without-wmf`, `--without-trio` — None is a port.

## Notes
Every other `--with-` only asks for a library. A missing one drops its format without an error, so
keep them all in `depends`.

The `readelf` checks stop a build without OpenMP or JasPer, which configure would also drop
silently. The `test` lines do the same for Magick++.
