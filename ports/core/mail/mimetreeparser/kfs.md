## About
A KDE library that takes a mail apart, decrypts it, checks its signature and shows it.
[kleopatra](#port-kleopatra) and [merkuro](#port-merkuro) use its viewers.

## Flags
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6Quick=ON` — without Qt Quick, Merkuro's viewer is left out in silence.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6Widgets=ON` — with the `KF6WidgetsAddons` switch, does the same for
  the viewer that Kleopatra needs.

## Notes
Keep [kirigami](#port-kirigami) and [kirigami-addons](#port-kirigami-addons) in `depends`. The QML viewer
loads them, and configure does not stop without them.
