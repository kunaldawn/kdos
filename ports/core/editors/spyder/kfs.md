## About
The scientific Python IDE: an editor, an IPython console, a variable explorer and plots, drawn with
[python3-pyqt6](#port-python3-pyqt6).

## Flags
- `SPYDER_QT_BINDING=pyqt6` — Without it, the package's metadata asks for PyQt5.
- `SODIUM_INSTALL=system` — Build PyNaCl against [libsodium](#port-libsodium), not its own copy.

## Patches
- `no-update-check.patch` — Turns off the update check at every start. It stays in Preferences.

## Notes
- `spyder-kernels`, `wurlitzer` and `pyls-spyder` must be in the system `site-packages`. Spyder removes
  `PYTHONPATH` from each kernel and language server it starts.
- Everything else goes in `/usr/lib/spyder`, a virtual environment. Other ports own some of the same
  modules, and `kpkgadd` refuses two owners of one path.
- `pbr` is a source because qstylizer's `setup.py` needs it. Without it, qstylizer reports version
  0.0.0 and pip refuses it.
- Keep `runtime = python3-sphinx`. Spyder imports Sphinx at every start through a `.pth` file, which
  kpkg cannot see, so a prebuilt install would leave it out.
- Keep the empty `spyder/locale` directory, which Spyder lists at start.
