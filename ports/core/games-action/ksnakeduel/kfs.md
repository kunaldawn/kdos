## About

KSnakeDuel is a light-cycle race. Two snakes race across the field, each leaving a wall behind
it, and the first to crash into a wall loses. A second player shares the keyboard, or the computer
takes the other snake. It is a Qt 6 and KDE Frameworks application built on
[libkdegames](#port-libkdegames).

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the translations of the interface. kpkg's
  package-wide English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

The themes' SVGs are installed as SVGZ, which is an SVG drawing compressed with gzip. On Linux
upstream always compresses them with `gzip`, and requires it at configure time, when CMake checks
that everything the build needs is present. For that reason [gzip](#port-gzip) is in `depends`.

`KF_SKIP_PO_PROCESSING` stops only `ki18n_install()`, the call that installs the interface
translations. `kdoctools_install()` still builds the handbook in every translated language, and
kpkg's language rule removes `/usr/share/doc/HTML/<lang>/` from the package.

The desktop entry, the file that lists the game in the application menu, is upstream's
`org.kde.ksnakeduel.desktop`. A Wayland window carries an app id, a name that tells the compositor
which application it belongs to. `KAboutData` derives this window's app id, `org.kde.ksnakeduel`,
from the component name and the `apps.kde.org` home page. The app id is therefore the entry's
file name, and Plasma pairs the window with the entry without a `StartupWMClass`, the key an entry
uses to name a different window identifier.
