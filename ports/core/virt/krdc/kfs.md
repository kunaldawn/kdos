## About

KRDC shows another machine's screen and controls it, over VNC, RDP or SPICE, and finds servers on
the local network. Passwords go to the Secret Service.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_LibSSH=ON` — keep the SSH tunnel for VNC; upstream drops it
  silently without the library.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6WaylandClient=ON` — the same for passing Alt+Tab and the like to
  the other machine.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Screen=ON`, and the Solid and Qt6DBus ones — the same for the
  parts of the RDP plugin.

## Notes

- Without `-D CMAKE_REQUIRE_FIND_PACKAGE_SharedMimeInfo=ON` the `.rdp` file type can go missing, and
  the desktop entry then claims a type that does not exist.
- Remmina opens `vnc:`, `rdp:` and `spice:` links by default, set in
  `/usr/share/kdos/xdg/kde-mimeapps.list`.
- Finding servers needs `avahi-daemon`. A connection by address does not.
