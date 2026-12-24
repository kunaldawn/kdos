## About
This port is the Python client for [Meshtastic]{.idx}, the LoRa mesh network. LoRa is a
long-range, low-power radio technology, and in a mesh the radios pass messages on for one
another. A LoRa mesh needs no licence and no infrastructure.

The port installs the `meshtastic` command and library. They talk to a Meshtastic radio over USB
serial, TCP or Bluetooth LE. You use them to send and receive text and position messages and to
configure the node, which is what a radio on the mesh is called.

The radio's serial adapter is reached through the `dialout` group; see
[The device groups and the udev rules](../../../../docs/kdos/02-user-guide/administration.md#the-device-groups-and-the-udev-rules).
[contact](#port-contact) depends on this port.

## Flags
- `SKIP_CYTHON=1` — An environment variable read by dbus-fast's `build_ext.py`. It says: build
  no Cython extensions, and install dbus-fast as pure Python. Cython is a compiler that turns
  Python-like code into compiled modules. KDOS sets the variable because dbus-fast's
  `pyproject.toml` requires `Cython>=3,<3.3.0`, which the
  [python3-cython](#port-python3-cython) port does not satisfy. Unset, whether the extensions
  are attempted depends on whether Cython is importable in the build root.

## Notes
The port carries a vendor bundle, an archive of Python sources that sits beside the recipe. The
recipe's `pypackages` key names what goes into it. Here those are the runtime dependencies that
are not ports:

- pypubsub, bleak, dbus-fast and tabulate, installed by name with `--no-deps`.
- protobuf, which is named in `pypackages` but installed from the
  [python3-protobuf](#port-python3-protobuf) port.

requests, urllib3, idna, charset-normalizer, certifi, PyYAML, pyserial and packaging are ports in
`depends` as well. A second copy of a module that a port also installs would be a path two
packages own; see
[The three Python keys](../../../../docs/kdos/05-developer/writing-ports.md#the-three-python-keys).

bleak, the Bluetooth LE library, is installed even for a radio on a serial port, because
`meshtastic/__main__.py` imports `BLEInterface` at the top, and without bleak the command
fails on that import before it reads its arguments. `pypackages` pins bleak to a release whose
sdist (its source archive) builds with poetry-core, a port. bleak's Linux backend is dbus-fast.

Build isolation is off and every backend, the tool that builds a Python package from its source,
is a port (setuptools, setuptools-scm, poetry-core). pypubsub declares `setuptools>=68,<77`, which
the setuptools port does not satisfy; without isolation pip does not check the declaration.

After the install, `build.sh` removes two things:

- `site-packages/contrib` is a top-level package of pypubsub's. It holds pypubsub's examples
  `netpubsub.py` and `wx_monitor.py`, under a generic name.
- `/usr/bin/mesh-analysis` is the entry point, the installed command, of meshtastic's `analysis`
  extra, an optional feature with dependencies of its own. Three of its four dependencies (dash,
  dash-bootstrap-components, pandas-stubs) have no port; the fourth is [pandas](#port-pandas).
