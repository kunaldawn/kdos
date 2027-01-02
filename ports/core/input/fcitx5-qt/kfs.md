## About

The Qt 6 libraries of [fcitx5](#port-fcitx5), for [fcitx5-configtool](#port-fcitx5-configtool). Its
plugin serves a program that sets `QT_IM_MODULE=fcitx`; others reach fcitx5 through KWin.

## Flags

- `-D ENABLE_QT4=OFF`, `-D ENABLE_QT5=OFF` — Qt 4 is not a port, and Qt 5 programs reach fcitx5
  through KWin.
- `-D ENABLE_X11=OFF` — It serves fcitx5's X11 module, which is not built.

## Notes

The project ignores the `KDE_INSTALL_*` names, so pass `CMAKE_INSTALL_LIBDIR`.
