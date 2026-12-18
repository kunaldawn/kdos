## About

Spyder is the scientific Python IDE, one program for writing, running and inspecting Python code.
It has:

- an editor with code analysis through [python3-lsp-server](#port-python3-lsp-server);
- an IPython console;
- a variable explorer;
- a plots pane;
- a help pane that renders docstrings (the documentation text written inside Python code) with
  [python3-sphinx](#port-python3-sphinx).

It is a PyQt6 program, which means it is written in Python and draws its windows with Qt 6. KDOS
builds it from one vendor bundle, an archive holding the Python packages that only Spyder uses.

## Flags

- `SPYDER_QT_BINDING=pyqt6` — Make `setup.py` declare PyQt6 and its WebEngine binding as Spyder's
  Qt requirements, the ones [python3-pyqt6](#port-python3-pyqt6) and
  [python3-pyqt6-webengine](#port-python3-pyqt6-webengine) provide. Unset, it declares PyQt5 and
  PyQtWebEngine 5.15, which are not in `depends`. pip installs with `--no-deps`, so it never acts
  on those requirements, and the variable decides only the requirements written into the
  installed package's metadata.
- `SODIUM_INSTALL=system` — Build PyNaCl against the [libsodium](#port-libsodium) port instead of
  the copy of libsodium in its source.

## Patches

- `no-update-check.patch` — Changes the default of `check_updates_on_startup` in `spyder/config/main.py` from `True` to `False`. With the default at `True` the update manager asks GitHub and PyPI at every start, and there is no build switch for it. The check stays available in Preferences and the Help menu.

## Notes

The bundle comes from `vendoring = python` with an explicit `pypackages` list (see
[The three Python keys](../../../../docs/kdos/05-developer/writing-ports.md#the-three-python-keys)).

A build backend is the Python package that turns a source tree into something pip can install.
The build backends that are not ports go into `$SRC_ROOT/backends`, which is on `PYTHONPATH`
(the environment variable listing extra directories Python searches for modules) for this build
only. They are `expandvars`, `coherent-licensed`, `dunamai` and `uv-dynamic-versioning` from the
bundle, and pbr, the recipe's second source. pbr is there for qstylizer, whose `setup.py` is
pbr's (`setup_requires=['pbr']`). Without pbr, setuptools ignores qstylizer's `setup.cfg` and
reports version 0.0.0, which pip refuses.

The installed files go to two places:

- `spyder-kernels`, `wurlitzer` and `pyls-spyder` go into the system `site-packages`, the
  directory where Python finds installed packages. Spyder removes `PYTHONPATH` from the
  environment of every kernel and language server it starts, so what those processes import must
  be importable by plain `python3`. Spyder is their only user.
- Everything else goes under `/usr/lib/spyder`. Several of these modules are also in other ports'
  bundles (`aiohttp` in vdirsyncer's, `arrow` in jupyterlab's), and two packages owning one path
  in `site-packages` is a conflict `kpkgadd` refuses.

`/usr/lib/spyder` is made a virtual environment over the system Python. A virtual environment is
a directory with its own `site-packages` that a Python interpreter started from it searches as
well. Here it is two things: a `pyvenv.cfg` that includes the system `site-packages`, and
`bin/python` linked to `python3`. Two things follow:

- The directory's own `site-packages` is a site directory of the interpreter rather than a
  `PYTHONPATH` entry, which Spyder would remove from `sys.path` as it starts.
- `sys.executable` is `bin/python`, so a restart and the kernels Spyder starts see the same
  paths.

Sphinx's private directory, `/usr/lib/python3-sphinx`, joins through a `.pth` file in that
`site-packages`. A `.pth` file lists further directories for Python to search.

`/usr/bin/spyder` is a wrapper, a short script that prepares the environment and then starts the
real program. It sets `QT_API=pyqt6` and points `SPATIALINDEX_C_LIBRARY` at
[libspatialindex](#port-libspatialindex) for the Rtree binding, then runs the program with that
interpreter.

The translation directories under `spyder/locale` are removed, but the `locale` directory
itself stays, because Spyder lists it to offer languages.

`setup.py`'s data files (a menu entry, a PNG icon and AppStream metadata) are installed under the
`/usr/lib/spyder` prefix, in `share`, where no desktop search path reaches. `build.sh` removes
that directory and writes its own `spyder.desktop` under `/usr/share`, and installs
`spyder/images/spyder.svg` as the `hicolor` scalable icon.

`runtime = python3-sphinx`: this key names a port the package needs when it runs and that the
packaging tools cannot find by themselves. Spyder's configuration imports its Help pane's
renderer, `spyder/plugins/help/utils/sphinxify.py`, which imports `sphinx`, on every start.
Sphinx lives in its own prefix and reaches Spyder through the `.pth` file `build.sh` writes. What
`kpkgadd` measures from the installed files for the
[run-time needs](../../../../docs/kdos/03-architecture/packaging.md#run-time-needs)
record therefore holds no edge to Sphinx. [python3-sphinx](#port-python3-sphinx) is also a
build-only port, one that reaches a prebuilt install only when a `runtime` line names it. Without
the word a prebuilt install would leave it out and `spyder` would stop at start with
`No module named 'sphinx'`.
