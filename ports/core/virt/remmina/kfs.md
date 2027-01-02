## About

[Remmina]{.idx} shows and controls another computer, over RDP, VNC, SPICE or SSH, each through a
plugin. Passwords go to the Secret Service.

## Flags

- `-lintl` — Remmina does not link libintl itself; see
  [Gettext on musl](../../../../docs/kdos/05-developer/build-troubleshooting.md#gettext-on-musl).
- `-D WITH_FREERDP3=ON` — the default is FreeRDP 2.
- `-D WITH_NEWS=OFF`, `-D WITH_STATS=OFF`, `-D WITH_TIP=OFF` — each calls remmina.org.
- `-D WITH_WWW=OFF` — no web plugin; on by default.
- `-D WITH_AVAHI=OFF` — needs `avahi-ui-gtk3`, which the [avahi](#port-avahi) port does not build.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_WinPR=ON`, and the others — stop without the library; the RDP
  plugin is otherwise dropped silently.
- `-D VERSION=$version`, `-D prefix=/usr`, and the paths after them — fill in `remmina.pc`, which is
  otherwise empty.

## Patches

- `vnc-link-gnutls.patch` — Links GnuTLS into the VNC plugin.

## Notes

- Keep `-D WITH_UPDATE_DESKTOP_DB=OFF`. That step ignores `DESTDIR` and changes the build root.
- Without [plasma-wayland-protocols](#port-plasma-wayland-protocols), configure only prints a
  message, and Remmina no longer knows Plasma's first monitor. Keep it in `depends`.
