## About

NetworkManager's VPN service plugin for [openconnect](#port-openconnect): Cisco AnyConnect,
Palo Alto GlobalProtect, Fortinet SSL, Pulse and Ivanti, F5 and Array. NetworkManager starts
`nm-openconnect-service` for a connection of this type, which runs `openconnect` with the
cookie the login produced and [vpnc-script](#port-vpnc-script) for the routes and DNS. The login
itself, the gateway's form or its single sign-on page, is [plasma-nm](#port-plasma-nm)'s
OpenConnect window, which plasma-nm builds with Qt WebEngine. Both are on the base image, and the
Networks applet and System Settings offer the connection type.

## Flags

- `--without-gnome` — No GTK property editor; plasma-nm's editor writes the connections.
- `--without-gtk4` — No GTK 4 editor either.
- `--without-authdlg` — No GTK and WebKitGTK login dialog. The `[GNOME] auth-dialog` line of
  `nm-openconnect-service.name` then names a program that is not installed; only GNOME's secret
  agent runs it, and on KDOS plasma-nm's kded module asks for the login itself.
- `--disable-static` — No static archive of the editor plugin, which is a module.

## Notes

`nm-openconnect-service` creates the tunnel device owned by the account `nm-openconnect` and
runs `openconnect` as that account; `postinstall.sh` creates it. Without the account
`openconnect` runs as root.

`autoreconf -fi` regenerates the build system the patch changes, which needs `intltool`, because
upstream's `configure.ac` still uses it.
