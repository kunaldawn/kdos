## About

BluezQt lets a Qt program use Bluetooth through BlueZ's D-Bus interface. Plasma's Bluetooth applet
and settings page are built on it, and so is [purpose](#port-purpose)'s Bluetooth share.

## Notes

The configure does not look for [bluez](#port-bluez). It is in `depends` for run time: without
`bluetoothd`, every adapter list is empty.
