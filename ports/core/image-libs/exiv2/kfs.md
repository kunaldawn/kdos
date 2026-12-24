## About

Exiv2 reads and writes image [metadata]{.idx}, the information stored inside a picture file beside
the picture itself. The formats are EXIF, IPTC and XMP, and they hold the date, camera, lens and
position a camera writes into every photo. Exiv2 is a C++ library and the `exiv2` command. In KDOS,
gimp, darktable, digikam, krita, gwenview, rawtherapee, qgis and gexiv2 link it.

## Flags

- `-DEXIV2_ENABLE_XMP=ON` — Build XMP support from the copy of the XMP toolkit in the source
  tree's `xmpsdk/`, which parses through expat. `-DEXIV2_ENABLE_EXTERNAL_XMP=OFF` is the other half
  of the same choice: the two options are mutually exclusive.
- `-DEXIV2_ENABLE_PNG=ON` — With `_BMFF`, `_BROTLI`, `_VIDEO` and `_LENSDATA`, read metadata in
  more kinds of file and include the Nikon lens table. The kinds are PNG (through zlib), ISO base
  media files such as HEIF, AVIF, CR3 and JPEG XL (whose compressed boxes need brotli), and video
  containers. All of these are upstream's defaults, and the recipe names them anyway.
- `-DEXIV2_ENABLE_INIH=ON` — Read a `.exiv2` configuration file through the [inih](#port-inih)
  port. Exiv2 looks for the file in the working directory, or else in the home directory, and the
  file can name lenses the built-in tables do not know. The build looks inih up without requiring
  it, so inih is in `depends`.
- `-DEXIV2_ENABLE_NLS=OFF` — Build no message catalogues, the files that hold a program's messages
  in other languages.
- `-DEXIV2_ENABLE_WEBREADY=OFF` — With `-DEXIV2_ENABLE_CURL=OFF`, build no HTTP access. The
  library opens only local files, never a URL handed to it as a path.
- `-DEXIV2_BUILD_DOC=OFF` — With `_SAMPLES` and `_UNIT_TESTS` off, build no API documentation,
  sample programs or tests.
- `-DEXIV2_BUILD_EXIV2_COMMAND=ON` — Build the `exiv2` program. This is upstream's default, named
  in the recipe.
