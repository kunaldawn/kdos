## About

Tesseract is an optical character recognition (OCR) engine: a program that reads the text in a
scanned or photographed page and gives it back as text you can search and copy. The port installs
the `tesseract` command and the `libtesseract` library. In KDOS,
[skanpage](#port-skanpage) and [gimagereader](#port-gimagereader) use that library to recognise
text.

Tesseract recognises a language only when that language's trained data is installed.
[tessdata-eng](#port-tessdata-eng) provides English. An imported `data.tesseract-langs` data pack
links six more languages into the same `/usr/share/tessdata`, one file each (see
[Grafts and data packs](../../../../docs/kdos/03-architecture/packs-and-boxes.md#grafts-and-data-packs)).

## Flags

- `-DTESSDATA_PREFIX=/usr/share` — Names the directory whose `tessdata` folder holds the language
  files. The value is compiled into the library through `config_auto.h`, a header that the
  configure step writes into the build directory. The autotools build defines the value from
  `datadir`; the CMake build, which this recipe uses, defines it only when this flag is passed.
  Without the flag the library looks for its languages in `./`, the directory the program is run
  from. Then, with `TESSDATA_PREFIX` unset in the environment, `tesseract --list-langs` lists
  none and gImageReader has no language to recognise. After the configure, `build.sh` checks
  `config_auto.h` for this define and for the libtiff, libarchive and curl ones, and stops if any
  is missing.
- `-DGRAPHICS_DISABLED=ON` — Compiles out ScrollView, a debugging display. It opens a TCP
  (network) connection to a separate Java viewer, `ScrollView.jar`, which draws the page
  analysis. The CMake build does not build that viewer and nothing in the tree ships it.
