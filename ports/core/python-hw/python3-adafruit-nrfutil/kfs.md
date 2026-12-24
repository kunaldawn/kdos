## About
[adafruit-nrfutil]{.idx} is a command-line tool for loading firmware onto nRF52 boards. It is
Adafruit's fork of Nordic's `nrfutil` for Python 3. It makes DFU (device firmware update)
packages and flashes them over the board's serial bootloader, the small program on the board
that accepts new firmware through a serial line.

In KDOS, [rnode-firmware](#port-rnode-firmware)'s `rnodeconf` uses it to flash RNodes built on
nRF52 boards.

## Patches
- `setup-setuptools.patch` — Removes from `setup.py` the import of setuptools' `test` command, the `NoseTestCommand` class and `cmdclass` entry built on that command, and the line that rebinds `setup` to `distutils.core.setup`. setuptools 72 and later have no `test` command, so that import stops the build. Python 3.12 and later have no `distutils` in the standard library; with that line gone, `setup()` is setuptools' own.

## Notes
`test -x "$PKG/usr/bin/adafruit-nrfutil"` checks that the console script was installed: the
command the package puts in `/usr/bin`, and what the package exists for.
