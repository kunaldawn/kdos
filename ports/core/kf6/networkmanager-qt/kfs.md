## About

NetworkManagerQt lets a Qt program see and change the machine's network connections.
NetworkManager is the daemon (a background program) that manages them, and it is reached through
a D-Bus API, D-Bus being the message bus programs on one machine use to talk to each other.
NetworkManagerQt is the Qt wrapper around that API. It presents devices, active connections, saved
connection settings, wireless networks and VPNs as Qt objects. It also has a QML module,
`org.kde.networkmanager`, for interfaces written in QML, Qt's interface language.

Plasma's network applet and settings page, [plasma-nm](#port-plasma-nm), are built on it.

## Flags

- `-D BUILD_EXAMPLES=OFF` — Build none of the example programs. This is upstream's default,
  written out so that the recipe states it.

## Notes

The configure step, where CMake checks what the build needs, requires two things and finds both
through pkg-config, the tool that tells a build where an installed library is:

- `libnm` 1.4 or newer, whose headers give the setting names and enumerations the wrapper uses;
- GIO.

[networkmanager](#port-networkmanager), [glib](#port-glib) and [pkgconf](#port-pkgconf) are in
`depends` for them.

At run time the library talks to the NetworkManager daemon over the system bus. Without the
daemon, every device list is empty.

The source carries no translations, so the recipe has no `KF_SKIP_PO_PROCESSING`.
