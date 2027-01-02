## About
Exiv2 reads and writes image [metadata]{.idx}: EXIF, IPTC and XMP. Gwenview, digiKam, darktable,
GIMP and others link it.

## Flags
- `-DEXIV2_ENABLE_INIH=ON` — Read a `.exiv2` file that names more lenses. [inih](#port-inih) is not
  a required find, so keep it in `depends`.
- `-DEXIV2_ENABLE_WEBREADY=OFF`, `-DEXIV2_ENABLE_CURL=OFF` — Open local files only, never a URL
  given as a path.
- `-DEXIV2_ENABLE_EXTERNAL_XMP=OFF` — Use the XMP toolkit in the source.
