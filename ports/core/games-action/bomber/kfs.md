## About

Bomber is an arcade game from KDE Games. A plane flies over a city and loses height on every
pass. You drop bombs to clear the buildings before the plane lands on one. Bomber draws its themes
and plays its sounds through [libkdegames](#port-libkdegames), as every KDE game does.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the translations of the interface. kpkg's
  package-wide English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
  The flag does not cover the handbook: `kdoctools_install()` still builds it in every translated
  language, and kpkg's language rule removes `/usr/share/doc/HTML/<lang>/` from the package.
- `-D CMAKE_DISABLE_FIND_PACKAGE_7Zip=ON` — Compresses the theme SVGs to SVGZ with gzip. An SVGZ
  file is an SVG drawing compressed with gzip. Upstream's `cmake/InternalMacros.cmake` uses
  7-Zip's `7zz` whenever it finds one, and otherwise requires gzip. [7zip](#port-7zip) is built in
  an earlier phase, so without the switch the package would follow whatever the build root holds.
  gzip runs with `-n`, which writes no file name or time stamp into the SVGZ files.

## Notes

`USE_DBUS` stays at its Linux default, on. That makes [kdbusaddons](#port-kdbusaddons) a
requirement of the configure step, where CMake checks that everything the build needs is present.
`main.cpp` then registers Bomber through `KDBusService` on the session bus, the D-Bus message bus
that the programs of one login session share.

The window's Wayland app_id is `org.kde.bomber`. An app_id is the name a window gives the
compositor to say which application it belongs to. `KAboutData` builds that desktop file name from
the component name and its organisation domain, `kde.org`. It is also the file name of the desktop
entry, the `.desktop` file that lists the game in the application menu. Upstream's entry sets no
`StartupWMClass`, the key that names a window identifier other than the file name. Because the two
names already match, the task manager pairs the window with its entry without a patch.
