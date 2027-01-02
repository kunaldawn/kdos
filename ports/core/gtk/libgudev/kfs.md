## About
libgudev lets GLib programs list devices and watch them come and go, through [eudev](#port-eudev)'s
`libudev`. [upower](#port-upower), [networkmanager](#port-networkmanager) and [udisks2](#port-udisks2)
use it.

## Flags
- `-Dintrospection=disabled`, `-Dvapi=disabled` — At `auto` the package would depend on what was built before it.
- `-Dtests=disabled` — umockdev is not a port.
