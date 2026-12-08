## About

KMahjongg is KDE's Mahjong solitaire. You match free tiles in pairs until the board is clear. Its
tile sets and backgrounds come from [libkmahjongg](#port-libkmahjongg), and the rest comes from
[libkdegames](#port-libkdegames).

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the interface translations in `po/`, because the
  image is English only (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-D BUILD_DOC=ON` — Builds the handbook, the game's manual. This is upstream's default, and the
  recipe states it by name. `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON` requires
  [kdoctools](#port-kdoctools) for it.

## Notes

The desktop entry, the file that lists the game in the application menu, is KDOS's own, written
over upstream's. Its `StartupWMClass` is `org.kde.kmahjongg`. That is the desktop file name
KAboutData sets and the window's Wayland app_id, the name a window gives the desktop to say which
application it belongs to. The task manager can therefore match the window to its entry.
