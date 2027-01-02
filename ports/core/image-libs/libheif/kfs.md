## About
libheif reads and writes [HEIF]{.idx}, the format of phone photos (HEIC) and of AVIF. It comes with
the `heif-*` programs and a gdk-pixbuf loader. GIMP, digiKam, Krita, ImageMagick and KDE's image
plugins open HEIC through it.

## Flags
- `-DWITH_LIBDE265=ON`, `-DWITH_X265=ON`, `-DWITH_DAV1D=ON`, `-DWITH_SvtEnc=ON` — Read and write
  HEIC and AVIF.
- `-DWITH_OpenH264_DECODER=ON`, `-DWITH_JPEG_DECODER=ON`, `-DWITH_OpenJPEG_DECODER=ON` — Read H.264,
  JPEG and JPEG 2000 inside HEIF.
- `-DWITH_X264=OFF` — A choice: [x264](#port-x264) is a port, but this library writes no H.264.
- `-DWITH_FFMPEG_DECODER=OFF` — A second HEVC decoder, and [ffmpeg](#port-ffmpeg) is built later.
- `-DWITH_AOM_DECODER=OFF`, `-DWITH_RAV1E=OFF`, `-DWITH_KVAZAAR=OFF`, `-DWITH_UVG266=OFF`,
  `-DWITH_VVDEC=OFF`, `-DWITH_VVENC=OFF`, `-DWITH_OPENJPH_ENCODER=OFF` — None of these libraries is
  a port.
- `-DWITH_UNCOMPRESSED_CODEC=ON` — Support uncompressed images, which is off by default.
- `-DWITH_HEADER_COMPRESSION=ON`, `-DWITH_LIBSHARPYUV=ON` — Read compressed metadata, and convert
  colour better.
- `-DWITH_EXAMPLE_HEIF_VIEW=OFF` — By default a viewer is built whenever SDL 2 is installed.

## Notes
A codec whose library is missing prints `not found` and is left out. Keep every codec library in
`depends`.
