## About

xsettingsd gives GTK programs on [Xwayland](#port-xwayland) the desktop's theme, fonts and cursor.
[kde-gtk-config](#port-kde-gtk-config) starts it and writes its configuration.

## Notes

Upstream always installs a systemd unit, which kpkg refuses. `build.sh` removes it and the empty
`/usr/lib` above it.
