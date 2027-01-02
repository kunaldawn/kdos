## About
This is NetworkManager's plugin for [openconnect](#port-openconnect), which reaches Cisco
AnyConnect, GlobalProtect, Fortinet and similar VPNs. [plasma-nm](#port-plasma-nm) has the settings
and the login window.

## Flags
- `--without-gnome`, `--without-gtk4`, `--without-authdlg` — Build no GTK editor or login window.
  Plasma has its own.

## Notes
Keep the account `nm-openconnect`, which `postinstall.sh` makes. Without it `openconnect` runs as
root.

`autoreconf` is for the patch, and needs [intltool](#port-intltool).
