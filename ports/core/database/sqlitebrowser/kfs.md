## About

[DB Browser for SQLite]{.idx} is a graphical editor for SQLite files. It is a Qt 5 application.

## Flags

- `-DBUILD_STABLE_VERSION=ON` — upstream's default compiles the date into the version, so two builds would differ.
- `-DFORCE_INTERNAL_QSCINTILLA=ON` — the [qscintilla](#port-qscintilla) port is built for Qt 6.

## Notes

`build.sh` writes its own desktop entry over upstream's, and installs the type of project files, which
upstream's install leaves out. A database encrypted with SQLCipher does not open: that is not a port.
