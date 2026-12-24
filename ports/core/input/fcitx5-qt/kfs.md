## About

fcitx5-qt connects programs written with the Qt 6 toolkit to [fcitx5](#port-fcitx5), the program
that turns keystrokes into text a keyboard cannot type directly. It installs:

- the input-context plugin `fcitx5`, which a Qt program loads when `QT_IM_MODULE=fcitx` is set;
- the two libraries Fcitx's own Qt tools are built on: `Fcitx5Qt6DBusAddons` (the D-Bus client
  for the running fcitx5) and `Fcitx5Qt6WidgetsAddons` (the key-sequence and key-list widgets).
  D-Bus is the message bus that programs on one machine use to talk to each other;
- the Quick Phrase editor and `fcitx5-qt6-gui-wrapper`, which open an addon's own configuration
  window.

Under Plasma, KWin starts fcitx5 as the session's input method and a Qt 6 program reaches it
through the compositor's `text-input-v3`, with `QT_IM_MODULE` unset (see
[Input methods](../../../../docs/kdos/03-architecture/session.md#input-methods)). The
plugin is for a program that sets the variable itself. The libraries are what
[fcitx5-configtool](#port-fcitx5-configtool), the System Settings page, links.

## Flags

- `-D ENABLE_QT4=OFF` — With `-D ENABLE_QT5=OFF`: builds for Qt 6 alone. There is no Qt 4 in the
  tree. A Qt 5 plugin would make [qt5-qtbase](#port-qt5-qtbase) a dependency of the input method,
  for the Qt 5 programs that already reach fcitx5 over `text-input-v2`.
- `-D ENABLE_QT6=ON` — Builds the Qt 6 plugin and libraries, the whole of this package.
- `-D ENABLE_X11=OFF` — Builds the plugin without its xcb code. For a Qt program on the `xcb`
  platform, Qt's way of running as an X11 program, that code sends the input context's identifier
  to the X window that owns the `_FCITX_SERVER` selection, which is fcitx5's own X11 module.
  fcitx5 itself is built without X11, so it has neither that module nor an XIM frontend (XIM is
  the X protocol for input methods). A Qt program running under Xwayland with `QT_IM_MODULE` unset
  therefore has no input method either way.
- `-D ENABLE_QT6_WAYLAND_WORKAROUND=ON` — Upstream's default. The recipe names it because it adds
  [qt6-qtwayland](#port-qt6-qtwayland)'s client and private headers to the requirements. With
  them, the plugin asks the Wayland platform for the focused surface, so the candidate window
  (the list of characters to choose from) is placed at the caret.

## Notes

The source is a `.tar.zst`, a tar archive compressed with Zstandard. `kpkg` copies it into the
work directory whole instead of unpacking it, so `build.sh` unpacks it, as the other fcitx5
recipes do.

The library directory is passed as `CMAKE_INSTALL_LIBDIR`. The project includes `GNUInstallDirs`
itself and never reads ECM's `KDE_INSTALL_*` names, the ones KDE's CMake helpers define.
