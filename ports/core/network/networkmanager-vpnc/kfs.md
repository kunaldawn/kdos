## About

This is NetworkManager's VPN service plugin for [vpnc](#port-vpnc). It lets NetworkManager make
Cisco IPsec "EasyVPN" connections. [plasma-nm](#port-plasma-nm)'s vpnc editor writes them, and
the Networks applet and System Settings offer them as a Cisco-compatible VPN. A Cisco `.pcf`
profile is imported in the same editor.

For such a connection, NetworkManager starts `nm-vpnc-service`. That program runs
`/usr/sbin/vpnc` with the settings and secrets it was handed, and with its own helper as the
script.

## Flags

- `--without-gnome` — Builds no GTK property editor and no GTK login dialog. plasma-nm's editor
  writes the connections and its kded module asks for the passwords (kded is KDE's background
  service, which loads such modules).
- `--without-gtk4` — Builds no GTK 4 editor either.
- `--disable-static` — Builds no static archive of the editor plugin, which is a module.

## Notes

The service looks for the `vpnc` program at `/usr/sbin/vpnc`, `/sbin/vpnc` and
`/usr/local/sbin/vpnc` only, and vpnc installs to the first.

`autoreconf -fi` regenerates the build system the patch changes.
