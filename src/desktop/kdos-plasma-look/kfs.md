## About

`kdos-plasma-look` holds the files that make Plasma look like KDOS: the colour schemes, the global
themes, the `kdos` Plasma style, the three desks, KSplash, the Konsole and Qt 5 colours and the login
screen's files. All are generated from libkcolor's palette; see
[The design language](../../../docs/kdos/03-architecture/design-language.md).

## Flags

- `kdos-theme contrast -q` — Fails the build when a colour misses its contrast floor, and prints only
  the failures.
- `kdos-theme greeter-globals "$LOOK/kdos/xdg/kdeglobals"` — Merges the default accent's colours in,
  because a program started outside a Plasma session reads them there and would otherwise draw Breeze.

## Notes

- **The recipe hash covers this port and `src/libs` only.** After a change to
  [kdos-theme](#port-kdos-theme), [kdos-wallpapers](#port-kdos-wallpapers) or
  [kdos-splash](#port-kdos-splash), rebuild this port by name with `--rebuild`.
- **The splash is read out of `kdos-splash.c` and `penguin.h`**: the mark, the wordmark, the mascot's
  colours and the place where the bar stands. `genlook.py` stops when it cannot find one of them.
  `Splash.qml` repeats the arithmetic of that program's `layout()`, so change both together, or the
  picture jumps at the login.
- **`Splash.qml` is copied into every global theme, never linked**, because KPackage may not follow a
  link out of a package.
- **A global theme without a preview, a splash or a layout borrows Breeze's** without a message.
- **A Plasma style replaces a file whole.** An SVG file here must hold every element and hint its
  component asks for. A frame with no margin hint pads its content by one pixel, and nothing reports it.
  `testing/lnfcheck.py` checks this.
- **Each panel, dialog, tooltip and widget background is installed twice**, the second time under
  `solid/`. Opaque panels, menus and tooltips ask for that path by name, and would get Breeze's.
- **Do not add a `translucent/` set.** With blur on, Plasma would take it before the opaque frames.
- **Do not add a `colors` file to the style.** It would stop following the colour scheme in force.
- **Fill a mark with `ColorScheme-ButtonFocus`, not `ColorScheme-Highlight`**, which is the darkened
  selection and barely shows on a dark accent.
- **The pager's cells have no fill**, because Plasma draws their labels in the text colour whatever
  the state.
- **A popup's margins must be larger than its insets.** Kickoff spaces its header by the difference.
- **An account's pinned apps must be in the favourites.** Every launcher in a desk must be the first
  word of a line of `fs/etc/skel/.config/kdos/favorites`, the boxes warmed at login. `lnfcheck.py`
  compares them.
- **`kdos desk` compares the panels with what a desk wrote.** A desk without Start's icon, the task
  manager's launchers or a meter's face reads as changed by the user, so a new desk must set all three.
- **Give the clock no font.** The applet's own fits the panel; a fixed one is wrong at other display
  scales.
