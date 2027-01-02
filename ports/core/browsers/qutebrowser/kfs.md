## About

qutebrowser is a web browser driven from the keyboard, with Vim-like bindings, on
[python3-pyqt6-webengine](#port-python3-pyqt6-webengine).

## Patches

- `app-id.patch` — Sets `StartupWMClass` to the entry's own id, and claims only the `qute` scheme, so the web types stay Firefox's.

## Notes

`pip` installs the Python package only. `build.sh` repeats the install lines of `misc/Makefile`,
whose `install` target needs `a2x` and `setup.py install`. The helper scripts and icon sizes are
listed by name: compare them with the Makefile at each bump. `mkvenv.py` is left out on purpose.
