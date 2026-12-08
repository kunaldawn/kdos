## About

KOpeningHours is a library that understands opening hours as OpenStreetMap writes them, in its
`opening_hours` expressions. It parses, validates and evaluates such an expression. It says
whether a place is open at a given time, when it next opens or closes, and how the expression
reads in words. Public and school holidays come from [kholidays](#port-kholidays). The QML
module `org.kde.kopeninghours` offers the same to QML, Qt's language for writing user
interfaces. [kosmindoormap](#port-kosmindoormap) and KDE Itinerary use the library to show
whether a station, shop or venue is open.

## Flags

- `-D BUILD_WITH_QT6=ON` — Builds against Qt 6 and KDE Frameworks 6. The project asks for an old
  ECM (extra-cmake-modules, KDE's shared CMake code), and ECM's `QtVersionOption` then picks Qt
  5 unless this flag is passed.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6Qml=ON` — Makes Qt's QML module a requirement, so the
  configure step stops if it is missing. Upstream looks for it as an optional component of Qt.
  When it is not found, upstream leaves out the `org.kde.kopeninghours` QML module, which
  kosmindoormap and Itinerary import. Qt's QML module comes from
  [qt6-qtdeclarative](#port-qt6-qtdeclarative).
- `-D CMAKE_DISABLE_FIND_PACKAGE_Python=ON` — Stops CMake from looking for Python, so no Python
  bindings are built. Upstream builds `PyKOpeningHours` whenever it finds Python's headers and
  Boost.Python. This tree has both, and that would put a Python module into a C++ library's
  package.
- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the interface translations. kpkg's English-only
  rule would remove them from the package anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

The grammar of the expressions is turned into a parser at build time by [flex](#port-flex) and
[bison](#port-bison). The configure step requires both.
