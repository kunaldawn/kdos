## About

Filelight shows where your disk space goes. It draws each folder as a ring of segments around its
parent, sized by what it holds, and a click descends into one. It is a KDE application on Qt 6.
Its interface is written in QML, Qt's language for describing interfaces, on
[kirigami](#port-kirigami). It is drawn through
[qqc2-desktop-style](#port-qqc2-desktop-style) so that it takes the Qt palette.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON` — Requires [kdoctools](#port-kdoctools), which
  builds the handbook. Upstream looks for it as optional. Once it is required, a missing one stops
  the configure instead of leaving the handbook out.
- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations. The package-wide
  English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

Kirigami and qqc2-desktop-style are QML modules that Filelight imports at run time, so the build
does not need them. Upstream's CMake only reports them: Kirigami through `ecm_find_qmlmodule` and
qqc2-desktop-style as a `TYPE RUNTIME` package. It configures without either, so `depends` is
what puts them on the system.
