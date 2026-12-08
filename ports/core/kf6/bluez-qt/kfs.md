## About

BluezQt is the KDE Frameworks library that lets a Qt program work with Bluetooth. It wraps the
D-Bus API of BlueZ 5, the Linux Bluetooth stack; D-Bus is the message bus programs use to call one
another. The library presents adapters, devices, pairing agents, profiles and OBEX file transfer
as Qt objects, and has a QML module, `org.kde.bluezqt`, for Qt Quick programs.

In KDOS, Plasma's Bluetooth applet and settings page are built on it, and so is the Bluetooth
share plugin of [purpose](#port-purpose).

## Notes

The library speaks to `bluetoothd` and `obexd` over the system and session buses and links no
BlueZ library, so the configure step looks for nothing of BlueZ's. [bluez](#port-bluez) is in
`depends` for run time: without the daemon, the background program that drives the Bluetooth
hardware, every adapter list is empty.
