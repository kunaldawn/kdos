## About
KDE's vocabulary trainer, with spaced repetition. It reads its lists through
[libkeduvocdocument](#port-libkeduvocdocument).

## Flags
- `-D BUILD_BROWSERINTEGRATION=OFF` — The editor's web panel, on by default, needs Qt WebEngine and
  looks words up online.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_LibXslt=ON`, `-D CMAKE_REQUIRE_FIND_PACKAGE_LibXml2=ON` — Without
  them, a missing library drops the HTML export.

## Notes
`build.sh` writes the menu entry. `StartupWMClass` must stay `org.kde.parley`.
