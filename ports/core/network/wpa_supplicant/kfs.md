## About
wpa_supplicant logs the machine in to Wi-Fi, and to wired networks with 802.1X.
[NetworkManager](#port-networkmanager) drives it over D-Bus, and the bus starts it on first use; see
[How polkit and ModemManager are started](../../../../docs/kdos/03-architecture/security-model.md#how-polkit-and-modemmanager-are-started).

## Flags
- `CONFIG_CTRL_IFACE_DBUS_NEW=y` — Build the interface that NetworkManager uses.
- `CONFIG_EAP_SIM=y`, `CONFIG_EAP_PSK=y`, `CONFIG_EAP_AKA=y`, `CONFIG_EAP_TEAP=y`,
  `CONFIG_EAP_EKE=y` — Login methods that upstream's sample leaves out.
- `CONFIG_PCSC=y` — Read a SIM card, which two of them need.
- `CONFIG_SAE=y`, `CONFIG_OWE=y`, `CONFIG_SUITEB192=y` — WPA3, and encryption on open networks.
- `CONFIG_WEP=y` — Without it a WEP network cannot be joined at all. Upstream leaves it out.
- `CONFIG_WPA_CLI_EDIT=y` — Edit lines in `wpa_cli` without GPL-licensed Readline.
- `CONFIG_ELOOP_POLL=y` — Wait for events with `poll`.

## Notes
Do not choose `epoll` for the event loop. The D-Bus interface registers its socket three times,
which `epoll` refuses. It then never answers, and NetworkManager calls every Wi-Fi device
`unavailable`.

`build.sh` writes the whole `.config`. What is not in the list is not built, whatever upstream's
`defconfig` says.

Keep `BINDIR=/usr/sbin` on the `make` line. It goes into the D-Bus service file, and with the
default, `/usr/local/sbin`, the bus cannot start the program.

The files are installed by hand, without the systemd units.
