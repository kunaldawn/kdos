## About
[Qwt]{.idx}, Qt Widgets for Technical Applications, is a library of plot, dial, slider, thermometer
and scale widgets for Qt programs. A widget is a ready-made part of a window that a program places
and fills with its own data.

This port builds Qwt for Qt 6. It installs:

- the library, as `libqwt-qt6`;
- its headers, in `/usr/include/qwt`;
- its Qt Designer plugin;
- its qmake feature files, so a qmake project can say `CONFIG += qwt`.

[qgis](#port-qgis) links it. The Qt 5 build is the separate [qwt-qt5](#port-qwt-qt5) port, from
the same source, and the two install side by side.

## Flags
- `QMAKE_CFLAGS_RELEASE="$CFLAGS"` — with `QMAKE_CXXFLAGS_RELEASE` and `QMAKE_LFLAGS_RELEASE` on
  the qmake line: these replace the release compiler and linker flags of Qt 6's mkspec (the
  per-platform build settings qmake reads) with the tree's own, so the library is compiled and
  linked like every other port.

## Patches
- `10_install_paths.patch` — sets where Qwt installs: the prefix becomes `/usr` in place of upstream's `/usr/local/qwt-<version>`, the headers go to `include/qwt`, the documentation goes to `share/doc/qwt`, and the Designer plugin and the qmake feature files move under `lib`.
- `20_fix_rpath.patch` — removes the line of `designer/designer.pro` that compiles the library's install directory into the Designer plugin as an `RPATH`, a search path for libraries stored inside a binary. The library is in `/usr/lib`, where the loader (the part of the system that finds a program's libraries when it starts) looks anyway.
- `30_multibuild.patch` — names the library after the Qt it is built for, `libqwt-qt6` with the soname (the name a program records for the library it was linked against) `libqwt-qt6.so.<major>.<minor>`, everywhere it is built and linked. It also puts the Designer plugin and the feature files under that Qt's own directories, `/usr/lib/qt6/plugins/designer` and `/usr/lib/qt6/mkspecs/features`. This is what lets this port and `qwt-qt5` install together.

## Notes
`build.sh` ends by checking that `libqwt-qt6.so` and `/usr/include/qwt/qwt_plot.h` are in the
package. If the patched names or paths did not take, the check fails and so does the build.

Upstream's `qwtconfig.pri` turns on its examples, playground and tests, so the build compiles
them. None of them is installed.
