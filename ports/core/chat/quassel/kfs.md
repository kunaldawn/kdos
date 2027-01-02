## About
[Quassel IRC]{.idx} is an IRC client in two parts: a core that stays connected and keeps the
backlog, and a client that attaches to it. The port builds `quasselcore`, `quasselclient`, and
`quassel`, which is both in one. It is a Qt 5 application.

## Flags
- `-D WITH_WEBENGINE=OFF` — No link previews: the tree has no Qt 5 WebEngine.
- `-D WITH_LDAP=OFF` — [openldap](#port-openldap) links OpenSSL 4, and Quassel's Qt 5 links OpenSSL 3.
- `-D CMAKE_DISABLE_FIND_PACKAGE_LibsnoreQt5=ON` — It is not a port. Notifications go through D-Bus.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Qca-qt5=ON` — Stop when [qca-qt5](#port-qca-qt5) is missing.
  Message encryption would be left out silently.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt5Multimedia=ON`, `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt5DBus=ON`,
  `-D CMAKE_REQUIRE_FIND_PACKAGE_KF5Sonnet=ON`, `-D CMAKE_REQUIRE_FIND_PACKAGE_dbusmenu-qt5=ON` —
  The same for sounds, notifications, spell checking and the tray menu.

## Notes
Sonnet is looked for only when [extra-cmake-modules](#port-extra-cmake-modules) is found, which
[sonnet-qt5](#port-sonnet-qt5) brings in. Without it, the switch for Sonnet has no effect.

The `readelf` loop stops a build that loads libldap or OpenSSL 4. Keep it: musl's loader has one
symbol namespace, so two `libcrypto` in one process answer each other's calls.
