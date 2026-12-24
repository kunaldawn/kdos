## About

Palapeli is a jigsaw puzzle game. A slicer plugin cuts a puzzle from any picture. The slicers
give rectangles, classic jigsaw shapes, or the Goldberg slicer's hexagonal, rotrex, cairo and
irregular grids. The pieces move freely on an open table rather than snapping to a grid. Five
puzzles come with the package. It is a Qt 6 and KDE Frameworks application built on
[libkdegames](#port-libkdegames).

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations, the files that hold
  the program's text in other languages. The English-only rule that applies to every package would
  remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

The slicer interface is a library of its own, `libpala`. It is installed with its headers and
CMake package so that a slicer can be built outside the tree. The slicers the package carries are
plugins against it.

The Goldberg slicer's irregular grid runs `qvoronoi` from [qhull](#port-qhull), which is in
`depends` for run time. The slicer starts `qvoronoi` once as it loads, and offers the irregular
grid only when that succeeds. The configure looks for the program and does nothing with the result.

The package defines its own puzzle-file type, `application/x-palapeli-puzzle`, in
`/usr/share/mime/packages/palapeli-mimetypes.xml`, and [shared-mime-info](#port-shared-mime-info)
is a requirement of the configure. Upstream's install step updates the MIME database, the system's
index of file types, only when no `DESTDIR` is set. The build sets `DESTDIR`, so the step writes
nothing into the package, and kpkg regenerates the database when the package is installed (see
[Shared indexes](../../../../docs/kdos/05-developer/writing-ports.md#shared-indexes)).

A KIO thumbnailer plugin previews puzzle files in Dolphin, and a service menu imports them into
the collection.

`KF_SKIP_PO_PROCESSING` stops only `ki18n_install()`, the step that installs the interface
translations. `kdoctools_install()` still builds the handbook in every translated language, and
kpkg's language rule then removes `/usr/share/doc/HTML/<lang>/` from the package.

The desktop entry, the file that lists the game in the application menu, is upstream's
`org.kde.palapeli.desktop`. Plasma matches a window to its entry by the window's Wayland app id.
`KAboutData`, the KDE class in which a program describes itself, derives that id,
`org.kde.palapeli`, from the component name and the `apps.kde.org` home page. The id is therefore
the entry's file name, and Plasma pairs the window with the entry without a `StartupWMClass`.
