## About
`kdos-theme` is the program that writes the files of the KDOS look: the KDE colour schemes,
editor themes, Konsole schemes, Qt 5 palettes, wallpapers and greeter colours in the table below.
It is a generator used while the system is built. The `build.sh` of each port that installs one
of its outputs runs it, and nothing runs it in a session.

KDOS has eight accents. An [accent](../../../docs/kdos/06-reference/glossary.md#accent) is one of
its colour palettes, and the eight are listed in libkcolor's `KCOL_SCHEMES`. Every colour KDOS
hands to KDE is written by `kdos-theme` from those eight schemes and from nothing else. Because
there is one source, the boot menu, the console, the greeter (the login screen) and the desktop
cannot disagree about what an accent is.

The table lists its subcommands, what each writes and what the output is for:

| Subcommand | Writes | For |
|---|---|---|
| `kde-colors <outdir>` | `KDOS<Title>.colors`, one KColorScheme file per accent, and `KDOSBox.colors` for a box with none | `/usr/share/color-schemes`, installed by [kdos-plasma-look](#port-kdos-plasma-look) |
| `syntax-themes <outdir>` | `KDOS-<Title>.theme`, one KSyntaxHighlighting theme per accent | `/usr/share/org.kde.syntax-highlighting/themes`, installed by this port |
| `konsole <outdir>` | `KDOS-<Title>.colorscheme` and `KDOS-<Title>.profile` per accent | `/usr/share/konsole`, installed by kdos-plasma-look |
| `qt5ct-colors <outdir>` | `KDOS-<Title>.conf`, the Qt 5 palette per accent | `/usr/share/qt5ct/colors`, installed by kdos-plasma-look |
| `wallpaper <outdir> --src MARK.png [--size WxH]…` | `KDOS-<Title>/`, a Plasma wallpaper package per accent | `/usr/share/wallpapers`, installed by [kdos-wallpapers](#port-kdos-wallpapers) |
| `greeter-globals <file> [accent]` | the colour groups, merged into an existing kdeglobals | the kdeglobals a process outside a Plasma session reads |
| `greeter-globals --sddm <outdir>` | `<accent>/{kdeglobals,plasmarc,kcminputrc}` per accent, and `background.png`, the dark picture of the accent the greeter shows, dimmed until the greeter's text reads on it | the three files the sddm user's `~/.config` takes for the system accent, and the greeter's background |
| `greeter-picture <src.png> <dst.png> <accent>` | `<dst.png>`, any picture dimmed for that accent's greeter as `background.png` is | the login screen's winter picture, `winter.png` beside each set, installed by [kdos-addons](#port-kdos-addons) |
| `contrast [-q] FILE…` | a table (none with `-q`), and exit status 1 when any role is below its floor | the gate in `testing/selftest.sh`, and any `build.sh` that installs a scheme |
| `accents [--long \| --default]` | the accent names; `--long` adds the title, `light` or `dark`, and the scheme the greeter shows | a `build.sh` that makes one file per accent |

When you name no accent, a generator writes all eight.

The user guide's section
[How the theme is generated](../../../docs/kdos/02-user-guide/theming.md#how-the-theme-is-generated)
explains the rest of the design: how the palette maps to KDE's colour roles, the contrast floors,
why a dark accent's selection carries `text`, and why the window ground is `deep` moved towards
grey.

## Flags
- `-std=gnu11`, `-D_GNU_SOURCE` — The first chooses the C dialect: the 2011 C standard with GNU's
  additions. The second defines the macro that exposes the C library's GNU and POSIX extensions to
  the program and to the two libraries compiled with it. The tree's `CFLAGS` already names the
  same `-std`.
- `-I"$LIBS/libkbase"`, `-I"$LIBS/libkcolor"`, `-I"$PORT_SRC"` — Each `-I` adds a directory the
  compiler searches for header files. These three hold the headers of the two libraries the
  program uses and of the program itself. `$LIBS` is `src/libs`, reached from the port directory.
- `"$LIBS"/libkbase/*.c`, `"$LIBS"/libkcolor/*.c` — These name the source files of both libraries
  on the compiler's command line, so both are compiled into the binary. A `libk*` library is a
  directory of sources, never an installed archive; see
  [How the libraries are built](../../../docs/kdos/05-developer/c-libraries.md#how-the-libraries-are-built).
- `-lpng` — Links libpng, the library that reads and writes PNG pictures. The wallpaper generator
  reads the mark and writes the wallpapers through it, and it is in `depends`.
- `-lm` — Links the C library's maths functions. The program models the shades KColorScheme
  derives from a window background, and that model works on a 2.2 power curve. The chroma it is
  measured by (how strongly coloured a shade is) works on a cube root.
- `-O2`, `-Wall`, `-Wextra` — `-O2` is the tree's optimisation level, named again. `-Wall` and
  `-Wextra` turn on the compiler's common and extra warnings.

## Notes
The generators refuse to write a palette that is hard to read. A contrast ratio says how far
apart two colours are in brightness: the higher the ratio, the easier text is to read on its
background. Each colour in a KDE scheme has a role, a named use such as text or decoration, and
each role here has a floor, the lowest ratio it may have. `kde-colors` and both forms of
`greeter-globals` measure the palette before they write a byte, and stop with an error when a
role misses its floor:

- 4.5:1 for every text role and 3:1 for every decoration, each against both backgrounds of its
  colour set;
- 4.5:1 for the selection's text on the Selection set's hover colour, which GTK fills a hovered
  selected row with;
- 4.5:1 for the view's text over the selection laid at 64% over the view;
- 4.5:1 for the window titles;
- a chroma ceiling on the five shades KColorScheme derives from the window background.

Two more checks stop a generator in the same way:

- `kde-colors` stops when `KDOSBox`'s title bars measure under 1.5:1 against any accent's.
- `syntax-themes` stops when a syntax colour misses 4.5:1 on the editor or the selection.

A scheme that fails is therefore a failed build of the port that installs it. It never becomes
an installed scheme.

`contrast` measures the files as written, so a file edited after it was generated is measured as
it is. It derives the shades at the file's own `[KDE] contrast`, or at KDE's default of 7 when
the file carries none, which is what KColorScheme does. For that reason `greeter-globals` writes
`[KDE] contrast` into the `kdeglobals` it merges.

The shade model in `shade.c` is KColorScheme's `shade()` over KGuiAddons' KHCY colour space. It
follows that code step for step, down to the 8-bit colour Qt paints. It has to move with
KColorScheme: if a release changes the derivation and `shade.c` does not follow, the gate
measures colours no program draws.

The greeter draws the user's name, "Login Failed" and its clock straight over its picture, in
the Complementary set's text colour. The dark wallpaper's penguin has a nearly white belly
behind the name, so the picture has to be dimmed before that text can be read on it.
`greeter-globals --sddm` does this in three steps:

1. It reads the dark picture at the largest size a wallpaper package carries. It looks in
   `/usr/share/wallpapers`, or under the root `$KDOS_WALLPAPERS` names, which the selftest points
   at wallpapers it generates.
2. It takes every channel above the scheme's ground toward that ground by one factor, working in
   linear light.
3. It writes the result as a PNG.

The factor is solved so the brightest pixel holds 4.5:1 against that text. It is then measured
on the written pixels and stepped down until it does.

The picture's ground therefore comes out as the scheme's ground with its tint, as the lock
screen's wallpaper shows it, and the penguin's black body stays black. Scaling every channel
toward black instead takes phosphor's (0,10,3) ground to a neutral near-black that the greeter
shows as grey. The selftest checks that phosphor's picture keeps its wallpaper's corner pixel.

Holding the brightest pixel bounds every crop a screen's aspect takes. It also bounds the blur
Breeze lays under the login, because a blur never brightens past the brightest pixel it averages.
A missing or unreadable picture fails the run.

`build.sh` runs the binary it has just linked to write the editor themes. The other generators'
outputs are installed by the ports that run them, but this port installs files of its own beside
`/usr/bin/kdos-theme`.

The [recipe hash](../../../docs/kfs/17-appendices/glossary.md#recipe-hash) is the fingerprint
that decides when a port is rebuilt. For a port of KDOS's own it covers the port's own directory
and all of `src/libs`, and nothing else. That has two consequences:

- An edit to libkcolor's palette rebuilds this port and every port that runs it.
- An edit to this program's own sources rebuilds this port alone (and its editor themes).
  kdos-plasma-look and kdos-wallpapers keep the files the old generator wrote until they are
  rebuilt with it (`--rebuild kdos-theme,kdos-wallpapers,kdos-plasma-look`).

A colour that appears in a shipped KDE file and is not one of these generators' outputs is a
second copy of the palette.

The sixteen terminal colours of the Konsole schemes are libkcolor's `kcol_ansi()`. `kdos theme`
writes the same derivation into tmux, btop and the other terminal programs, so a terminal
program's status line and the terminal under it agree about blue.

Two of the Konsole profiles' settings have reasons that are not obvious from the file:

- `WordModeCoding=false`. A ligature is two or more characters drawn as one joined glyph.
  Konsole otherwise draws the characters programming ligatures are made of as one run, and
  JetBrains Mono joins `!=` or `->` into a single glyph, where a terminal has to show what was
  typed.
- A new window of 120 columns by 31 rows (`TerminalColumns`, `TerminalRows`). The skeleton's
  30-line fastfetch and the prompt under it fit whole at that size, where Konsole's own 110 by 28
  scrolls the logo's top out of view. The window is about 1110 by 700 pixels at the profiles'
  11-point face, so it still fits a 1366x768 screen above the panel.
