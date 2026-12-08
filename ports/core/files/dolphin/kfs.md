## About

Dolphin is KDE's file manager, the program you use to browse, copy, move and open files. It has
tabs, split views, the Places panel, previews, file metadata and tags, and a terminal panel. It is
built on KDE Frameworks 6 and Qt 6. In KDOS it is an application: nothing of the desktop links
it.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Baloo=ON` — Together with
  `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6BalooWidgets=ON`, makes [baloo](#port-baloo) and
  [baloo-widgets](#port-baloo-widgets) required. Upstream treats both as optional. Without both,
  Dolphin drops the information panel, the metadata tooltips, the metadata columns and indexed
  search, with only a warning at configure time. Once they are required, a missing one stops the
  configure.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON` — Requires [kdoctools](#port-kdoctools), which
  builds the handbook. Upstream looks for it as an optional component.
- `-D CMAKE_DISABLE_FIND_PACKAGE_KF6UserFeedback=ON` — Builds without KUserFeedback, which Dolphin
  uses to submit telemetry. It is not a port. Refusing it means a stray copy in the build root
  cannot be picked up.
- `-D CMAKE_DISABLE_FIND_PACKAGE_PackageKitQt6=ON` — Builds without PackageKit integration, which
  the service menu installer uses to install software. PackageKit is not a port either.
- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations. The package-wide
  English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

Dolphin's folder-size counter walks directories with `fts(3)`, a set of C library functions that
musl, the C library KDOS uses, does not have. The counter's configure check finds `fts.h` and
`libfts` from [musl-fts](#port-musl-fts), and links `-lfts` when the C library lacks `fts_open`.

Some dependencies matter only when Dolphin runs:

- [konsole](#port-konsole), whose part is the terminal panel, and
  [kio-extras](#port-kio-extras), the thumbnailers, are in `depends` for run time only. The build
  does not check for them.
- Devices in the Places panel come from Solid, the KDE Frameworks hardware library, over
  [udisks2](#port-udisks2).

`build.sh` cleans up after the install in two places:

- The install puts a systemd user unit, `plasma-dolphin.service`, under `/usr/lib/systemd`.
  `build.sh` removes the directory, since KDOS has no systemd (see
  [No systemd](../../../../docs/kdos/01-philosophy/principles.md#no-systemd)).
- A loop in `build.sh` removes every directory under `/usr/share/man` that is not a
  `man<section>` one, which is where translated manual pages go. Dolphin installs no manual page,
  translated or not, so the loop finds nothing to remove.

`KF_SKIP_PO_PROCESSING` stops only `ki18n_install()`, the step that installs the interface
translations. `kdoctools_install()` still builds the handbook in every translated language, and
kpkg's language rule removes `/usr/share/doc/HTML/<lang>/` from the package.

The desktop entry names the icon `org.kde.dolphin`. Upstream installs it as an SVG in
`hicolor/scalable`, which Plasma draws as it is. The PNGs in its source become the macOS and
Windows application icons.
