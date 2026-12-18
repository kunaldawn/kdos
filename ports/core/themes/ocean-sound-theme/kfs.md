## About

Ocean is Plasma's sound theme: the set of short sounds the desktop plays for events such as
logging in, a notification or a warning dialog.

It installs 45 stereo Ogg sound names under `/usr/share/sounds/ocean`. Of those, 31 are
recordings and 14 are links that reuse one of them for a second event. The names follow the
freedesktop sound naming specification, from `desktop-login` and `desktop-logout` through
`dialog-warning`, `device-added`, `battery-low`, `audio-volume-change`, `trash-empty` and
`message-new-email` to `alarm-clock-elapsed`, the alarm the Clock application plays.

KNotifications and libcanberra, libraries that play event sounds, look an event's name up in the
active theme. Ocean's `index.theme`, the file that describes the theme, names no
`Inherits=`, the line that would list another theme to search. An event Ocean has no sound for is
therefore looked up in the `freedesktop` theme from
[sound-theme-freedesktop](#port-sound-theme-freedesktop), the fallback every lookup ends in.

## Flags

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

The `Project Files` directory of the tarball holds the sound designer's sources and is not
installed. The `.license` file beside each recording is installed with it.
