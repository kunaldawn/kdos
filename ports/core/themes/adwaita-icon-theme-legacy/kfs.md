## About
AdwaitaLegacy is an icon theme: a named set of the small pictures that applications show on
buttons, in menus and beside files. It holds the full-colour icons that GNOME moved out of
Adwaita, GNOME's own icon theme.

Adwaita keeps full-colour icons for places, devices, MIME types (the kinds of file) and a handful
of emblems and status icons. It draws everything else as a symbolic icon, a plain one-colour
shape. AdwaitaLegacy holds the full-colour set under the old freedesktop names (actions,
applications, categories, emblems, MIME types and more) as PNGs from 8 to 48 pixels.

The `Inherits=` line of an icon theme's `index.theme` file lists the themes to search when that
theme lacks an icon. [adwaita-icon-theme](#port-adwaita-icon-theme)'s `index.theme` names
AdwaitaLegacy first there. An application that looks up an old full-colour name in Adwaita
(`document-open`, `edit-copy`) therefore finds it here rather than a blank, and a theme lookup
does not report the inherited theme as missing.

## Notes
The meson build refuses to configure without `gtk4-update-icon-cache` or `gtk-update-icon-cache`,
the programs that write an icon theme's cache file. That is why [gtk3](#port-gtk3) is in
`depends`, the recipe's list of ports that have to be installed first.

The install step that runs the program is skipped under `DESTDIR`, the setting that makes an
install write into a separate packaging directory instead of the running system. The package
therefore ships no `icon-theme.cache`. `kpkg`, the KDOS package manager, writes the theme's cache
when the package is installed.

Upstream installs its licence files into `/usr/share/licenses/adwaita-icon-theme/`. That is the
directory adwaita-icon-theme installs the same three files into, and two packages owning one path
is a conflict. The recipe moves them to `/usr/share/licenses/adwaita-icon-theme-legacy/` after the
install.
