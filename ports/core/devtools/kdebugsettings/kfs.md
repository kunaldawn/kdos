## About

KDebugSettings chooses which diagnostic messages KDE programs print. Qt programs sort their log
messages into named logging categories, and this program turns those categories on and off. It
lists every category the installed packages declare in `/usr/share/qlogging-categories6` and
groups them by program. It writes your choices to `~/.config/QtProject/qtlogging.ini`, which
every Qt program reads at start.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations in `po/`. kpkg's
  English-only rule would remove them from the package anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-D USE_FASTER_LINKER=OFF` — Links with the toolchain's own linker. Upstream's default looks
  for `wild` and then `mold` and uses the first one installed. Without the flag, the linker
  depends on what the build root happens to hold.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON` — Stops the configure when
  [kdoctools](#port-kdoctools) is not found. kdoctools builds the handbook, and upstream asks for
  it as an optional component.
- `-Wno-dev` — Turns off the warnings CMake prints for the project's own developers.

## Notes

Two of upstream's build switches are left at their defaults:

- `USE_DBUS` stays at its Linux default, on. The single-instance behaviour then goes through
  [kdbusaddons](#port-kdbusaddons) and [kwindowsystem](#port-kwindowsystem). KDSingleApplication,
  which the switch's other side requires, is left out.
- `BUILD_QUICK_VERSION`, an unfinished Qt Quick front end, stays off by default.

A changed category takes effect when a program starts. A program that is already running keeps
the rules it started with.
