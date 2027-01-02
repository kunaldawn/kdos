## About

The Python client for [Meshtastic]{.idx}, the LoRa mesh network: the `meshtastic` command and
library, over USB serial, TCP or Bluetooth LE. [contact](#port-contact) depends on it.

## Flags

- `SKIP_CYTHON=1` — dbus-fast wants Cython below 3.3, which [python3-cython](#port-python3-cython)
  is not; this installs it as pure Python.

## Notes

- **bleak stays in the bundle** even for a serial radio: `meshtastic` imports it before it reads its
  arguments. `pypackages` pins a release that builds with poetry-core, which is a port.
- Add nothing to the bundle that is a port: two packages cannot own one path. protobuf is named in
  `pypackages` and not installed from it.
- pypubsub asks for setuptools below 77. Without build isolation pip does not check.
- `build.sh` removes pypubsub's top-level `contrib`, and `mesh-analysis`, whose dependencies are not
  ports.
