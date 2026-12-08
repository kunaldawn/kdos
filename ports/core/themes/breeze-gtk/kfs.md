## About

Breeze GTK makes applications written with GTK look like the rest of the Plasma desktop. GTK is a
toolkit, a library that an application uses to draw its buttons, menus and other widgets, and
Breeze is the default look of KDE software. This port is the GTK half of that look.

It installs two themes, `Breeze` and `Breeze-Dark`, under `/usr/share/themes`. Each has a GTK 3
and a GTK 4 stylesheet and a GTK 2 `gtkrc`, so a GTK application draws with Breeze's widgets and
colours inside the Plasma session.

[kde-gtk-config](#port-kde-gtk-config) selects the theme and follows the active Plasma colour
scheme. It does that by writing the scheme's colours into the person's GTK configuration, as the
named colours the stylesheets define (`theme_bg_color_breeze` and the rest). The files this port
installs are the light and dark bases those colours override.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building message catalogues, the files that hold a
  program's translated text. The port has none, so the switch changes nothing here. Every KDE
  recipe passes it, so a release that adds catalogues still builds none (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

The build renders each theme with the script `build_theme.sh`, in two parts:

- `render_assets.py` draws the check boxes, radio buttons, scroll-bar and other image assets. It
  draws them with pycairo, a Python drawing library, from the colours of `BreezeLight.colors` and
  `BreezeDark.colors`.
- `sassc` compiles the GTK 3 and GTK 4 stylesheets.

The configure step runs `python3 -c "import cairo"` and stops when it fails, so
[python3-cairo](#port-python3-cairo) is a build requirement, not an option. `sassc` comes from
the port [sassc](#port-sassc).

The two colour schemes come from [breeze](#port-breeze), which the configure step finds as a
CMake package (`BREEZE_COLOR_INSTALL_ROOT`). That puts Qt in this port's closure, the set of
ports it needs directly or through another port, and with it the `43_toolkits` phase.

The `gtk-2.0` directories are installed whatever is present. No GTK 2 is ported, so they are
unused data. The configure step also searches for GTK 2's pixmap engine and reports it missing,
which has no effect on the build.
