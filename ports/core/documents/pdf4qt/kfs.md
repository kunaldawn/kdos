## About
[PDF4QT]{.idx} is a suite of Qt 6 programs for PDF: a viewer, an editor that annotates and signs,
PageMaster for reordering pages, and Diff. It needs [blend2d](#port-blend2d),
[clipper2](#port-clipper2) and [onetbb](#port-onetbb).

## Flags
- `-D PDF4QT_ENABLE_OCR=OFF` — cannot work here: tesseract's CMake file asks for a Leptonica CMake
  package, and the [leptonica](#port-leptonica) port installs none.
- `-D PDF4QT_INSTALL_DEPENDENCIES=OFF` — copies no library into the package; the Qt switch is the same.
- `-D PDF4QT_INSTALL_TO_USR=OFF` — on, it installs into `/usr/usr`.

## Notes
`build.sh` writes its own desktop entries over upstream's, which have no `StartupWMClass`. The LaunchPad's
entry is hidden and claims no PDF files.
