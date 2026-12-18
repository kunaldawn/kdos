## About
[DB Browser for SQLite]{.idx} (`sqlitebrowser`) is a graphical editor for SQLite database files.
With it you can:

- create and alter tables and indexes;
- browse and edit rows;
- run SQL in an editor that highlights it;
- plot query results;
- import and export CSV and SQL.

It is a Qt 5 application built against the system [sqlite](#port-sqlite).

## Flags
- `-DBUILD_STABLE_VERSION=ON` — Build as a release. Upstream's default is its nightly build, which
  compiles the day of the build into the version string (`BUILD_VERSION`), so two builds of one
  recipe would differ.
- `-DENABLE_TESTING=OFF` — Build no unit tests. This is upstream's default, named.
- `-DFORCE_INTERNAL_QSCINTILLA=ON` — Compile the copy of QScintilla under `libs/qscintilla`.
  Upstream's default prefers a system copy, but the tree's [qscintilla](#port-qscintilla) port is
  built for Qt 6 and this program links Qt 5, so it cannot use that port.
- `-DFORCE_INTERNAL_QCUSTOMPLOT=ON` — Compile the bundled QCustomPlot, the plotting widget, and with
  `-DFORCE_INTERNAL_QHEXEDIT=ON` the bundled QHexEdit, the hex editor for binary cells. Neither is
  a port in the tree. Both are upstream's defaults, named.
- `-Dsqlcipher=OFF` — Link plain SQLite rather than SQLCipher, the encrypting fork, which the tree
  does not carry. This is upstream's default, named. As a result, a database encrypted with
  SQLCipher cannot be opened.

## Notes
Beyond the CMake install, `build.sh` does three things:

- It installs the MIME type for DB4S project files (`.sqbpro`) from `distri/mime`, which the CMake
  install leaves out. A MIME type is the name by which the desktop identifies a kind of file.
- It writes its own `sqlitebrowser.desktop` over upstream's, associating the program with SQLite
  files and project files. A `.desktop` file is the entry that describes a program to the
  application menu and the file manager.
- It checks that the program and its 256-pixel icon were installed.
