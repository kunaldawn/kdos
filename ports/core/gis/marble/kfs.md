## About

Marble is KDE's globe and world atlas, with search, routing and position tracking. The port builds
`marble`, `marble-behaim`, the globe of 1492, and `marble-maps`, for navigation.

## Flags

- `-DBUILD_QT_AND_KDE=OFF` — Builds the KDE program alone. Without [kparts](#port-kparts) it would
  be the plain Qt `marble-qt`.
- `-DWITH_DESIGNER_PLUGIN=OFF` — Builds no Qt Designer plugin.
- `-DWITH_Phonon4Qt6=OFF` — No spoken turn instructions.
- `-DCMAKE_REQUIRE_FIND_PACKAGE_Plasma=ON` — Without [libplasma](#port-libplasma), the World Clock
  widget and the World Map wallpaper drop out in silence.
- `-DWITH_libwlocate=OFF` — Gives no position from Wi-Fi networks; the library is not a port.

## Notes

Marble's option macro carries on when a package is missing. The loop after the configure therefore
checks for gpsd, shapelib, `protoc` (the OpenStreetMap PBF reader) and [krunner](#port-krunner) (the
KRunner plugin).

Behaim and Marble Maps have SVG icons only. The checks after the install stop the build when an icon
that a desktop entry names is missing.

`build.sh` replaces upstream's three desktop entries to add `StartupWMClass`, which is each
program's Wayland app id.
