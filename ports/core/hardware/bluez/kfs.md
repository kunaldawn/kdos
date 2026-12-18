## About

BlueZ is the Linux Bluetooth stack in user space: the part of Bluetooth support that runs as
ordinary programs, outside the kernel. Its pieces are:

- `bluetoothd`, the system daemon (a program that runs in the background). It manages adapters and
  devices, and other programs reach it over D-Bus, the message bus that programs use to call each
  other.
- `obexd`, the file-transfer and phonebook service. It sits on the session bus, the D-Bus bus that
  belongs to one logged-in user.
- `bluetoothctl` and the other tools.
- `libbluetooth`, the library.

[pipewire](#port-pipewire)'s Bluetooth audio, [networkmanager](#port-networkmanager)'s Bluetooth
networking and the other ports that name it talk to the daemon or link the library.
`fs/etc/init.d/60_bluetooth.sh` starts `bluetoothd` at boot.

## Flags

- `--libexecdir=/usr/lib` — Set the directory for programs that other programs run, so the
  daemons are installed under `/usr/lib/bluetooth`. `build.sh` adds `/usr/sbin/bluetoothd` as a
  link to the daemon.
- `--enable-library` — Install `libbluetooth` and its headers. Upstream does not install them by
  default, and the ports that link BlueZ need them.
- `--disable-systemd` — Install no systemd unit files. KDOS has no systemd
  ([No systemd](../../../../docs/kdos/01-philosophy/principles.md#no-systemd)).
- `--enable-obex` — Build `obexd`, the OBEX service for file transfer and phonebook access. This
  is also upstream's default. `obexd` links [libical](#port-libical)'s `libicalvcal`. Its
  phonebook stays on the default `dummy` back end, because the other two, `ebook` and `tracker`,
  need evolution-data-server and Tracker.
- `--enable-cups` — Build `bluetooth`, the backend that lets CUPS, the printing system, reach
  Bluetooth printers. This is also upstream's default. The backend links no CUPS library. It is
  installed into the `backend` directory under the `cups_serverbin` that pkg-config reads from
  [cups](#port-cups), or under `/usr/lib/cups` when that is not found. Both are
  `/usr/lib/cups/backend` here.
- `--enable-midi` — Build Bluetooth Low Energy MIDI support, which links
  [alsa-lib](#port-alsa-lib). MIDI is the protocol electronic musical instruments use.
- `--enable-deprecated` — Install the tools upstream marks deprecated, among them `hciattach`,
  `rfcomm` and `hcitool`. KDOS keeps them because UART-attached adapters (a UART is a serial
  port) and serial links over Bluetooth need them.
- `--enable-sixaxis` — Build the plugin that pairs a PlayStation controller when it is plugged in
  by USB.
- `--enable-hid2hci` — Build `hid2hci`, which switches adapters that start in HID mode (HID is
  the device class of keyboards and mice) into normal Bluetooth (HCI) mode.
- `--disable-mesh`, `--disable-btpclient` — Build neither the Bluetooth Mesh daemon nor the BTP
  test client. Both need ELL, the Embedded Linux Library.
- `--disable-external-ell` — Do not look for an installed ELL, because nothing built here uses it.
