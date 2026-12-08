## About

[KPatience]{.idx} (`kpat`) is KDE's collection of solitaire card games: Klondike, Spider,
FreeCell, Yukon, Golf, Simple Simon and the rest of upstream's list. It has hints, demo play and a
solver that says whether a deal can be won. It is a Qt 6 and KDE Frameworks application, and it
draws its cards from the decks [libkdegames](#port-libkdegames) installs under
`/usr/share/carddecks`.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Compiles none of the interface translation catalogues in `po/`.
  kpkg removes every non-English catalogue from the package anyway (see
  [size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)),
  so this only saves build time.
- `-D CMAKE_DISABLE_FIND_PACKAGE_7Zip=ON` — Tells CMake not to look for 7-Zip, so the theme SVGs
  are compressed to SVGZ with gzip. SVG is a vector image format, and SVGZ is an SVG file
  compressed with gzip. Upstream's `cmake/InternalMacros.cmake` uses 7-Zip's `7zz` whenever it
  finds one and otherwise requires gzip. [7zip](#port-7zip) is built in an earlier phase, so
  without the switch the package would follow whatever the build root holds. gzip runs with `-n`,
  which writes no file name or time stamp into the SVGZ files.
- `-D BUILD_DOC=ON` — Builds the KPatience handbook, which is the program's manual, and the
  `kpat(6)` manual page with [kdoctools](#port-kdoctools), so Help opens the handbook. This is
  upstream's default, and the recipe states it by name.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON` — Makes the KF6DocTools lookup required at the
  `find_package` call itself. `find_package` is the CMake command that locates a dependency. A
  build root without kdoctools then stops the configure step there.
- `-D WITH_BH_SOLVER=ON` — Uses [black-hole-solver](#port-black-hole-solver) to solve Golf, which
  upstream then requires. The solver for FreeCell, Simple Simon, Baker's Dozen and Castle,
  [freecell-solver](#port-freecell-solver), is required whatever this switch says. This is
  upstream's default, and the recipe states it by name so that Golf cannot be left without its
  solver.

## Notes

`kdoctools_install(po)` builds and installs every translated handbook and every translated
`kpat(6)` page that the release carries. This happens even with `KF_SKIP_PO_PROCESSING` on. Two
steps remove them:

- `build.sh` deletes every directory in `/usr/share/man` that is not a `man<section>` one, which
  removes the translated manual pages.
- kpkg's prune removes the same directories again, together with the translated handbooks under
  `usr/share/doc/HTML/<lang>/`.

As a result, Help and `man kpat` open the English copies.

The desktop entry is the file that lists the program in the application menu. `build.sh` writes
its own `org.kde.kpat.desktop` over upstream's to add `StartupWMClass=org.kde.kpat`. KDE's
`KAboutData` sets the desktop file name, so the window's Wayland app id is `org.kde.kpat`. The app
id is the name a window gives the desktop to say which application it belongs to.

Compared with upstream's entry, the KDOS one:

- keeps upstream's `Exec`, MIME type for saved games and handbook path;
- adds a `TryExec=kpat`, which upstream's lacks;
- drops the per-game actions upstream lists for starting one game directly, and the translations;
- has a keyword list of its own.

The hicolor icons it names are upstream's.
