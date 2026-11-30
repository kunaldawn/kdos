## About

Tesseract is the optical character recognition (OCR) engine: it reads the text in a scanned or
photographed page. It installs the `tesseract` command and the `libtesseract` library that
[skanpage](#port-skanpage) and [gimagereader](#port-gimagereader) recognise text with. It
recognises a language only when that language's trained data is installed; [tessdata-eng](#port-tessdata-eng)
provides English.

## Flags

- `-DTESSDATA_PREFIX=/usr/share` — The directory whose `tessdata` holds the language files,
  compiled into the library through `config_auto.h`. The autotools build defines it from
  `datadir`; the CMake build defines it only when this is passed, and the library otherwise looks
  for its languages in `./`, so with `TESSDATA_PREFIX` unset in the environment
  `tesseract --list-langs` lists none and gImageReader has no language to recognise. After the
  configure, `build.sh` checks `config_auto.h` for this define and for the libtiff, libarchive and
  curl ones, and stops if any is missing.
- `-DGRAPHICS_DISABLED=ON` — Compile out ScrollView, the debugging display that opens a TCP
  connection to a separate Java viewer, `ScrollView.jar`, to draw the page analysis. The CMake
  build does not build that viewer and nothing in the tree ships it.
