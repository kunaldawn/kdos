## About

KSquares is the game Dots and Boxes. Players take turns drawing a line between two neighbouring
dots. Whoever closes a square scores it and draws again. Up to four players share the board, and
each one is a person or a computer player of one of three strengths. It is a Qt 6 and KDE
Frameworks application built on [libkdegames](#port-libkdegames).

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations, the files that hold
  the program's text in other languages. The English-only rule that applies to every package would
  remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON` — Makes the configure step require
  [kdoctools](#port-kdoctools), which builds the handbook. Upstream looks for it as an optional
  package: without it the `doc` directory is skipped with only a warning and a line in the feature
  summary, and Help opens nothing. With the flag, a missing kdoctools stops the configure.

## Notes

`KF_SKIP_PO_PROCESSING` stops only `ki18n_install()`, the step that installs the interface
translations. `kdoctools_install()` still builds the handbook in every translated language, and
kpkg's language rule then removes `/usr/share/doc/HTML/<lang>/` from the package.

The desktop entry, the file that lists the game in the application menu, is upstream's
`org.kde.ksquares.desktop`. Plasma matches a window to its entry by the window's Wayland app id.
`KAboutData`, the KDE class in which a program describes itself, derives that id,
`org.kde.ksquares`, from the component name and the `apps.kde.org` home page. The id is therefore
the entry's file name, and Plasma pairs the window with the entry without a `StartupWMClass`.
