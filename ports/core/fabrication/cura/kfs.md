## About

UltiMaker Cura prepares 3D models for filament printers. It is a PyQt6 program on
[uranium](#port-uranium), and slices with [curaengine](#port-curaengine).

## Notes

- **Move the three together.** Cura, uranium and curaengine have one version. curaengine 5.14 needs
  three libraries that are not ports. `series` also hides tags of 2015, which sort above 5.x.
- **The layout is by hand,** because upstream installs through Conan. Cura looks for its plugins and
  resources from the directory of `/usr/bin/cura`. `build.sh` also writes `CuraVersion.py`; compare
  it with `CuraVersion.py.jinja`.
- **Keep `SentryLogger`.** Without it Cura stops before its first window. It sends nothing, because
  `sentry_sdk` is not a port.
- **Four plugins are left out.** `SliceInfoPlugin` and `FirmwareUpdateChecker` contact UltiMaker;
  `3DConnexion` and `MakerbotWriter` need modules that are not ports.
- **The launcher sets the desktop file name.** Without it the window's app id matches no desktop
  entry.
- **Vendored modules.** `pypackages` and the `pip3 install` line name the same three: trimesh,
  zeroconf and ifaddr.
- **File types.** [prusaslicer](#port-prusaslicer) claims the model types, so Cura's entry claims
  none.
