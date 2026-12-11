## About

Kapman is KDE's Pac-Man clone. You eat every pill in the maze, use the energisers to turn on the
ghosts, and move up through the levels. Its mazes and characters are SVG themes (sets of vector
images) drawn through Qt SVG, and its sounds play through [libkdegames](#port-libkdegames)'s
OpenAL player.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations, the files that show
  the menus and messages in other languages. KDOS's English-only rule applies to every package
  and would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
  The handbook is a separate matter: `kdoctools_install()` still builds it in every translated
  language, and kpkg's language rule removes `/usr/share/doc/HTML/<lang>/` from the package.
- `-D CMAKE_DISABLE_FIND_PACKAGE_7Zip=ON` — Tells CMake not to look for 7-Zip, so the build
  compresses the theme SVGs to SVGZ with gzip. Upstream's `cmake/InternalMacros.cmake` uses
  7-Zip's `7zz` whenever it finds one and otherwise requires gzip. [7zip](#port-7zip) is built in
  an earlier phase, so without the switch the package would follow whatever the build root holds.
  gzip runs with `-n`, which writes no file name or time stamp into the SVGZ files.

## Notes

The window's Wayland app_id, the name by which the desktop tells which application a window
belongs to, is `org.kde.kapman`. `KAboutData` builds that desktop file name from the component
name and its organisation domain, `kde.org`. The desktop entry, the file that puts Kapman in the
application menu, has the same file name, and upstream's entry sets no `StartupWMClass`. The task
manager therefore pairs the window with its entry without a patch.
