## About

KRdp shares this Plasma desktop over RDP, with [freerdp](#port-freerdp)'s server library. You set it
up on the "Remote Desktop" page of System Settings. KDE Connect's virtual monitor links it too.

## Flags

- `-D BUILD_EXAMPLES=OFF` — no example server; on by default.
- `-D BUILD_PLASMA_SESSION=ON` — the default, pinned: stream through KWin itself, without a
  permission dialog.
- `-D CMAKE_DISABLE_FIND_PACKAGE_Systemd=ON` — otherwise the page would read a journal that KDOS
  does not have.

## Notes

- Upstream's page controls the server only through systemd, so without the patch it has no on/off
  switch. The patch makes the page start and stop `krdpserver` itself, by the D-Bus name
  `org.kde.krdp-server`, and writes an autostart entry for "start at login".
- `build.sh` deletes the systemd units that the install still puts in `/usr/lib/systemd`.
- The server does not start without a certificate. The settings page makes one by running `openssl`,
  so [openssl](#port-openssl) must stay in `depends`.
- freerdp must be built with `-DWITH_SERVER=ON`, or configure stops.
