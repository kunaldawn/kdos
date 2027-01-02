## About
Brotli is Google's compression format, used by HTTP (`br`) and by WOFF2 fonts. [curl](#port-curl),
[freetype2](#port-freetype2), [qt6-qtbase](#port-qt6-qtbase) and the browsers link it. The Python
module `brotli` is for [fonttools](#port-fonttools), [calibre](#port-calibre) and
[yt-dlp](#port-yt-dlp).

## Notes
`build.sh` builds the source twice: CMake for the libraries and the command, `setup.py` for the Python
module. The module compiles the C sources into itself. Setting `USE_SYSTEM_BROTLI` would link the
libraries instead, and needs the `pkgconfig` Python module, which is not in `depends`.
