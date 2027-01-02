## About

KTextTemplate fills in text templates in the style of Django's. [kdevelop](#port-kdevelop)'s file
and project templates, [rocs](#port-rocs) and KDE's mail themes use it.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6Qml=ON` — Requires [qt6-qtdeclarative](#port-qt6-qtdeclarative).
  Without it the tags and filters written in JavaScript drop out in silence.
