## About
libwebp is the [WebP]{.idx} library, with `cwebp`, `dwebp`, `gif2webp` and others. The browsers, the
toolkits, ImageMagick and ffmpeg link it. libavif and libheif use its `libsharpyuv`.

## Flags
- `-DWEBP_BUILD_EXTRAS=ON` — Builds two programs that upstream does not install, so the package is
  the same without it.
- `-DWEBP_BUILD_VWEBP=OFF` — Build no viewer; one needs GLUT, and the other follows whether SDL 2 is
  installed.
- `-DWEBP_ENABLE_SWAP_16BIT_CSP=ON` — Write 16-bit pixels low byte first, which is off by default.

## Notes
A missing libpng, libjpeg, libtiff or giflib drops that format from the programs without an error.
Keep all four in `depends`.

The loop at the end checks five sonames. If a bump stops there, a soname has changed: update the
name and rebuild every program that links it.

[libtiff](#port-libtiff) is built without WebP, because this port depends on it.
