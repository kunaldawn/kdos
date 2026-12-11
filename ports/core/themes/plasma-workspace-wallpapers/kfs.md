## About

plasma-workspace-wallpapers is the set of 38 wallpapers from past Plasma releases. They appear in
the desktop's wallpaper chooser beside the KDOS wallpapers and Breeze's `Next`; none of them is a
default.

Each one is a wallpaper package under `/usr/share/wallpapers/<Name>/`. The package holds a
`metadata.json`, a screenshot and its images at several resolutions and orientations, from which
Plasma picks the one nearest the screen.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building message catalogues, the files that hold a
  program's translated text. The port has none, so the switch changes nothing here. Every KDE
  recipe passes it, so a release that adds catalogues still builds none (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

The source is about 308 MB and unpacks to about 309 MB, all of it images already compressed. The
package is therefore about as large as its source, and it is one of the larger packages in the
tree for no code at all.

The port is data only. Its configure step needs CMake and
[extra-cmake-modules](#port-extra-cmake-modules) (ECM), KDE's add-on scripts for CMake, for the
install paths.

Even so, [qt6-qtbase](#port-qt6-qtbase) is in `depends`, the recipe's list of ports that have to
be installed first. ECM's `KDEInstallDirs` asks Qt's `qtpaths` program for its prefix,
and the configure step stops without it. That puts the port in `43_toolkits`.

The licences are per wallpaper, in each `metadata.json`: 20 are LGPL-3.0 and 18 CC-BY-SA-4.0.
