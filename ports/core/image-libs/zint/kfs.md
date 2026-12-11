## About

Zint encodes barcodes: it turns data into a barcode picture. It covers a wide range of
symbologies (kinds of barcode), from Code 128, EAN and UPC to QR Code, Data Matrix, Aztec and the
postal codes.

The port installs four things: the `libzint` library, the `zint` command, the `libQZint` Qt widget
library, and Zint Barcode Studio, the Qt 6 GUI built on it.

## Flags

- `-DZINT_QT6=ON` — Build the Qt backend and the GUI against Qt 6; `-DZINT_USE_QT=ON` builds them
  at all. Without `ZINT_QT6` the project looks for Qt 5 unless the `CMAKE_PREFIX_PATH` environment
  variable holds a Qt 6 version number such as `6.8.0`. A Qt 6 with a component missing is only a
  status message, and the build goes on without `libQZint` and the GUI.
- `-DZINT_USE_GS1SE=OFF` — Do not look for libgs1encoders, the GS1 Syntax Engine, which is not a
  port. Upstream's default looks for it and links it when found. With the flag off, Zint checks
  GS1 data with its own rules.
- `-DZINT_UNINSTALL=OFF` — Add no `uninstall` target; the package manager removes the files.
- `-DZINT_SHARED=ON` — With `-DZINT_STATIC=OFF`, `-DZINT_FRONTEND=ON` and `-DZINT_USE_PNG=ON`,
  these are upstream's defaults, written out: the shared library only, the `zint` command, and PNG
  output through [libpng](#port-libpng).

## Patches

- `shared-libqzint.patch` — In `backend_qt/CMakeLists.txt`, build libQZint as a shared library instead of a static one, so the GUI and any other Qt program that uses it link one copy.

## Notes

Upstream's CMake installs no desktop entry (the file that describes a program to the desktop) and
no icon. `build.sh` therefore installs the source tree's `zint-qt.png` and writes the entry.

The program sets no desktop file name. Qt's Wayland app id, the name by which a window tells
the desktop which program it belongs to, is then the organisation domain the program sets,
`zint.org.uk`, reversed, before the executable's name. The result is `uk.org.zint.zint-qt`, which
the entry's `StartupWMClass` names.
