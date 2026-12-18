## About

This is NetworkManager's VPN service plugin for [openconnect](#port-openconnect). It lets
NetworkManager make the kinds of VPN connection openconnect speaks: Cisco AnyConnect,
Palo Alto GlobalProtect, Fortinet SSL, Pulse and Ivanti, F5 and Array.

For a connection of this type, NetworkManager starts `nm-openconnect-service`. That program runs
`openconnect` with the cookie the login produced, and [vpnc-script](#port-vpnc-script) for the
routes and DNS. The login itself, which is the gateway's form or its single sign-on page, is
[plasma-nm](#port-plasma-nm)'s OpenConnect window, which plasma-nm builds with Qt WebEngine. Both
are on the base image, and the Networks applet and System Settings offer the connection type.

## Flags

- `--without-gnome` — Builds no GTK property editor, the window in which a connection's settings
  are edited. plasma-nm's editor writes the connections.
- `--without-gtk4` — Builds no GTK 4 editor either.
- `--without-authdlg` — Builds no GTK and WebKitGTK login dialog. The `[GNOME] auth-dialog` line
  of `nm-openconnect-service.name` then names a program that is not installed. Only GNOME's secret
  agent runs that program, and on KDOS plasma-nm's kded module asks for the login itself (kded
  is KDE's background service, which loads such modules).
- `--disable-static` — Builds no static archive of the editor plugin, which is a module.

## Notes

`nm-openconnect-service` creates the tunnel device owned by the account `nm-openconnect` and
runs `openconnect` as that account. `postinstall.sh`, the script that runs after the package is
installed, creates the account. Without the account `openconnect` runs as root.

`autoreconf -fi` regenerates the build system the patch changes. That step needs `intltool`,
because upstream's `configure.ac` still uses it.
