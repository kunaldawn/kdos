## About

BlueZ is the Linux Bluetooth stack: the `bluetoothd` and `obexd` daemons, `bluetoothctl` and
`libbluetooth`. [pipewire](#port-pipewire) and [networkmanager](#port-networkmanager) use it.

## Flags

- `--enable-library` — Installs `libbluetooth`, which upstream leaves out.
- `--enable-midi` — Bluetooth LE MIDI.
- `--enable-deprecated` — Installs `hciattach`, `rfcomm` and `hcitool`, which serial adapters need.
- `--enable-sixaxis` — Pairs a PlayStation controller over USB.
- `--enable-hid2hci` — Switches adapters that start as a keyboard and mouse.
