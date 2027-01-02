## About
libtiff reads and writes [TIFF]{.idx}, the format of scanners and fax software, and installs
`tiffinfo`, `tiffcp`, `tiff2pdf` and others. leptonica, ghostscript, poppler, GIMP and Qt's image
plugins link it.

## Flags
- `-DCMAKE_REQUIRE_FIND_PACKAGE_ZLIB=ON` — This and the five others like it stop the build on a
  missing library. Even set to `ON`, a codec is otherwise left out silently.
- `-Dwebp=OFF` — [libwebp](#port-libwebp) depends on this port, so each would need the other first.
- `-Dlerc=OFF` — LibLerc is not a port.
- `-Dtiff-opengl=OFF` — Build no OpenGL viewer.
- `-Dsphinx=OFF` — Install the manual pages that the release carries ready-made.
- `-Dtiff-tests=OFF` — Build no test programs.

## Notes
The ready-made pages also cover programs that are not installed, `tiffgt` and `thumbnail` among
them. `build.sh` copies a page only when its program is in the package.
