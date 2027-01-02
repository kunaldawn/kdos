## About

Falkon is KDE's web browser on [qt6-qtwebengine](#port-qt6-qtwebengine). Its KDE plugin keeps
passwords in KWallet, opens KIO's schemes and adds a *Share page* menu. It can run Python plugins
through [python3-pyside6](#port-python3-pyside6).

## Flags

- `-D BUILD_KEYRING=OFF` — Leaves out the GNOME Keyring plugin, whose library is not a port.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Wallet=ON` — With the five KF6 switches beside it, stops the
  build when a framework is missing.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_PySide6=ON` — With the two Shiboken switches, does the same for
  Python plugins.

## Notes

Upstream builds the KDE plugin only when all six frameworks are found, and the Python support only
when PySide6, Shiboken6 and its tools are. Without these switches one missing package drops the
whole feature with a warning.
