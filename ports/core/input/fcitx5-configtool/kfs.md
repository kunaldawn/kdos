## About

The Input Method page of System Settings, for [fcitx5](#port-fcitx5).

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DBusAddons=ON`,
  `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6WindowSystem=ON` — Without both, each start of
  `fcitx5-config-qt` opens another window.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6Svg=ON` — Without it the icons are blank.

## Notes

configure needs [libX11](#port-libX11) and [libxkbfile](#port-libxkbfile) whatever is built.
Warnings about `KDE_INSTALL_*` directories are harmless.
