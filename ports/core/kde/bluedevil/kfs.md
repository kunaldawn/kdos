## About

BlueDevil is Bluetooth for Plasma: the parts of the desktop you use to pair and connect Bluetooth
devices and to send files to them. It is made of several pieces:

- A module of the KDE daemon, `kded6`. It registers the pairing agent with `bluetoothd`, restores
  each adapter's power state at login and answers incoming file pushes.
- The system tray applet, which lists and connects devices.
- The Bluetooth page of System Settings (`kcm_bluetooth`), which pairs, trusts and forgets them.
- The pairing wizard.
- The file sender, `bluedevil-sendfile`, which is the Share menu's Bluetooth target.
- The `bluetooth:/` and `obexftp:/` KIO workers, the plugins that let a file manager open
  addresses of those two kinds.

Everything goes through BlueZ's D-Bus API by way of [bluez-qt](#port-bluez-qt). BlueZ is the
Linux Bluetooth stack, and D-Bus is the message bus programs on one machine use to call each
other.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON` — Makes the configure stop when KDocTools is
  not found. The handbook is built through [kdoctools](#port-kdoctools), which upstream looks for
  as optional and skips with only a CMake warning.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Kirigami=ON` — Makes the configure stop when Kirigami is
  absent. Upstream looks for Kirigami only as a run-time dependency, and a build without it
  succeeds. The settings page and the applet are Kirigami QML and show nothing without it.
- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations, which the
  package-wide English-only rule would remove anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

[bluez](#port-bluez), [kded](#port-kded), [kirigami](#port-kirigami) and
[kdeclarative](#port-kdeclarative) are in `depends`, the recipe's list of the ports this one
needs, because BlueDevil uses them at run time:

- The daemon that drives the Bluetooth hardware is `bluetoothd` from bluez. File transfer is
  `obexd`, also from bluez. The session bus starts `obexd` on the first OBEX call, through the
  `Exec=` line of `org.bluez.obex.service`.
- The kded module is a plugin that `kded6` loads at login, so without kded nothing pairs and no
  adapter is powered on.
- The applet's device entry copies an address to the clipboard through kdeclarative's
  `org.kde.kquickcontrolsaddons` QML module.

BlueZ's D-Bus policy lets any local user drive the adapter, so no polkit rule is involved in
pairing or connecting. (polkit is the service that decides whether a user may perform a
privileged action.)

The install puts `bluedevil-mime.xml` under `/usr/share/mime/packages`. It asks
`update-mime-database` to run only when no `DESTDIR` is set, and `build.sh` sets it. kpkg
rebuilds the MIME database, the system's table of file types, when the package is installed (see
[Shared indexes](../../../../docs/kdos/05-developer/writing-ports.md#shared-indexes)).
