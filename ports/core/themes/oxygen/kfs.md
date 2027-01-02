## About

Oxygen is KDE's look from the KDE 4 years: a widget style, window decoration, cursors, colour
schemes and global themes. Nothing in KDOS selects it; you can choose it in System Settings.

## Flags

- `-D BUILD_QT5=OFF` — Upstream builds a Qt 5 style by default, which needs KDE Frameworks 5.
  [qt5ct](#port-qt5ct) themes Qt 5 programs instead.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_XCB=ON` — Requires [libxcb](#port-libxcb), for Qt programs under
  Xwayland. Upstream drops that code in silence.
