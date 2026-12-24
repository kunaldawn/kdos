## About

at-spi2-core is the accessibility layer of the Linux desktop. Assistive programs such as screen
readers use it to find out what an application is showing. It has four parts:

- the accessibility bus, a D-Bus bus of its own on which applications publish the tree of what
  they show (D-Bus is the message system that desktop programs use to talk to each other);
- the registry daemon (a daemon is a program that runs in the background);
- the `libatspi` client library that screen readers use;
- ATK with its bridge to the bus, which GTK uses.

Orca, the screen reader of the graphical session, reads GTK and Qt applications through it. The
bus is started on demand: D-Bus activation of `org.a11y.Bus` starts it the first time something
asks for it (see
[The environment a box receives](../../../../docs/kdos/03-architecture/session.md#the-environment-a-box-receives)
and [Accessibility](../../../../docs/kdos/02-user-guide/accessibility.md)).

## Flags

- `--libexecdir=/usr/lib` — Installs the bus launcher and the registry daemon under `/usr/lib`
  rather than in a separate `libexec` directory. Only D-Bus activation starts these two programs.
- `-Duse_systemd=false` — Does not hand the bus to a systemd user unit. KDOS has no systemd (see
  [No systemd](../../../../docs/kdos/01-philosophy/principles.md#no-systemd)).
- `-Ddefault_bus=dbus-daemon` — Runs the accessibility bus with `dbus-daemon`. Upstream, the
  project that publishes at-spi2-core, defaults to dbus-broker, which needs systemd and is not a
  port.
- `-Ddbus_daemon=/usr/bin/dbus-daemon` — The path that the bus launcher executes. Named here, it
  is compiled in and not looked up on the build machine.
- `-Dgtk2_atk_adaptor=false` — Does not build the module that GTK 2 loads. There is no GTK 2 in
  the tree.
- `-Dx11=enabled` — Builds the X11 support, and makes the configure step fail when it cannot.
  With this support the launcher publishes the bus address as the `AT_SPI_BUS` property on the X
  root window, where an X client under
  [Xwayland](../../../../docs/kdos/06-reference/glossary.md#xwayland) finds it. The device layer
  can also synthesise input for X clients through XTest.
- `-Dintrospection=enabled` — Generates the GObject introspection data, which describes a C
  library so that other languages can call it. `Atspi-2.0.typelib` is part of that data, and
  Orca, a Python program, uses `libatspi` through it.
- `-Ddbus_glib=disabled` — Does not integrate with dbus-glib's main loop. This is upstream's
  default, and dbus-glib is not a port.
- `-Ddocs=false` — Builds no API reference. This is upstream's default.

## Notes

meson, the build tool, looks for libXres but does not require it, and builds the X resource
support when it finds the library. [libXres](#port-libXres) is in `depends`, the recipe's list of
ports that must be installed first, so the support is always built and does not follow build
order.
