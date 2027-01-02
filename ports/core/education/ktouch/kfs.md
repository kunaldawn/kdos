## About
KDE's touch-typing tutor, with courses for many keyboard layouts. Its statistics are drawn with
[kqtquickcharts](#port-kqtquickcharts).

## Flags
- `-D WITHOUT_X11=OFF`, `-D CMAKE_REQUIRE_FIND_PACKAGE_X11=ON`,
  `-D CMAKE_REQUIRE_FIND_PACKAGE_XCB=ON` — Build the detection of the active keyboard layout, which
  upstream drops without an error when a library is missing.

## Notes
- The `REQUIRE` switches do not see a missing part of either package. The `readelf` line does: it
  fails the build unless `ktouch` links `libxcb-xkb.so.1`.
- KTouch sets `QT_QPA_PLATFORM=xcb` itself, because it sees no keys under Wayland. It always runs under
  Xwayland.
- `build.sh` writes the menu entry. `StartupWMClass` must stay `org.kde.ktouch`.
