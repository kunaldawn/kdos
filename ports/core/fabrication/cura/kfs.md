## About

UltiMaker Cura is a slicer: a program that turns a 3D model into the instructions a 3D printer
follows. It prepares models for FDM printing, the kind that builds an object from melted plastic
filament, and comes with UltiMaker's printer definitions and material profiles.

Cura is a Python program on Qt 6 through [python3-pyqt6](#port-python3-pyqt6), built on the
[uranium](#port-uranium) application framework. It slices with the separate
[curaengine](#port-curaengine) binary. Upstream ships it through Conan, a C++ package manager, and
PyInstaller, which bundles a Python program with its interpreter, and gives it no install rules,
so `build.sh` lays out the files itself.

## Flags

- `--no-deps` — Tells pip, Python's package installer, to install only the modules it is named and
  none of their dependencies. It is passed with `--no-index`, `--find-links=vendor` and
  `--no-build-isolation`, so pip installs exactly the three vendored modules it is named, from the
  unpacked bundle alone, with the build backends of the tree's own ports, and resolves nothing.
  See Notes.
- `--ignore-installed` — Installs the three modules into `$PKG`, the directory the package is
  made from, even when the build root already has a copy, so the package always carries them.

## Notes

**Three vendored modules.** The Python modules Cura imports that are not ports are vendored, which
means their source travels with this port:

- trimesh, for the AMF reader and the glTF and other mesh readers of `TrimeshReader`;
- zeroconf with ifaddr, for finding network printers.

They are named, at their versions, in `pypackages` in `kpkgbuild`, so `ports/fetch` downloads
exactly those source distributions (with the build requirements it follows from them) into
`cura-vendor-<version>.tar.xz`, which `kpkgbuild` pins by its `sha256` like any other source (see
[Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring)).
Every other module Cura imports is a port in `depends`, the account token store
[python3-keyring](#port-python3-keyring) among them.

**Where the files go.** The layout is the one Cura and Uranium search from a launcher in
`/usr/bin`: the `cura` package and Charon in `site-packages`, plugins under
`/usr/lib/cura/plugins`, resources under `/usr/share/cura`, and CuraEngine at
`/usr/bin/CuraEngine`. Charon, the UFP container library, is the one module of libCharon that Cura
imports. It comes from a second source pinned to the commit `_charon`. The material profiles come
from fdm_materials at the same release as Cura, a third source.

**The version file.** Upstream has Conan generate `CuraVersion.py` from `CuraVersion.py.jinja`.
`build.sh` writes the same file with the values a release build fills in. The cloud and
marketplace addresses in it are upstream's.

**Four plugins are left out.** Cura starts without each of them.

- `SliceInfoPlugin` (anonymous slice statistics to `statistics.ultimaker.com`) and
  `FirmwareUpdateChecker`, which report to or poll UltiMaker's servers.
- `3DConnexion`, which imports `pynavlib`, not a port.
- `MakerbotWriter`, which imports the `pyDulcificum` converter, not a port either.

**The crash reporter stays, and sends nothing.** `SentryLogger` (crash reports) is shipped.
`CuraApplication` preloads it unconditionally, and Uranium's preload path does not catch a missing
plugin, so Cura aborts before its first window without it. The plugin registers nothing when
`sentry_sdk` cannot be imported, and `sentry_sdk` is not a port, so it sends nothing.

**Tidying the package.** `build.sh` leaves out `resources/i18n`, so the interface shows its
English source strings. Test directories and byte-code caches are removed, every file is made mode
644, and the modules are byte-compiled against their installed paths. The four `test` lines at the
end stop the build if the base printer definition, the material profiles, the CuraEngine backend
plugin or `SentryLogger` are missing.

**The launcher.** `/usr/bin/cura` is a small launcher that calls
`QGuiApplication.setDesktopFileName("cura")` and then runs `/usr/lib/cura/cura_app.py`. Without a
desktop file name, Qt builds the Wayland app_id, the name a window gives the desktop, from
Uranium's organisation domain and the interpreter's name, which matches no desktop entry. The
launcher names the entry before Cura's code runs and leaves `argv[0]` as `/usr/bin/cura`, from
which Uranium derives its install prefix.

**File types.** The desktop entry claims no MIME types: [prusaslicer](#port-prusaslicer)'s entry
claims the model types.

**Version.** The recipe stays on the 5 series with its `series` key. Cura's repository also
carries tags from 2015, `15.02.1` and `15.04.6`, which sort above every 5.x release. 5.14.0 needs
[curaengine](#port-curaengine) 5.14.0 and [uranium](#port-uranium) 5.14.0 with it.
