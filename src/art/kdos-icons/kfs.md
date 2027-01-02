## About

`kdos-icons` holds the icon themes `KDOS`, for the dark accents, and `KDOS-Light`, for `paper`. Both
are thin layers over Breeze that put the penguin where Plasma draws the KDE logo. The port also
installs the logo marks into `hicolor`, and the default cursor theme. See
[How the theme is generated](../../../docs/kdos/02-user-guide/theming.md#how-the-theme-is-generated).

## Notes

**What `index.theme` must say**

- `FollowsColorScheme=true` in both. KDE recolours an inherited Breeze icon only when the top theme
  asks for it, so without the key the accent reaches no icon.
- The size keys repeat Breeze's. KDE does not inherit them, and draws smaller icons without them.
- Adwaita comes after Breeze in `Inherits`, for the symbolic names that GTK programs ask for.

**Dependencies it cannot name.** This port is in `41_system`. Breeze and `adwaita-icon-theme` are in
later phases, so `phaseclosure` refuses them in `depends`. The `kde-plasma` meta port and
`ports/base` put them on the image.

**The marks** are PNG files that `genmarks.py` cuts from `kdos.png` at the top of the tree, on a
development host with Pillow. It reads Bone's colours from `kcolor.h`, so run it again when Bone
changes. Raster images do not follow the accent; these are neutral.

**The status marks.** Breeze Dark draws a white glyph on a shape in an accent or status colour. The
dark KDOS accents make that shape light, and the glyph disappears. So `themes/KDOS/` has recoloured
copies, and the recipe's licence names the LGPL for them.

- After a Breeze release that redraws them, run
  `genstatus.py --src /usr/share/icons/breeze-dark --out themes/KDOS` on a development host. Until
  then the old drawings are shown.
- The script also writes the end of `themes/KDOS/index.theme`, below its marker line. Do not edit
  there.
- `KDOS-Light` needs no copies, because `paper`'s status colours are dark.

**Names are looked up by their shorter forms too.** KDE tries `a-b-c`, then `a-b`, then `a` in one
theme before it goes to the next. A new icon in `KDOS` can therefore answer for a longer name that
Breeze draws.

- Both themes have their own `start-here-kdos`, or Adwaita's `start-here`, the GNOME foot, answers
  first.
- `genstatus.py` copies no name that Breeze Dark draws in two contexts, such as `checkmark`.
- It links each longer Breeze name, such as `printer-error-symbolic`, to Breeze's own file.

**Licences.** `breeze-icons` is built later, so the port carries the LGPL and GPL texts itself. kpkg
links the MIT text.
