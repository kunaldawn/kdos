## About

Little CMS is a colour-management engine. Its library, `liblcms2`, transforms pixels between
colour spaces by applying ICC profiles, the files that describe how a camera, scanner, screen or
printer renders colour. The port also installs the command-line tools `transicc`, `linkicc`,
`psicc`, `jpgicc` and `tificc`. The last two apply a profile to a whole JPEG or TIFF image. Many
ports link the library, [ffmpeg](#port-ffmpeg), [imagemagick](#port-imagemagick) and
[gst-plugins-bad](#port-gst-plugins-bad) among them.

## Flags

- `--with-jpeg`, `--with-tiff`, `--with-zlib` — Build with [libjpeg-turbo](#port-libjpeg-turbo),
  [libtiff](#port-libtiff) and [zlib](#port-zlib). In lcms2's `configure` these only say "try".
  Each library is probed by its headers and a test link, and a probe that fails sets the library
  aside with no error. `jpgicc` and `tificc` are then left out of the build, since each is built
  only under the matching `HasJPEG` or `HasTIFF` condition.

## Notes

The three switches cannot make `configure` fail, so `build.sh` checks the result itself. After
`configure` it looks in the generated `Makefile` for `LIB_JPEG = -ljpeg`, `LIB_TIFF = -ltiff` and
`LIB_ZLIB = -lz`. Each probe sets its value only on success. When one is missing, `build.sh` stops
the build and names it. A library that disappears from the build therefore fails the port instead
of shipping it without `jpgicc` or `tificc`.
