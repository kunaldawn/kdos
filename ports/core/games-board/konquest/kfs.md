## About

Konquest is a galactic strategy game for two to ten players, human or computer. Each turn a player
sends fleets from the planets they hold to take the others, and whoever holds the galaxy at the end
wins. It is a Qt 6 and KDE Frameworks application built on [libkdegames](#port-libkdegames).

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations. The package-wide
  English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-D KONQUEST_EXAMPLE_PLAYER=OFF` — Leaves out the example computer player. It is a template for
  writing new computer players, and upstream compiles it in only behind this switch. This is
  upstream's default, and the recipe states it by name.

## Notes

The game's turn sequence runs on Qt State Machine, which this tree builds in
[qt6-qtscxml](#port-qt6-qtscxml). There is no separate state-machine port.

`KF_SKIP_PO_PROCESSING` stops only `ki18n_install()`. `kdoctools_install()` still builds the
handbook, the game's manual, in every translated language, and kpkg's language rule removes
`/usr/share/doc/HTML/<lang>/` from the package.

The desktop entry, the file that lists the game in the application menu, is upstream's
`org.kde.konquest.desktop`. `KAboutData` derives the window's Wayland app id, `org.kde.konquest`,
from the component name and the `apps.kde.org` home page. The app id is the name a window gives the
desktop to say which application it belongs to. Here it is also the entry's file name, so Plasma
pairs the window with the entry without a `StartupWMClass`.
