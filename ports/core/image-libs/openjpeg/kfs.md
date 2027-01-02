## About
OpenJPEG is the [JPEG 2000]{.idx} library, `libopenjp2`, with `opj_compress`, `opj_decompress` and
`opj_dump`. Poppler and MuPDF read the JPEG 2000 images inside PDFs through it, and ImageMagick,
GIMP and libheif link it.

## Flags
- `-DCMAKE_REQUIRE_FIND_PACKAGE_ZLIB=ON` — With `_PNG`, `_TIFF` and `_LCMS2`, stop on a missing
  library. The programs would otherwise lose the format silently.

## Notes
`BUILD_DOC` would install the manual pages, but it also adds the Doxygen reference. `build.sh`
copies the pages itself.
