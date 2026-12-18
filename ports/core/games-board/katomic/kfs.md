## About

KAtomic is a KDE puzzle game in the manner of Sokoban. Atoms slide across the board until they
hit a wall, and you arrange them into the molecule shown. It is built on
[libkdegames](#port-libkdegames).

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the interface translations in `po/`, the files
  that show the menus and messages in other languages; the image is English only (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON` — Makes CMake stop with an error when it cannot
  find [kdoctools](#port-kdoctools), which upstream otherwise treats as optional: it builds the
  handbook only when it finds kdoctools.

## Notes

The desktop entry, the file that puts the game in the application menu, is KDOS's own, written
over upstream's. Its `StartupWMClass` is `org.kde.katomic`. That is both the desktop file name
KAboutData sets and the window's Wayland app_id, the name a window reports to the desktop, so the
task manager can match the window to its entry.
