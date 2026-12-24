## About

Skladnik is Sokoban, the Japanese warehouse-keeper puzzle. The keeper pushes gems, one at a time
and never pulling, until every gem sits in the store room. The game carries the classic level
collections and opens others from files. It is a Qt 6 and KDE Frameworks application built on
[libkdegames](#port-libkdegames).

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations, the files that hold
  the program's text in other languages. The English-only rule that applies to every package would
  remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON` — Makes the configure step require
  [kdoctools](#port-kdoctools), which builds the handbook and the `skladnik(6)` manual page.
  Upstream looks for it as an optional package: without it the `doc` directory is skipped with
  only a warning and a line in the feature summary. With the flag, a missing kdoctools stops the
  configure.
- `-D CMAKE_DISABLE_FIND_PACKAGE_POVRay=ON` — Stops the configure step from looking for POV-Ray,
  so the game's pictures are installed as the release carries them. The release holds the PNGs and
  the POV-Ray scenes they are rendered from. When upstream's `FindPOVRay` finds a `povray`,
  `src/images` renders every PNG anew into the source directory. POV-Ray is not a port, so the
  switch keeps the build what it is whatever a build root holds.

## Notes

`KF_SKIP_PO_PROCESSING` stops only `ki18n_install()`, the step that installs the interface
translations. `kdoctools_install()` still builds the handbook and the manual page in every
translated language. kpkg's language rule then removes `/usr/share/doc/HTML/<lang>/` from the
package, along with every directory under `/usr/share/man` that is not a `man<section>` one.

The desktop entry, the file that lists the game in the application menu, is upstream's
`org.kde.skladnik.desktop`. Plasma matches a window to its entry by the window's Wayland app id.
`KAboutData`, the KDE class in which a program describes itself, derives that id,
`org.kde.skladnik`, from the component name and the `apps.kde.org` home page. The id is therefore
the entry's file name, and Plasma pairs the window with the entry without a `StartupWMClass`.
