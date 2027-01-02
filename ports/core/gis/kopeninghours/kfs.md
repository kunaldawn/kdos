## About

KOpeningHours reads OpenStreetMap's `opening_hours` expressions and says when a place is open.
[kosmindoormap](#port-kosmindoormap) and KDE Itinerary use it.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6Qml=ON` — Without [qt6-qtdeclarative](#port-qt6-qtdeclarative),
  upstream drops the QML module those two import, in silence.
- `-D CMAKE_DISABLE_FIND_PACKAGE_Python=ON` — Builds no Python module, which upstream builds
  whenever it finds Python and Boost.Python.

## Notes

`-D BUILD_WITH_QT6=ON` is required: the project asks for an old ECM, which then picks Qt 5.
