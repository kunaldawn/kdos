## About

BlueDevil is Bluetooth in Plasma: the tray applet, the settings page, the pairing wizard and file
sending.

## Notes

The build succeeds without these ports, and they stay in `depends` because the parts need them at run
time: [bluez](#port-bluez) for `bluetoothd` and `obexd`, [kded](#port-kded) for the module that pairs
and powers the adapter on, and [kdeclarative](#port-kdeclarative) for the applet.
[kirigami](#port-kirigami) would be another, but the recipe makes the configure require it.
