## About

hicolor is the icon theme every icon lookup ends in. An icon theme is a named set of the small
pictures that applications show, and the freedesktop.org icon theme specification makes hicolor
the fallback: an icon lookup that the current theme and its parents cannot answer falls through
to `/usr/share/icons/hicolor`. An application also installs its own icon there.

This package holds no icons. It installs `index.theme`, the file that lists the size and context
directories and makes the directory a theme, and it creates those directories, empty.

## Notes

Most ports that put an icon under `/usr/share/icons/hicolor` do not name this one in `depends`,
the recipe's list of ports that have to be installed first. Several ports in the `41_system`
phase of the build install before it. The directory can therefore exist without its
`index.theme` for part of the build.

The theme's `icon-theme.cache` belongs to no package. `kpkg`, the KDOS package manager, writes it
after each install that touches the theme, and only once the directory holds an `index.theme`.
The install that places `gtk-update-icon-cache`, the program that writes the cache, writes it for
every theme already present, this one among them (see
[Shared indexes](../../../../docs/kdos/05-developer/writing-ports.md#shared-indexes)).

KDOS's own icon theme inherits from hicolor last, after Breeze and Adwaita (see
[Theming](../../../../docs/kdos/02-user-guide/theming.md)).
