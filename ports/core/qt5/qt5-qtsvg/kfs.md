## About
Qt SVG draws SVG pictures for Qt 5 programs. SVG is a file format for drawings made of shapes
rather than pixels, and the module renders its SVG Tiny 1.2 profile. It provides:

- the `QSvgRenderer` and `QSvgWidget` classes of the QtSvg library;
- two plugins through which every Qt 5 program reads SVG without asking for it: the image format
  plugin behind `QImage` and the icon engine behind `QIcon`.

Without this port a Qt 5 program draws no SVG icon from a theme.

## Notes
The build is qmake's plain shape. `/usr/lib/qt5/bin/qmake` writes the makefiles from the module's
`.pro` project files. It reads the install paths and compiler flags from the mkspec (qmake's file
of build settings) of [qt5-qtbase](#port-qt5-qtbase). `INSTALL_ROOT` stages the install: `make`
copies the files under that directory rather than into the running system.

The module is at `qt5-qtbase`'s version. It compiles against Qt's private headers
(`core-private`, `gui-private` and `widgets-private`), which carry no promise from one Qt release
to the next.
