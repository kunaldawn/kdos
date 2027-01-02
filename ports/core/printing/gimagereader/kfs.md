## About

[gImageReader]{.idx} turns a scan, an image, a PDF or a DjVu file into text that you can correct. The
[tesseract](#port-tesseract) engine reads it.

## Flags

- `-D ENABLE_VERSIONCHECK=0` — no question to the project's server at each start.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_QuaZip-Qt6=ON` — otherwise a missing [quazip](#port-quazip) falls back to one for Qt 5.

## Notes

- Upstream guesses a path for Tesseract and PoDoFo when pkg-config cannot find them. `build.sh` reads
  `CMakeCache.txt` and stops instead.
- `build.sh` writes its own desktop entry: upstream's claims images, PDF and HTML.
