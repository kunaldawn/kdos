## About

libaccounts-qt lets Qt programs use [libaccounts-glib](#port-libaccounts-glib), the database of
online accounts. It is a binding: it offers the same database as the Qt classes
`Accounts::Manager`, `Account`, `Provider`, `Service` and `AccountService`.

It is built against Qt 6. It installs `libaccounts-qt6`, its headers under
`/usr/include/accounts-qt6`, and the `AccountsQt6` CMake package that KDE's kaccounts-integration
finds.

## Flags

- `-after "SUBDIRS -= tests" "INSTALLS -= documentation"` — Two assignments that qmake, Qt's
  build tool, applies after it has read the project files. The first drops the `tests`
  subdirectory, whose `accountstest` program would otherwise be built and installed into
  `/usr/bin`. The second drops the documentation target, which runs doxygen during
  `make install`.

## Notes

The library name, the pkg-config file and the CMake package all carry `QT_MAJOR_VERSION`, the
major version of the Qt in use. The release therefore builds for Qt 6 under `qmake6` with no
patch.
