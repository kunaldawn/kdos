## About

Picmi is a nonogram game. The numbers beside each row and column give the runs of filled cells in
it. From them you work out which cells hold the hidden picture. The game has random boards of
several sizes and a set of preset levels with pictures. It is a Qt 6 and KDE Frameworks
application built on [libkdegames](#port-libkdegames).

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations, the files that hold
  the program's text in other languages. The English-only rule that applies to every package would
  remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-D CMAKE_DISABLE_FIND_PACKAGE_7Zip=ON` — Stops the configure step from looking for 7-Zip, so
  the theme's SVG is compressed to SVGZ with gzip, never with 7-Zip. Upstream takes 7-Zip whenever
  it finds one, and [7zip](#port-7zip) is in the build root from `41_system` on, so the tool would
  follow whatever happens to be installed. With 7-Zip refused, the build runs `gzip -9 -n`.
  Upstream then requires gzip, and that command stores no file name or time stamp in the output.
  [gzip](#port-gzip) is in `depends`.

## Notes

The configure requires Qt Test, Qt's unit-testing library, even with `BUILD_TESTING=OFF`. `test/`
builds its one unit test, `streaks_test`, whatever the switch says. The test is compiled and never
installed. [qt6-qtbase](#port-qt6-qtbase) builds Qt Test.

`KF_SKIP_PO_PROCESSING` stops only `ki18n_install()`, the step that installs the interface
translations. `kdoctools_install()` still builds the handbook in every translated language, and
kpkg's language rule then removes `/usr/share/doc/HTML/<lang>/` from the package.

The desktop entry, the file that lists the game in the application menu, is upstream's
`org.kde.picmi.desktop`. Plasma matches a window to its entry by the window's Wayland app id.
`KAboutData`, the KDE class in which a program describes itself, derives that id,
`org.kde.picmi`, from the component name and the `apps.kde.org` home page. The id is therefore
the entry's file name, and Plasma pairs the window with the entry without a `StartupWMClass`.
