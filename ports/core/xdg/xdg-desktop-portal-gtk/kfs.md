## About
The GTK backend of [xdg-desktop-portal](#port-xdg-desktop-portal). It serves the GNOME and GTK settings, which the
[Plasma backend](#port-xdg-desktop-portal-kde) does not.

## Flags
- `-Dsettings=enabled` — GTK programs on Wayland read their theme, fonts and input method here. At `auto`, a missing
  library drops it.
- `-Dwallpaper=disabled`, `-Dappchooser=disabled`, `-Dlockdown=disabled` — Plasma serves the first two, and KDOS
  has no lockdown settings.

## Notes
- [kde-gtk-config](#port-kde-gtk-config) writes the values from Plasma's settings.
- D-Bus starts the backend, so `build.sh` removes the systemd unit.
