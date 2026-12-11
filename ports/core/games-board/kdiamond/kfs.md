## About

KDiamond is a match-three game. You swap two neighbouring diamonds to make a line of three or more
of one colour, and you can play against the clock or without one. Game events are notifications,
so you set their sounds in the game's Configure Notifications dialog.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations, the files that hold
  the program's text in other languages. KDOS packages are English-only, and that package-wide
  rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
  `kdoctools_install()` still builds the handbook in every translated language, and kpkg's
  language rule removes `/usr/share/doc/HTML/<lang>/` from the package.
- `-D CMAKE_DISABLE_FIND_PACKAGE_7Zip=ON` — Tells CMake not to look for 7-Zip, so the theme SVGs
  are compressed to SVGZ with gzip. SVG is a vector image format, and SVGZ is an SVG file
  compressed with gzip. Upstream's `cmake/InternalMacros.cmake` uses 7-Zip's `7zz` whenever it
  finds one and otherwise requires gzip. [7zip](#port-7zip) is built in an earlier phase, so
  without the switch the package would follow whatever the build root holds. gzip runs with `-n`,
  which writes no file name or time stamp into the SVGZ files.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON` — Makes CMake treat KF6DocTools as required.
  It comes from [kdoctools](#port-kdoctools) and builds the handbook, and upstream looks for it as
  optional. With the flag, a missing one stops the configure step instead of leaving the handbook
  out.

## Notes

The game has three events: removing a line, a move, and the end of a game. Each is set to play a
sound and nothing else. [knotifications](#port-knotifications) plays the sound through
[libcanberra](#port-libcanberra). If you turn on a popup in the dialog, it goes to the session's
notification server.

The two stone sounds are files the package installs under `/usr/share/sounds`. The game-over sound
is the sound-theme name `game-over-winner`, which the session's theme,
[ocean-sound-theme](#port-ocean-sound-theme), carries.

The window's Wayland app_id is `org.kde.kdiamond`. An app_id is the name a window reports for its
application, and the task manager uses it to find the window's desktop entry, the file that gives
a program its menu name and icon. `KAboutData` builds that desktop file name from the component
name and its organisation domain, `kde.org`. The desktop entry's file has the same name, and
upstream's entry sets no `StartupWMClass`, so the task manager pairs the window with its entry
without a patch.
