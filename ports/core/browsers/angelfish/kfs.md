## About

Angelfish is KDE's web browser for phones and the desktop, on
[qt6-qtwebengine](#port-qt6-qtwebengine), with an ad blocker and web apps: a page that opens in a
window of its own from the application menu.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_Corrosion=ON` — Without [corrosion](#port-corrosion) upstream
  builds the browser with no ad blocker, and only a configure line says so.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6QQC2DesktopStyle=ON` — Without
  [qqc2-desktop-style](#port-qqc2-desktop-style) the browser draws Qt's plain controls.
- `-D CMAKE_DISABLE_FIND_PACKAGE_Qt6Feedback=ON` — Leaves out vibration on touch; the module is not
  a port.

## Notes

- The ad blocker is Rust, so the port carries a vendor bundle. Cargo runs in `src/rs/adblock` and
  finds the bundle's configuration by walking up, so `build.sh` unpacks the bundle at the top of the
  tree.
- The crates are linked into the program: a bump that changes them may change the `license` key too.
- [qt6-qt5compat](#port-qt6-qt5compat) and [purpose](#port-purpose) are run-time QML modules; the
  build does not miss them.
