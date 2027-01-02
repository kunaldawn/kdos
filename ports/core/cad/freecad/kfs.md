## About

[FreeCAD]{.idx} is a parametric 3D modeller, with drawings, finite elements, toolpaths, BIM and
assemblies. It runs on Qt 6 through PySide6, over [Coin](#port-coin) and
[OpenCASCADE](#port-opencascade).

## Flags

- `-DCMAKE_INSTALL_BINDIR=$_prefix/bin` — Absolute, because it is written into the thumbnailer's
  `Exec` line.
- `-DCMAKE_INSTALL_DATADIR=/usr/share/freecad` — Compiled into the program, like the documentation
  path, so it must be absolute.
- `-DCOIN3D_VERSION="$_coin"` — Upstream reads one digit per number, and a two-digit micro version
  fails the Pivy check.
- `-DFREECAD_QT_VERSION=6` — The default takes Qt 5 when both are installed.
- `-DBUILD_ADDONMGR=OFF` — No Addon Manager, which downloads workbenches.
- `-DBUILD_FEM_NETGEN=ON` — The [netgen](#port-netgen) mesher, off by default on Linux.
- `-DFREECAD_USE_EXTERNAL_FMT=ON` — Otherwise configure downloads fmt and fails.
- `-DAPPDATA_RELEASE_DATE=$_date` — The day of the build otherwise, so two builds would differ.

## Patches

- `UnlimitedUnsigned.h-cstdint.patch` — Includes `<cstdint>`, which the header uses.
- `pyside612-pyobjectwrapper.patch` — Includes the header in which PySide declares `PyObjectWrapper`.

## Notes

- Use the release tarball: the tag archive lacks the submodules. It has no top directory, and kpkg
  strips one, so `build.sh` unpacks it again into `unpacked/`.
- Upstream drops PySide, Shiboken and the 3D mouse ([libspnav](#port-libspnav)) with a warning when
  a library is missing. Read the configure summary.
- [calculix](#port-calculix) and [ifcopenshell](#port-ifcopenshell) are run-time dependencies, for
  FEM and BIM.
- Nothing may prune `/usr/share/doc/freecad`: the About dialog shows its pages.
