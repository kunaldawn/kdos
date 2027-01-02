## About

KImageFormats adds AVIF, HEIF, JPEG XL, JPEG 2000, OpenEXR, camera raw, Krita, Photoshop, GIMP and
other formats to every Qt program. Dolphin's thumbnails use it too.

## Flags

- `-D KIMAGEFORMATS_HEIF=ON` — Off upstream.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Archive=ON` — This and the four like it stop the build on a
  missing library. Upstream drops the format in silence.

## Notes

Nothing can require [libheif](#port-libheif) or [libjxl](#port-libjxl) that way, so keep both in
`depends`. [ghostscript](#port-ghostscript) is run, not linked: without it no EPS file opens.
