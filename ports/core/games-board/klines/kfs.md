## About

Kolor Lines is a Color Lines game. You move a ball to any square it can reach, and lining up five
balls of one colour removes them. Three new balls arrive after every move that completes no line,
and the aim is to keep the board from filling.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations. The package-wide
  English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
  `kdoctools_install()` still builds the handbook, the game's manual, in every translated
  language, and kpkg's language rule removes `/usr/share/doc/HTML/<lang>/` from the package.
- `-D CMAKE_DISABLE_FIND_PACKAGE_7Zip=ON` — Makes CMake treat 7-Zip as not found, so gzip
  compresses the theme SVGs to SVGZ, the gzip-compressed form of an SVG image. Upstream's
  `cmake/InternalMacros.cmake` uses 7-Zip's `7zz` whenever it finds one and otherwise requires
  gzip. [7zip](#port-7zip) is built in an earlier phase, so without the switch the package would
  follow whatever the build root holds. gzip runs with `-n`, which writes no file name or time
  stamp into the SVGZ files.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON` — Turns the lookup of
  [kdoctools](#port-kdoctools) into a requirement. kdoctools builds the handbook, and upstream
  looks for it as optional. With the flag, a missing kdoctools stops the configure step instead of
  leaving the handbook out.

## Notes

The window's Wayland app_id is `org.kde.klines`. An app_id is the name a window gives the desktop
to say which application it belongs to. `KAboutData`, the KDE class that describes a program, builds
that name, which it calls the desktop file name, from the component name and its organisation
domain, `kde.org`.

The desktop entry, the file that lists the game in the application menu, has the same file name,
and upstream's entry sets no `StartupWMClass`. The task manager therefore pairs the window with its
entry without a patch.
