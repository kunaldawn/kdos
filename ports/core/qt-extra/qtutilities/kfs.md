## About
[qtutilities]{.idx} is Martchus's Qt 6 library of shared pieces for his applications: settings
dialogs, the about dialog, desktop notifications and bundled resources. It builds on
[cpp-utilities](#port-cpp-utilities), and [syncthingtray](#port-syncthingtray) and
[qtforkawesome](#port-qtforkawesome) link it.

## Flags
- `-D CMAKE_DISABLE_FIND_PACKAGE_Corrosion=ON` — build without `icontool`, the Rust program
  that bundles icon themes into an application's resources. Upstream builds it whenever CMake
  finds Corrosion, and Cargo then fetches its crates from crates.io, which the build has no
  network to reach. The CMake modules qtutilities installs fall back to bundling icon themes in
  CMake when `icontool` is missing, and no port of the tree asks for bundled themes.
- `-D DBUS_NOTIFICATIONS=ON` — send desktop notifications through the freedesktop D-Bus
  notification service, which Plasma serves.
