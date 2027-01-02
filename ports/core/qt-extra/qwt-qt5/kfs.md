## About

This is [Qwt](#port-qwt) for Qt 5, from the same source as the Qt 6 port.
[gnuradio](#port-gnuradio)'s `gr-qtgui` links it.

## Flags

- `QMAKE_CFLAGS_RELEASE="$CFLAGS"` — This and the two beside it put the tree's compiler and linker
  flags in place of Qt's.

## Patches

- `10_install_paths.patch` — Installs under `/usr` instead of `/usr/local/qwt-<version>`.
- `20_fix_rpath.patch` — Removes the library path compiled into the Designer plugin.
- `30_multibuild.patch` — Names the library `libqwt-qt5` and puts the plugin and the qmake files under `/usr/lib/qt5`.
- `40_headers_per_qt.patch` — Puts the headers in `include/qwt-qt5`, because the Qt 6 build owns `include/qwt`.

## Notes

Bump it together with [qwt](#port-qwt): the archive and the first three patches are the same.
