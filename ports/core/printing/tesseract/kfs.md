## About

Tesseract reads the text in a picture of a page. [skanpage](#port-skanpage),
[gimagereader](#port-gimagereader) and [ocrmypdf](#port-ocrmypdf) use it. It knows a language only when
its data is installed; [tessdata-eng](#port-tessdata-eng) is English.

## Flags

- `-DTESSDATA_PREFIX=/usr/share` — without it the CMake build looks for languages in the current directory and finds none.
- `-DGRAPHICS_DISABLED=ON` — no debugging display, which needs a Java viewer that is not built.

## Notes

`build.sh` checks `config_auto.h` after configuring, because a missing libtiff, libarchive or curl is
only dropped.
