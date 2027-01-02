## About

Dolphin is KDE's file manager and the one KDOS uses. It is built on KDE Frameworks 6.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Baloo=ON`, `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6BalooWidgets=ON` —
  Without both, the information panel, the metadata columns and indexed search drop out with a
  warning.
- `-D CMAKE_DISABLE_FIND_PACKAGE_PackageKitQt6=ON` — PackageKit is not a port; do not pick up a
  stray copy.

## Notes

- **[konsole](#port-konsole) and [kio-extras](#port-kio-extras)** are needed at run time, for the
  terminal panel and the thumbnails. The build does not check for them.
- **[musl-fts](#port-musl-fts)** gives the folder size counter its `fts` calls, which musl lacks.
- **`/usr/lib/systemd`** is deleted, because the install puts a unit there and kpkg refuses it.
