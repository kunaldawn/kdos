## About

KCoreAddons is the non-GUI core of KDE Frameworks: the building blocks a KDE program needs that
draw nothing on the screen. It provides:

- the plugin loader and its JSON metadata (`KPluginMetaData`, `KPluginFactory`);
- `KJob` for asynchronous work, a task that runs while the program carries on;
- `KAboutData`;
- directory watching (`KDirWatch`, over inotify, the kernel's interface for reporting file
  changes);
- filesystem type detection;
- process and user information;
- string and text helpers.

Almost every KDE library and application in the tree links it.

## Flags

- `-D BUILD_PYTHON_BINDINGS=OFF` — Builds no Python bindings, the layer that would let a Python
  program call the library. Upstream's default is on, and the configure step then requires
  Shiboken6 and PySide6, which this port's `depends` does not name.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_UDev=ON` — Makes libudev a requirement, so the configure step
  stops if the library is missing. Upstream looks for it as optional on Linux and uses it in
  `KFileSystemType`. With libudev, that class can tell the real filesystem under a FUSE block
  mount from a FUSE filesystem with no device behind it; without libudev both are reported as
  plain FUSE. The library comes from [eudev](#port-eudev), which is in `depends`.
- `-D KF_SKIP_PO_PROCESSING=ON` — Leaves the translations unbuilt. The Qt translation catalogues
  under `poqm/` hold the library's messages in other languages, and
  `ecm_install_po_files_as_qm()` would compile each one into a `.qm` file. The strings in the
  source are English, and the package-wide English-only rule (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy))
  would remove every catalogue in another language. The switch also skips upstream's `en`
  catalogue, which holds only English plural forms. A count that `KFormat` writes out therefore
  reads as the source spells it, `5 millisecond(s)` rather than `5 milliseconds`.

## Notes

[util-linux](#port-util-linux) is a requirement of the configure step, with no switch needed.
`KFileSystemType` also asks libmount which filesystem a path is on, and upstream's CMake files
call `find_package(LibMount REQUIRED)` on Linux.

[qt6-qtdeclarative](#port-qt6-qtdeclarative) is in `depends` because of the QML module
`org.kde.coreaddons`. The module is controlled by `KCOREADDONS_USE_QML`, which is on by default,
and it requires Qt Qml.
