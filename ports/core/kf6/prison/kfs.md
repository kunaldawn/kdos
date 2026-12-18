## About

Prison draws and reads barcodes. It has two libraries:

- `KF6Prison` generates QR codes, Data Matrix, Aztec, PDF417, Code 39, Code 93, Code 128 and
  EAN-13 barcodes as images. It comes with a QML module, `org.kde.prison`, for Qt Quick programs
  (programs whose interface is written in QML, Qt's interface language).
- `KF6PrisonScanner` reads barcodes from a camera's video frames. It has its own CMake package,
  the set of files through which another program's build finds the library.

Spectacle's QR code scanning, the clipboard applet's QR code and [merkuro](#port-merkuro) use it.

## Flags

- `-D WITH_DMTX=ON` — Generate Data Matrix barcodes, through [libdmtx](#port-libdmtx). This is
  upstream's default. When it is on, the configure step (where CMake checks what the build needs)
  requires libdmtx.
- `-D WITH_ZXING=ON` — Read barcodes, and generate PDF417 ones, through
  [zxing-cpp](#port-zxing-cpp). This is upstream's default. When it is on, the configure requires
  ZXing.
- `-D WITH_QUICK=ON` — Build the QML module. This is upstream's default. When it is on, the
  configure requires Qt Quick from [qt6-qtdeclarative](#port-qt6-qtdeclarative).
- `-D WITH_MULTIMEDIA=ON` — Build `KF6PrisonScanner`, which takes its frames from Qt Multimedia's
  video sink. This is upstream's default. When it is on, the configure requires
  [qt6-qtmultimedia](#port-qt6-qtmultimedia).

## Notes

QR codes come from [qrencode](#port-qrencode). The configure requires it and has no switch to
turn it off.

The scanner has a CMake package of its own, `KF6PrisonScanner`. `KF6PrisonConfig.cmake` loads that
package as well for a program that asks for `KF6Prison` below version 6.31, so such a program
finds the `KF6::PrisonScanner` target where it looks for it.

The source carries no translations, so the recipe has no `KF_SKIP_PO_PROCESSING`.
