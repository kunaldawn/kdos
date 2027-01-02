## About
[keyring]{.idx} lets a Python program keep passwords in the desktop's password store, which in a Plasma
session is [kwallet](#port-kwallet)'s. [cura](#port-cura) and [spyder](#port-spyder) depend on it.

## Notes
Unpack the vendor bundle outside the source. setuptools would take a `vendor` directory there for a
second package and stop.

Six modules keyring needs are not ports and are installed into this package by name. `--no-deps` adds
no others, so a new dependency has to go into `pypackages` and onto the `pip3` line.
