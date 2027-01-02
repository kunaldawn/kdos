## About

The accessibility bus, its registry daemon, `libatspi` and ATK. Orca reads GTK and Qt applications
through them, and D-Bus starts the bus the first time something asks for it.

## Flags

- `-Ddefault_bus=dbus-daemon` — upstream's choice, dbus-broker, needs systemd and is not a port.
- `-Dgtk2_atk_adaptor=false` — there is no GTK 2 in the tree.
- `-Dx11=enabled` — publishes the bus address on Xwayland's root window, where X clients look for it.

## Notes

meson builds the X resource support only if it finds libXres, so [libXres](#port-libXres) stays in
`depends`.
