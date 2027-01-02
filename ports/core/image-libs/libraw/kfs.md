## About
LibRaw decodes [camera raw files]{.idx}: CR3, NEF, ARW, DNG and others. darktable, RawTherapee,
ImageMagick, libvips and libkdcraw link it.

## Flags
- `--enable-openmp` — Use several cores, through gcc's `libgomp`.
- `--enable-jpeg`, `--enable-lcms`, `--enable-zlib` — Read compressed DNG files and apply colour
  profiles.

## Notes
configure drops OpenMP without an error when its test fails. `build.sh` checks `libraw.pc` for
`-fopenmp`; keep that check.

The source is a tag archive without a `configure`, so `build.sh` runs `autoreconf`.
