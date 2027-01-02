## About
GD is a C library for drawing images in code and for reading and writing PNG, JPEG, GIF, WebP, TIFF,
HEIF and AVIF. gnuplot, graphviz, libgphoto2 and TeX Live use it.

## Flags
- `--enable-gd-formats` — Build GD's own file formats, which are off by default.
- `--with-webp`, `--with-tiff`, `--with-heif`, `--with-avif`, `--with-freetype`, `--with-fontconfig`
  — Stop on a missing library. By default the format is left out.
- `--with-raqm` — Lay out right-to-left and complex text through [libraqm](#port-libraqm).
- `--with-liq` — Reduce colours with [libimagequant](#port-libimagequant), not GD's own code.
- `--without-xpm` — [libXpm](#port-libXpm) is a port but not in `depends`.
- `ax_cv_c_openmp=unknown` — Keep `-fopenmp` out of the link with libimagequant.

## Patches
- `heif-stride.patch` — Asks libheif for the row length. Without it, every HEIF read and write fails
  with "gd-heif cannot get image plane".
