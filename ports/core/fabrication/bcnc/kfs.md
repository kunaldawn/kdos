## About

bCNC is a controller and G-code sender for CNC machines running GRBL firmware. It streams G-code,
the movement instructions such a machine follows, over a serial port, and adds an editor, probing,
auto-levelling and simple CAM tools.

bCNC is written in Python and draws its interface with Tk, a graphical toolkit. Tk draws through
X11, so the window runs under [Xwayland](../../../../docs/kdos/06-reference/glossary.md#xwayland).

## Flags

- `--no-deps` — Tells pip, Python's package installer, to install only the modules it is named and
  none of their dependencies. The first `pip3 install` passes it with `--no-index` (do not ask the
  online package index), `--find-links=vendor` (look for the modules in the `vendor` directory)
  and `--no-build-isolation` (build with the tools already installed, not freshly downloaded
  ones). Together they install svgelements and shxparser from the unpacked vendor bundle alone,
  with the tree's own setuptools and wheel as build backend, resolving nothing. The second
  `pip3 install` installs bCNC itself from `.` the same way, without `--find-links`, since every
  other module bCNC needs is a port.
- `--ignore-installed` — Installs into `$PKG`, the directory the package is made from, even when
  the build root already holds a copy, so the package always carries the vendored modules and
  bCNC.

## Patches

- `no-update-check.patch` — Turns off bCNC's check for a new version. Upstream's update reminder asks `api.github.com` for the latest release, and on a first start it asks whatever the interval is. The patch ships `checkinterval = 0` in `bCNC.ini`, and moves the test for an interval of 0 ahead of the test for a first start in `need2Check()`, so with the patch an interval of 0 means never.
- `wm-class.patch` — Lets the desktop match bCNC's window to its menu entry. Upstream creates the Tk application with a class name padded with two spaces on each side, which no desktop entry can name. The patch creates it with the class name `bCNC` instead; unpadded, the window's class matches `StartupWMClass=bCNC`.

## Notes

**Two vendored modules.** bCNC's `setup.py` requires svgelements and shxparser, and nothing else in
the tree uses them, so they are vendored: their source travels with this port. They are named at
their versions in `pypackages` in `kpkgbuild`, and `ports/fetch` packs their source distributions
into `bcnc-vendor-<version>.tar.xz`, pinned by its `sha256` (see
[Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring)). numpy, Pillow,
pyserial and OpenCV are ports in `depends`.

**English only.** `build.sh` removes every language directory under `bCNC/locales`, so the
interface is English. kpkg's English-only rule would not be enough here: it removes only the `.mo`
catalogs, the compiled translations, in those directories and would leave the `.po` sources (see
[Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

**The icon and the command.** bCNC's only icon is 204 pixels square, which is no hicolor size, so
`build.sh` scales it to 128 pixels with [python3-pillow](#port-python3-pillow). `/usr/bin/bcnc` is
a symbolic link to upstream's `bCNC` command.
