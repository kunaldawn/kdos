## About

Krfb shares this desktop over VNC, on port 5900, and asks before it lets anyone in. It works through
the desktop portal.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_PlasmaWaylandProtocols=ON`, and the Qt6WaylandClient one — stop at
  configure; upstream goes on and then fails to compile.

## Notes

- Keep `-D DISABLE_PIPEWIRE=OFF`. Nothing else can show a Wayland desktop.
- The X libraries, [libXtst](#port-libXtst) among them, are required and have no switch.
- The firewall must let VNC in; see
  [Opening a service](../../../../docs/kdos/02-user-guide/administration.md#opening-a-service).
