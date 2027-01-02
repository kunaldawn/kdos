## About
`kdos-theme` writes the files of the KDOS look from libkcolor's palette: colour schemes, editor themes,
Konsole and Qt 5 colours, wallpapers and the login screen's files. Other ports run it in their
`build.sh`, and `kdos theme --audit` runs it on the installed system. Its subcommands are in
[How the theme is generated](../../../docs/kdos/02-user-guide/theming.md#how-the-theme-is-generated).

## Notes
- **A changed generator rebuilds no other port.** The recipe hash of
  [kdos-plasma-look](#port-kdos-plasma-look) and [kdos-wallpapers](#port-kdos-wallpapers) does not cover
  this directory. Run `--rebuild kdos-theme,kdos-wallpapers,kdos-plasma-look`. A change to libkcolor
  rebuilds all of them by itself.
- **A palette that is hard to read fails the build** of the port that installs it. The limits are in
  [Contrast is measured at build time](../../../docs/kdos/03-architecture/design-language.md#contrast-is-measured-at-build-time).
  Beyond them, `kde-colors` stops when the title bar of `KDOSBox`, for a box with no accent, is under
  1.5:1 against any accent's, and `syntax-themes` stops when a syntax colour is under 4.5:1.
- **`shade.c` copies KColorScheme's `shade()` step for step**, with the colour space of KGuiAddons.
  Compare the two at every KDE Frameworks release. If they differ, the gate measures colours that no
  program draws.
- **A merged `kdeglobals` must carry `[KDE] contrast`**, which `greeter-globals` writes. KColorScheme
  takes its own default without it, and the shades change.
- **The login picture is dimmed towards the scheme's ground, not towards black.** Scaled to black, a
  tinted ground comes out as a neutral grey. Measuring the brightest pixel covers every crop, and also
  the blur that Breeze lays under the login.
- **`greeter-globals --sddm` needs the wallpapers installed.** It reads `/usr/share/wallpapers`, or the
  directory `$KDOS_WALLPAPERS` names, and stops without them.
- **The terminal colours are `kcol_ansi()` of libkcolor**, which `kdos theme` also uses for tmux, btop
  and the rest. Derive them nowhere else, or a program and the terminal under it disagree.
- **The Konsole profiles set 120 columns by 31 rows** because a new account's fastfetch and the prompt
  need them. Konsole's own 110 by 28 scrolls the logo away.
