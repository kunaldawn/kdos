## About
[adafruit-nrfutil]{.idx} loads firmware onto nRF52 boards over a serial line.
[rnode-firmware](#port-rnode-firmware) uses it for RNodes built on such boards.

## Patches
- `setup-setuptools.patch` — removes setuptools' `test` command and `distutils` from `setup.py`, which new setuptools and Python do not have.
