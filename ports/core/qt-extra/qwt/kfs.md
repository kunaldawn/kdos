## About

[Qwt]{.idx} gives Qt 6 programs plots, dials, sliders and scales. [qgis](#port-qgis) links it.
[qwt-qt5](#port-qwt-qt5) is the Qt 5 build of the same source, and the two install side by side.

## Flags

- `QMAKE_CFLAGS_RELEASE="$CFLAGS"` — This and the two beside it put the tree's compiler and linker
  flags in place of Qt's.

## Patches

- `10_install_paths.patch` — Installs under `/usr` instead of `/usr/local/qwt-<version>`, with the headers in `include/qwt`.
- `20_fix_rpath.patch` — Removes the library path compiled into the Designer plugin.
- `30_multibuild.patch` — Names the library `libqwt-qt6` and puts the plugin and the qmake files under that Qt's directories, so that both builds can be installed.
