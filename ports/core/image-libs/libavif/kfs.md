## About
libavif reads and writes [AVIF]{.idx}, the image format built on AV1. [dav1d](#port-dav1d) decodes
for it and [svt-av1](#port-svt-av1) encodes. The port includes `avifenc`, `avifdec` and a gdk-pixbuf
loader. The web engines, SDL's image libraries and darktable use it.

## Flags
- `-DFETCHCONTENT_FULLY_DISCONNECTED=ON` — Let CMake download nothing.
- `-DFETCHCONTENT_SOURCE_DIR_LIBARGPARSE="$SRC_ROOT/libargparse-$_argparse"` — Use the recipe's
  second source, where configure would clone it from GitHub.
- `-DAVIF_CODEC_DAV1D=SYSTEM`, `-DAVIF_CODEC_SVT=SYSTEM` — Use the two ports. Every codec is off by
  default.
- `-DAVIF_LIBSHARPYUV=SYSTEM`, `-DAVIF_LIBXML2=SYSTEM` — Better colour conversion, and JPEGs with a
  gain map. Both are off by default.
- `-DAVIF_BUILD_APPS=ON`, `-DAVIF_BUILD_GDK_PIXBUF=ON` — Build the programs and the loader, which
  are off by default.
- `-DAVIF_BUILD_MAN_PAGES=OFF` — The build would run pandoc. `build.sh` makes the pages with
  `lowdown`.

## Notes
On a bump, set `_argparse` to the commit in `AVIF_LIBARGPARSE_GIT_TAG` in
`cmake/Modules/LocalLibargparse.cmake`, and replace the second `sha256 =`.

lowdown does not read pandoc's title line, so `build.sh` passes the title and section with `-M`.
