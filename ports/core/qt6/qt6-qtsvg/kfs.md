## About
Qt SVG draws SVG Tiny 1.2 pictures for Qt 6 programs. SVG is a file format that describes a
drawing as shapes rather than as pixels, so the drawing stays sharp at any size.

The port provides:

- The `QSvgRenderer` and `QSvgWidget` classes, in the QtSvg and QtSvgWidgets libraries.
- The two plugins through which every Qt 6 program reads SVG without asking for it: the image
  format plugin behind `QImage`, and the icon engine behind `QIcon`.

Without this port a Qt 6 program draws no SVG icon from a theme, and Qt Quick's `VectorImage`
item is not built.

## Notes
Like every Qt 6 module but `qt6-qtbase`, this port passes no install paths of its own and is
built with the shape every module shares (see
[How Qt 6 is built](../../../../docs/kdos/05-developer/writing-ports.md#how-qt-6-is-built)).
