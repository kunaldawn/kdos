## About

libgudev wraps `libudev` in GObject. `libudev` is the library a program uses to ask about the
devices attached to the machine. With libgudev, a GLib program can enumerate devices, read their
udev properties and receive add, change and remove events on the GLib main loop.

On KDOS `libudev` is [eudev](#port-eudev)'s, so no systemd is involved.

Its users are the system services and desktop libraries built on GLib, among them
[upower](#port-upower), [networkmanager](#port-networkmanager),
[modemmanager](#port-modemmanager), [udisks2](#port-udisks2) and the GStreamer plugin packages.

## Flags

- `-Dintrospection=disabled` — Generate no `GUdev-1.0` GIR or typelib, the description of the
  library that other languages read. gobject-introspection is not in `depends`. At the default,
  `auto`, whether the package carried the data would therefore depend on whether
  gobject-introspection happened to be installed before this port was built.
- `-Dvapi=disabled` — Generate no Vala binding. It needs `vapigen` from vala, which is not in
  `depends` either, and `auto` would make the package depend on build order in the same way.
- `-Dtests=disabled` — Build no tests. They need umockdev, which is not a port.
