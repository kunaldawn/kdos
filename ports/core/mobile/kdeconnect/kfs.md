## About
[KDE Connect]{.idx} pairs this machine with a phone, over the LAN or Bluetooth. It shares files, the
clipboard and notifications, controls media players, and reads and sends text messages.

## Flags
- `-D CMAKE_INSTALL_LIBEXECDIR=lib` — This release installs nothing there.
- `-D WITH_X11=OFF` — The X11 mousepad needs libfakekey, which is not a port. The Wayland one uses
  [libei](#port-libei).
- `-D INSTALL_UFW_APPLICATION_RULE=OFF` — ufw is not a port.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6ModemManagerQt=ON` — Stop when
  [modemmanager-qt](#port-modemmanager-qt) is missing. The telephony plugin would be left out
  silently.

## Notes
Keep the three empty `status/` directories. The 0.2 package has icons in them, and the `kpkg` of 0.2
deletes a directory that an upgrade does not list. They belong to
[hicolor-icon-theme](#port-hicolor-icon-theme), and `kpkg check` would then fail; see
[updatecompat.sh](../../../../docs/kdos/05-developer/testing.md#updatecompatsh).

The build does not check for [krdp](#port-krdp), which lends the phone as a screen, or
[sshfs](#port-sshfs), which opens its files. Keep both in `depends`.

Keep [eudev](#port-eudev) too: its `udev.pc` says where the rule for the pen goes.

Keep `NotShowIn=KDE;` in the indicator's entry, or Plasma shows two tray icons.

`StartupWMClass` must match the app_id of each window.
