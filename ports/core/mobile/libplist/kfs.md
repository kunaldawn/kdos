## About
libplist reads and writes Apple [property lists]{.idx} (plists), and its `plistutil` converts them.
libimobiledevice, usbmuxd and ifuse are built on it, and libgpod, gvfs and Solid link it.

## Flags
- `--without-cython` — By default a Python module is built, because
  [python3-cython](#port-python3-cython) is installed earlier.
- `--without-tests` — Build no tests.
