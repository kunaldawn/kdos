## About

OpenJPEG is the [JPEG 2000]{.idx} codec: the code that compresses images into the JPEG 2000 format
and reads them back. The port installs it as the `libopenjp2` library, with the `opj_compress`,
`opj_decompress` and `opj_dump` tools.

In KDOS, poppler and mupdf decode the JPEG 2000 images inside PDFs through it. imagemagick, gimp,
ghostscript, leptonica, libheif and the web engines link it too.

## Flags

- `-DBUILD_CODEC=ON` — Build the `opj_*` command-line tools. This is upstream's default, named in
  the recipe.
- `-DBUILD_THIRDPARTY=OFF` — Do not build the copies of zlib, libpng, libtiff and lcms2 that the
  source tree carries under `thirdparty/`; the tools link the system libraries instead.
  Upstream's default, named.
- `-DCMAKE_REQUIRE_FIND_PACKAGE_ZLIB=ON` — With `CMAKE_REQUIRE_FIND_PACKAGE_PNG`, `_TIFF` and
  `_LCMS2`, stop the configure when one of the tools' libraries is missing. `opj_compress` and
  `opj_decompress` read and write PNG and TIFF, and apply ICC profiles (descriptions of how a
  device shows colour) through lcms2. Each library is looked up with a `find_package`, CMake's
  command for locating an installed library. When the library is not found, that lookup drops
  the support without an error, which is why the recipe makes each one required.

## Notes

CMake installs the manual pages only under `BUILD_DOC`. The only other thing that option does is
add a `doc` target for the Doxygen HTML reference. `build.sh` leaves it off and copies the three
tool pages and `libopenjp2(3)` from `doc/man` itself.
