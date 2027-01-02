## About
giflib reads and writes [GIF]{.idx} images. libwebp, libjxl, imagemagick and krita are among those
that link it.

## Notes
Do not run `make all` or `make install`. Both build the documentation with `xmlto`, which is not a
dependency. The targets in `build.sh` install the manual pages that the release carries.

The five programs link `libgif.a`, so the static library must be built.
