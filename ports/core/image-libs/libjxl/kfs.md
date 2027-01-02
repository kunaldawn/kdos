## About
libjxl is the reference [JPEG XL]{.idx} library, with `cjxl`, `djxl` and a gdk-pixbuf loader.
ffmpeg, ImageMagick, GIMP, Krita, the web engines and KDE's image plugins link it.

## Flags
- `-DJPEGXL_FORCE_SYSTEM_HWY=ON`, `-DJPEGXL_FORCE_SYSTEM_BROTLI=ON`,
  `-DJPEGXL_FORCE_SYSTEM_LCMS2=ON` — Use the ports. The tarball's `third_party/` is empty.
- `-DJPEGXL_ENABLE_SKCMS=OFF`, `-DJPEGXL_ENABLE_SJPEG=OFF` — Their sources are missing too. skcms is
  the default, and lcms2 replaces it.
- `-DJPEGXL_ENABLE_OPENEXR=ON` — Let the programs read and write OpenEXR.
- `-DJPEGXL_ENABLE_JNI=OFF`, `-DJPEGXL_ENABLE_TCMALLOC=OFF` — By default both are built when their
  dependencies happen to be installed.
- `-DJPEGXL_ENABLE_PLUGINS=ON`, `-DJPEGXL_ENABLE_PLUGIN_GDKPIXBUF=ON` — Build the loader, which is
  off by default.
- `-DJPEGXL_ENABLE_PLUGIN_MIME=OFF` — [shared-mime-info](#port-shared-mime-info) already defines
  `image/jxl`.
- `-DCMAKE_REQUIRE_FIND_PACKAGE_GIF=ON` — With `_JPEG` and `_PNG`, stop on a missing library. The
  programs would otherwise lose that format silently.

## Notes
[asciidoc](#port-asciidoc) is in `depends` for the manual pages.
