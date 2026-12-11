## About

Kigo is KDE's Go board game. Kigo itself draws the board and the stones. A separate engine
process plays the computer's moves, scores the game and gives hints. Kigo speaks the Go Text
Protocol (GTP) to that engine, and [gnugo](#port-gnugo) is the engine by default.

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

## Notes

The engine is a run-time dependency only: Kigo needs it to play, not to build. The configure step
looks for `gnugo` quietly and builds the same program whether it finds one or not. The default
engine command, `gnugo --mode gtp`, is resolved on `PATH`, the list of directories searched for
programs, when Kigo first reads its configuration. Without an engine Kigo cannot start a game.
[gnugo](#port-gnugo) is in `depends` for that reason. You can name any other GTP engine in the
settings instead.

Get More Games, through [knewstuff](#port-knewstuff), downloads game records from the KDE store
only when the player asks. KNewStuff is a requirement of the configure step, and there is no
switch to turn it off.

The window's Wayland app_id is `org.kde.kigo`. An app_id is the name a window reports for its
application, and the task manager uses it to find the window's desktop entry, the file that gives
a program its menu name and icon. `main.cpp` sets that desktop file name itself. The desktop
entry's file has the same name, and upstream's entry sets no `StartupWMClass`, so the task manager
pairs the window with its entry without a patch.
