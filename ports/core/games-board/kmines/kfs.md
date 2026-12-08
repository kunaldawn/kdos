## About

KMines is KDE's minesweeper. It plays on a themed board at preset or custom sizes, and it is built
on [libkdegames](#port-libkdegames).

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the interface translations in `po/`, because the
  image is English only (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-D CMAKE_DISABLE_FIND_PACKAGE_7Zip=ON` — Tells CMake not to look for 7-Zip, so the theme SVGs
  are compressed to SVGZ with gzip. SVG is a vector image format, and SVGZ is an SVG file
  compressed with gzip. Upstream's `cmake/InternalMacros.cmake` uses 7-Zip's `7zz` whenever it
  finds one and otherwise requires gzip. [7zip](#port-7zip) is built in an earlier phase, so
  without the switch the package would follow whatever the build root holds. gzip runs with `-n`,
  which writes no file name or time stamp into the SVGZ files.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON` — Requires [kdoctools](#port-kdoctools) for the
  handbook, the game's manual. Upstream builds the handbook only when it finds kdoctools.

## Notes

The desktop entry, the file that lists the game in the application menu, is KDOS's own, written
over upstream's. Its `StartupWMClass` is `org.kde.kmines`. That is the desktop file name
KAboutData sets and the window's Wayland app_id, the name a window gives the desktop to say which
application it belongs to. The task manager can therefore match the window to its entry.
