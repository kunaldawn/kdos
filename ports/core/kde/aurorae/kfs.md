## About

A window decoration is the frame a window manager draws around a window: the title bar and its
buttons. Aurorae is the decoration engine for themes that are files rather than code.

Aurorae installs two [kdecoration](#port-kdecoration) plugins, which [kwin](#port-kwin) loads:

- `org.kde.kwin.aurorae.v2` draws a title bar and its buttons from a theme's SVG files.
- `org.kde.kwin.aurorae` runs a decoration written in QML, Qt's language for describing user
  interfaces. The port ships one such decoration, Plastik.

When the configured decoration does not load, KWin tries Breeze and then `org.kde.kwin.aurorae`,
so a window keeps a frame and buttons even with no other decoration installed. The port also
installs the theme's settings page, which the Window Decorations page of System Settings opens.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Compiles none of the translation catalogues, the files that
  hold the interface text in other languages. kpkg removes every non-English catalogue from the
  package anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)),
  so this only saves build time.
- `-Wno-dev` — Silences CMake's warnings meant for the project's own developers.

## Notes

SVG themes are read from `aurorae/themes/` under the data directories. A theme that another port
installs to `/usr/share/aurorae/themes/<name>` therefore appears in the list with nothing to
register.

The port installs two files for downloading themes:

- `aurorae.knsrc`, the KNewStuff source that describes where themes are downloaded from;
- `/usr/lib/libexec/plasma-apply-aurorae`, the script that source runs to apply a downloaded
  theme through KWin's `kwin-applywindowdecoration` helper.

Neither is reached on KDOS. The Kiosk restriction `ghns=false` in
`/usr/share/kdos/xdg/kdeglobals` hides or greys every download entry ("Get New…"), so nothing is
downloaded at run time. The script is a `#!/usr/bin/bash` script, so [bash](#port-bash) is in
`depends`, the recipe's list of the ports this one needs. [knewstuff](#port-knewstuff) itself is
a build requirement of the settings page and stays.

At run time the decoration QML imports `org.kde.kirigami` from [kirigami](#port-kirigami) and
`org.kde.ksvg` from [ksvg](#port-ksvg). The build requires KSvg and does not look for Kirigami,
so a missing Kirigami would not stop the build.
