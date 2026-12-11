## About

The Plasma SDK is the set of tools for writing Plasma themes, widgets and global themes:

- `plasmoidviewer` runs one widget in a window at a chosen form factor and location;
- `lookandfeelexplorer` edits a global theme's metadata and previews;
- `plasmathemeexplorer` shows every element of a Plasma style;
- `iconexplorer` searches the installed icon themes;
- `plasmaengineexplorer` browses Plasma 5 Support's data engines;
- `kqml` runs a QML file with KDE's QML engine set up.

The [kde-gear-devtools](#port-kde-gear-devtools) collection installs the package with the other
developer tools. No port builds against it.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations. The package-wide
  English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON` — Makes [kdoctools](#port-kdoctools) a
  requirement, so the configure stops without it. Upstream looks for it as optional and, without
  it, drops the manual pages of `plasmoidviewer`, `kqml` and `plasmaengineexplorer`. Those pages
  are the only documentation the tools have (see
  [Manual pages](../../../../docs/kdos/05-developer/writing-ports.md#manual-pages)).
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6Core5Compat=ON` — Makes [qt6-qt5compat](#port-qt6-qt5compat)
  a requirement. Upstream looks for it as optional and links nothing from it. The theme explorer's
  line-edit preview, however, imports `Qt5Compat.GraphicalEffects` at run time, and without the
  module `plasmathemeexplorer` cannot draw that element.

## Notes

The package is an application, so it sits in the applications phase. Its `depends` names only the
Plasma libraries ([libplasma](#port-libplasma), [plasma5support](#port-plasma5support)) and
frameworks it links.

`plasmoidviewer`'s shell package and `lookandfeelexplorer` also load QML modules of the Plasma
session at run time (`org.kde.plasma.shell.panel`, `org.kde.plasma.clock`). A session port cannot
be named in an application's `depends`, so the tools find those modules only on a machine with the
Plasma session installed.
