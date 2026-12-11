## About

giflib reads and writes [GIF]{.idx} images. Its library, `libgif`, is linked by libwebp's
`gif2webp`, libjxl, imagemagick, leptonica, gdal, krita and others. The package also installs five
small utilities: `gifbuild`, `giffix`, `giftext`, `giftool` and `gifclrmp`.

## Notes

giflib has no configure script. Instead of running `make` and `make install`, the recipe names the
make targets it wants, and the reason is the documentation. Upstream's `all` target, and with it
`install`, also runs `make -C doc`, which builds the HTML documentation and the manual pages with
`xmlto`.

The targets `build.sh` names leave that step out:

- It builds `shared-lib` and `static-lib`.
- The install targets it names build only the utilities on top of the libraries (`install-bin`
  depends on them).
- `install-man` copies the manual pages for those five utilities and `giflib(7)`, which the release
  already carries in `doc/`.

Nothing is built from the XML sources, so `xmlto` is not a dependency.

The utilities are linked against `libgif.a`, the static library, which is upstream's choice. That
is why the static library is built, and `install-lib` installs it beside the shared one.
