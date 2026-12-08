## About

Oxygen is the earlier KDE sound theme: a set of short sounds the desktop plays for events such as
a new message or a warning dialog. KDOS keeps it as a choice beside
[Ocean](#port-ocean-sound-theme) in the System Sounds settings page.

It installs 63 stereo Ogg sound names under `/usr/share/sounds/oxygen`. Of those, 50 are
recordings and 13 are links that reuse one of them for a second event. The names follow the
freedesktop sound naming specification. The theme has an `index.theme`, the file that describes
it, which KNotifications and libcanberra read like any other sound theme.

## Flags

- `-D KF5_SUPPORT=OFF` — Installs only the theme directory. Upstream's default also copies 50
  `Oxygen-*.ogg` files flat into `/usr/share/sounds`, the paths KDE Frameworks 5 applications
  name in their notification files. The tree has no KDE Frameworks 5, and no port's notification
  file names one of them.
- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building message catalogues, the files that hold a
  program's translated text. The port has none, so the switch changes nothing here. Every KDE
  recipe passes it, so a release that adds catalogues still builds none (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

The port is data only. Its configure step needs CMake and
[extra-cmake-modules](#port-extra-cmake-modules) (ECM), KDE's add-on scripts for CMake, for the
install paths.

Even so, [qt6-qtbase](#port-qt6-qtbase) is in `depends`, the recipe's list of ports that have to
be installed first. ECM's `KDEInstallDirs` asks Qt's `qtpaths` program for its prefix,
and the configure step stops without it. That puts the port in `43_toolkits`.
