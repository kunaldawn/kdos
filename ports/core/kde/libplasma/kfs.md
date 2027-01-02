## About

libplasma is the library the Plasma shell is built on. It loads widgets, panels and desktops, gives
them their windows and QML components, and installs the Breeze desktop themes. The shell,
[kwin](#port-kwin) and some applications, such as kclock, link it.

## Notes

- **Rebuild it at every Qt bump.** It uses Qt's private interfaces, which change between releases.
- **The configure stops without four QML modules**, from [qt6-qt5compat](#port-qt6-qt5compat),
  [kconfig](#port-kconfig), [kirigami](#port-kirigami) and [ksvg](#port-ksvg).
