## About

OpenBoard is a whiteboard for the classroom. A teacher writes on pages with a pen or a mouse, draws over
PDF files and pictures, and shows the board on a second screen or projector.

## Flags

- `-D QT_VERSION=6` — builds against Qt 6; left empty, upstream takes Qt 5, which is also in the tree
- `-D CMAKE_CXX_STANDARD=23` — poppler's private headers use C++23, and upstream's default is C++17
- `-D CMAKE_REQUIRE_FIND_PACKAGE_QuaZip-Qt6=ON` — without the package upstream only guesses an include directory

## Notes

Raise `release` at every [poppler](#port-poppler) bump, and expect to need a new patch. OpenBoard reads
PDF files through poppler's private C++ classes, `PDFDoc` and `SplashOutputDev`, which change between
releases.

Export to PDF keeps an imported page's text only when the file has a classic cross-reference table. A
file of PDF 1.5 or later can have a cross-reference stream instead, and its pages come out as pictures,
after a warning.

The settings every user starts from are in `/etc/openboard/OpenBoard.config`.
