## About
This is NetworkManager's plugin for [vpnc](#port-vpnc), which reaches Cisco IPsec VPNs.
[plasma-nm](#port-plasma-nm) has the settings and the login window, and imports `.pcf` profiles.

## Flags
- `--without-gnome`, `--without-gtk4` — Build no GTK editor or login window. Plasma has its own.

## Notes
The service looks for `vpnc` only in `/usr/sbin`, `/sbin` and `/usr/local/sbin`.

`autoreconf` is for the patch.
