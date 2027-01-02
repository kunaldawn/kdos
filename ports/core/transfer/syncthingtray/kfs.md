## About

Syncthing Tray shows and controls a local [syncthing](#port-syncthing) from the panel tray, with a
Plasma widget and a Dolphin menu. The port also installs `syncthingctl`. It is built on
[cpp-utilities](#port-cpp-utilities), [qtutilities](#port-qtutilities) and
[qtforkawesome](#port-qtforkawesome).

## Flags

- `-D QT_PACKAGE_PREFIX=Qt6`, `-D KF_PACKAGE_PREFIX=KF6` — The defaults are `Qt5` and `KF5`.
- `-D WEBVIEW_PROVIDER=none` — Opens the web interface in the browser; `auto` would link
  [qt6-qtwebengine](#port-qt6-qtwebengine).
- `-D SYSTEMD_SUPPORT=OFF` — There is no unit to control.
- `-D USE_BOOST_PROCESS=OFF` — Starts Syncthing through Qt.

## Notes

Upstream installs its logo as SVG only, and a desktop entry without `StartupWMClass`. `build.sh`
adds both.
