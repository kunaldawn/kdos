## About

The Qt 6 interface to [libaccounts-glib](#port-libaccounts-glib), which KDE's Online Accounts use.

## Flags

- `-after "SUBDIRS -= tests" "INSTALLS -= documentation"` — Without the first, `accountstest` is
  installed in `/usr/bin`. Without the second, `make install` runs doxygen.
