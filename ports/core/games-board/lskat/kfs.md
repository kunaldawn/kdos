## About

Lieutenant Skat (`lskat`) is a card game for two from the Skat family. Each player has sixteen
cards laid out as two rows of four pairs. The top card of each pair is face up, and the one
beneath it is turned over once it is free. Tricks are taken under Skat's trump rules. The opponent
is a second person or the computer. The game draws its cards from the decks
[libkdegames](#port-libkdegames) installs.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations, the files that hold
  the program's text in other languages. The English-only rule that applies to every package would
  remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-D CMAKE_DISABLE_FIND_PACKAGE_7Zip=ON` — Stops the configure step from looking for 7-Zip, so
  the themes' SVGs are compressed to SVGZ with gzip, never with 7-Zip. Upstream takes 7-Zip
  whenever it finds one, and [7zip](#port-7zip) is in the build root from `41_system` on, so the
  tool would follow whatever happens to be installed. With 7-Zip refused, the build runs
  `gzip -9 -n`. Upstream then requires gzip, and that command stores no file name or time stamp in
  the output. [gzip](#port-gzip) is in `depends`.

## Notes

`src/fromlibkdegames` holds a copy of libkdegames' card cache, deck information and deck dialog.
The copy is compiled into the program. Those files are LGPL 2.0 only; the rest of the game is
LGPL 2.0 or later.

`KF_SKIP_PO_PROCESSING` stops only `ki18n_install()`, the step that installs the interface
translations. `kdoctools_install()` still builds the handbook in every translated language, and
kpkg's language rule then removes `/usr/share/doc/HTML/<lang>/` from the package.

The desktop entry, the file that lists the game in the application menu, is upstream's
`org.kde.lskat.desktop`. Plasma matches a window to its entry by the window's Wayland app id.
`KAboutData`, the KDE class in which a program describes itself, derives that id,
`org.kde.lskat`, from the component name and the `apps.kde.org` home page. The id is therefore
the entry's file name, and Plasma pairs the window with the entry without a `StartupWMClass`.
