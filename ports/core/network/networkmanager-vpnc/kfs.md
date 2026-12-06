## About

NetworkManager's VPN service plugin for [vpnc](#port-vpnc): Cisco IPsec "EasyVPN" connections,
which [plasma-nm](#port-plasma-nm)'s vpnc editor writes and which the Networks applet and System
Settings offer as a Cisco-compatible VPN. NetworkManager starts `nm-vpnc-service` for such a
connection, which runs `/usr/sbin/vpnc` with the settings and secrets it was handed and its own
helper as the script. A Cisco `.pcf` profile is imported in the same editor.

## Flags

- `--without-gnome` — No GTK property editor and no GTK login dialog; plasma-nm's editor writes
  the connections and its kded module asks for the passwords.
- `--without-gtk4` — No GTK 4 editor either.
- `--disable-static` — No static archive of the editor plugin, which is a module.

## Notes

The service looks for the `vpnc` program at `/usr/sbin/vpnc`, `/sbin/vpnc` and
`/usr/local/sbin/vpnc` only, and vpnc installs to the first. `autoreconf -fi` regenerates the
build system the patch changes.
