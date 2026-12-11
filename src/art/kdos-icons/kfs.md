## About
`kdos-icons` holds KDOS's two icon themes and its logo marks. An icon theme is a directory of
pictures that programs ask for by name, such as `start-here-kde`. `KDOS` (used with the seven dark
accents) and `KDOS-Light` (used with `paper`, the light accent) are thin themes over Breeze, KDE's
own icon theme. Each holds:

- the KDOS penguin under the names Plasma draws the KDE logo by: `start-here-kde`,
  `start-here-kde-symbolic`, `start-here-kde-plasma` and `start-here-kde-plasma-symbolic`. With
  these, Kickoff, Kicker and the window list show the penguin wherever they would show KDE's;
- two links into Breeze. `im-google`, the icon Online Accounts' Google provider names and no
  Breeze release draws, links to `internet-services`. `kgpg` links to Breeze's monochrome
  `kgpg-symbolic`, so KGpg follows the colour scheme instead of showing its hicolor padlock, drawn
  dark for a light panel.

`KDOS` also carries Breeze Dark's status, emblem and package marks, recoloured (see Notes). Every
other icon is inherited from `breeze-dark` or `breeze`, then Adwaita, then `hicolor`, the fallback
theme every icon lookup ends at.

The marks themselves go into `hicolor`, where any theme finds them:

- `start-here-kdos` is the penguin, the Kickoff button the global themes set.
- `distributor-logo-kdos` and `kdos` are the penguin and wordmark, the About page's logo and
  `/etc/os-release`'s `LOGO`.
- `kdos-install` is the penguin with an arrow onto a tray. It is the icon of the live medium's
  *Install KDOS* entry, the welcome tour's Install button and the installer's window.

Both themes also carry `start-here-kdos` beside `start-here-kde`.

The port also ships `/usr/share/icons/default/index.theme`, which names `breeze_cursors`. An
application that names no cursor theme of its own, Xwayland's among them, reads that file. How the
themes follow the accent is in
[How the theme is generated](../../../docs/kdos/02-user-guide/theming.md#how-the-theme-is-generated).

## Notes
Both `index.theme` files set `FollowsColorScheme=true`, and that is what makes the accent reach the
icons at all. KIconLoader, KDE's icon loader, recolours an SVG that carries a
`current-color-scheme` stylesheet only when the TOP theme's own `index.theme` asks for it. An
inherited Breeze icon follows the colour scheme through `KDOS` only because `KDOS` says so.
GTK, libadwaita and other non-KDE toolkits do no such recolouring and draw those icons in their
baked-in Breeze blue.

The size keys (`DesktopDefault`, `PanelSizes` and the rest) repeat Breeze's. KIconTheme reads them
from the top theme and falls back to its own built-in sizes, not to an inherited theme's. A theme
without them therefore draws desktop and panel icons smaller than Breeze would.

The theme inherits Breeze but does not name `breeze-icons` in `depends`. That port is in
43_toolkits and this one in 41_system, and a 41 port's closure (the port and everything it
depends on, directly or through another port) must not reach a toolkit. The `kde-plasma` meta
port installs Breeze on every image that has a desktop.

The marks in `marks/` are cut from the master artwork, `kdos.png` at the top of the tree, by
`genmarks.py` on a development host (it needs Pillow, a Python imaging library). The build only
copies the PNGs it committed. They are raster images, fixed grids of pixels, so they are the one
part of these themes that does not follow the accent. They are neutral instead: the master's
Phosphor-green glow is redrawn in Bone's `secondary` and its wordmark in Bone's `pdark`, and the
install badge is Bone's `dim` under its `primary`. The script reads those four from `KCOL_SCHEMES`
in `libkcolor`'s `kcolor.h` and names no colour of its own, so run it again after Bone changes
there.

This port installs before `gtk3`, so it has no `icon-theme.cache` until gtk3 installs
`gtk-update-icon-cache`. That install writes one for every theme then present; see
[Shared indexes](../../../docs/kdos/05-developer/writing-ports.md#shared-indexes).

Breeze draws its status, emblem and package marks (`data-information`, `data-success`,
`emblem-*`, `vcs-*`, `package-*` and the rest, with their `dialog-*` aliases) in two layers. The
lower one is a shape in `ColorScheme-Accent`, `-Highlight`, `-PositiveText`, `-NeutralText` or
`-NegativeText`. Over it sits a glyph fixed `#fff`, which is white. Every dark KDOS accent makes
those shape colours light, and the glyph disappears.

`themes/KDOS/` therefore carries a copy of each. `genstatus.py` makes the copies on a development
host from an installed Breeze Dark (`--src /usr/share/icons/breeze-dark --out themes/KDOS`):

- The opaque white glyph becomes `ColorScheme-Background` on a positive, neutral or negative
  shape and `ColorScheme-HighlightedText` on an accent or highlight one. These are the two colours
  those shapes are solved against.
- The aliases Breeze links to a copied icon are linked beside it, because a lookup by alias would
  otherwise reach the white original. So are the `@2x` and `@3x` directories.
- The script rewrites the end of `themes/KDOS/index.theme` below its marker line.

The copies are Breeze's artwork, which is why the recipe's licence names LGPL-3.0-or-later beside
MIT. A Breeze release that redraws those icons is shown in its older drawing until the script is
run again. `KDOS-Light` needs none: `paper`'s accent and status colours are dark, and the white
glyph holds on them.

Breeze's own licence file is in `breeze-icons`, which builds after this port. So the port carries
the LGPL-3.0 and GPL-3.0 texts in `licenses/` and the last lines of `build.sh` install them. A
build outside a KDOS tree, such as `plasmatest`'s container, has no other copy to read. The MIT
text is not copied: `kpkg` links `usr/share/licenses/kdos-icons/LICENSE` to KDOS's own
`usr/share/licenses/kdos/LICENSE` when it packages any source-less recipe whose licence names MIT.

KIconLoader tries a name and then its dash-stripped forms in each theme before it moves to the
next. A name that a theme above `hicolor` answers in a shorter form therefore never reaches
`hicolor`. This has three effects here:

- `start-here-kdos` would be answered by AdwaitaLegacy's `start-here`, GNOME's foot, under
  Adwaita, which is why both themes carry their own copy.
- `genstatus.py` copies no name Breeze Dark draws in two contexts. `checkmark` is an action, the
  plain tick, and an emblem, the filled badge, and a copy of the emblem in `KDOS` would answer
  `checkmark` and `checkmark-symbolic` everywhere.
- Each Breeze Dark name that extends a copied one (`printer-error-symbolic`,
  `emblem-important-symbolic`, `package-install-auto`) is linked in `KDOS` to Breeze Dark's own
  file. The copy of `printer-error` would otherwise answer it.

Adwaita comes after Breeze in both themes' `Inherits` for the symbolic names only Adwaita draws,
such as `sidebar-show-right-symbolic`, which GTK programs ask for. Without it they draw the
missing-image icon, and every KDE program logs `Icon theme "Adwaita" not found`. The recipe does
not name `adwaita-icon-theme` in `depends`: this port builds in `41_system`, and Adwaita's `gtk3`
puts it in a later phase, so `phaseclosure` would refuse the edge. `ports/base` names
`adwaita-icon-theme` instead, which is what puts it on every image beside these themes.
